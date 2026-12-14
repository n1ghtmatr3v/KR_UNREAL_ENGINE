#include "FrostAI.h"
#include "FrostCharacter.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "FrostCombatComponent.h"
#include "FrostGame.h"
#include "FrostSpell.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"

void AFrostAI::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    RunBehaviorTree(LoadObject<UBehaviorTree>(nullptr, TEXT("/Game/Blueprints/BT_Zombie")));
}

void AFrostAI::RunAction(AAIController* AI, APawn* Controlled, int32 Action, float Delta)
{
    auto* Zombie = Cast<AFrostZombie>(Controlled);
    if (AI && Zombie && Zombie->IsAlive())
    {
        auto* Hero = Cast<AFrostHero>(AI->GetBlackboardComponent()->GetValueAsObject(TEXT("Target")));
        Zombie->PlayAction(static_cast<EFrostAction>(Action), Hero, Delta);
    }
}

AFrostZombie::AFrostZombie()
{
    GetCapsuleComponent()->InitCapsuleSize(33.f, 91.f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetMesh()->SetRelativeLocation(FVector(0, 0, -90));
    GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
    GetMesh()->SetRelativeScale3D(FVector(0.90f));
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass = AFrostAI::StaticClass();
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 440, 0);
    GetCharacterMovement()->MaxWalkSpeed = 145.f;

    Claw = CreateDefaultSubobject<USphereComponent>(TEXT("Claw strike"));
    Claw->SetupAttachment(GetRootComponent());
    Claw->InitSphereRadius(36.f);
    Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Claw->SetCollisionObjectType(ECC_WorldDynamic);
    Claw->SetCollisionResponseToAllChannels(ECR_Ignore);
    Claw->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Claw->SetGenerateOverlapEvents(true);
    Claw->SetCanEverAffectNavigation(false);
}

void AFrostZombie::BeginPlay()
{
    if (GetMesh()->GetBoneIndex(TEXT("RightHand")) != INDEX_NONE)
    {
        HandBone = TEXT("RightHand");
    }
    Super::BeginPlay();
}

void AFrostZombie::Stop()
{
    if (AAIController* AI = Cast<AAIController>(Controller))
    {
        AI->StopMovement();
    }
    GetCharacterMovement()->StopMovementImmediately();
}

void AFrostZombie::Enter(EZombieState Next)
{
    if (State == Next)
    {
        return;
    }
    State = Next;
    StateStart = GetWorld()->GetTimeSeconds();
    MoveAt = 0.f;
    Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    StateChanged(static_cast<int32>(State), StateStart);
}

void AFrostZombie::SetState(int32 Mode)
{
    Enter(static_cast<EZombieState>(Mode));
}

bool AFrostZombie::CanReach(const AFrostHero* Hero) const
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ZombieReach), false, this);
    Params.AddIgnoredActor(Hero);
    return !GetWorld()->LineTraceTestByChannel(GetActorLocation(), Hero->GetActorLocation(), ECC_WorldStatic, Params);
}

void AFrostZombie::Face(const AFrostHero* Hero, float DeltaSeconds)
{
    const FRotator Facing(0, (Hero->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0);
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, 10.f));
}

void AFrostZombie::Chase(AFrostHero* Hero, float Now)
{
    AAIController* AI = Cast<AAIController>(Controller);
    if (!AI)
    {
        return;
    }
    if (Now >= MoveAt)
    {
        MoveAt = Now + 0.62f;
        AI->MoveToActor(Hero, 52.f, false, true, true, nullptr, true);
    }
    if (AI->GetMoveStatus() == EPathFollowingStatus::Idle && CanReach(Hero))
    {
        const FVector Direction = (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
        AddMovementInput(Direction, 1.f);
    }
}

FVector AFrostZombie::ClawPosition() const
{
    if (!HandBone.IsNone())
    {
        return GetMesh()->GetSocketLocation(HandBone);
    }
    return GetActorLocation() + GetActorForwardVector() * 87.f + FVector(0, 0, 28);
}

void AFrostZombie::Swing(AFrostHero* Hero, float Now)
{
    const float Elapsed = Now - StateStart;
    if (Elapsed < 0.43f || Elapsed > 0.78f || bDidHit)
    {
        Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return;
    }
    const FVector Hand = ClawPosition();
    Claw->SetWorldLocation(Hand);
    Claw->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    for (const FOverlapResult& Hit : UFrostCombatComponent::Targets(GetWorld(), Hand, Claw->GetScaledSphereRadius(), this))
    {
        if (Hit.GetActor() == Hero && CanReach(Hero))
        {
            bDidHit = true;
            Hero->TakeDamage(BiteDamage, FDamageEvent(), Controller, this);
            break;
        }
    }
}

void AFrostZombie::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AAIController* AI = Cast<AAIController>(Controller);
    UBlackboardComponent* Board = AI ? AI->GetBlackboardComponent() : nullptr;
    if (!Board || !IsAlive())
    {
        return;
    }
    AFrostHero* Hero = Cast<AFrostHero>(UGameplayStatics::GetPlayerPawn(this, 0));
    const bool bHasTarget = Hero && Hero->IsAlive();
    const float Now = GetWorld()->GetTimeSeconds();
    const float Range = bHasTarget ? FVector::Dist2D(GetActorLocation(), Hero->GetActorLocation()) : MAX_flt;
    bAggro |= Range <= AlertRadius;
    if (State == EZombieState::Attack && Now >= StateEnd && NextAttack < StateEnd)
    {
        NextAttack = Now + 0.16f;
    }
    const bool bEngaged = bHasTarget && bAggro;
    const bool bTimed = State == EZombieState::Attack || State == EZombieState::Roar ||
        State == EZombieState::Stagger || State == EZombieState::Frozen;
    const bool bSlowed = Now < SlowUntil;
    const bool bReachable = bEngaged && Range <= FMath::Max(AttackRange, RoarRadius) && CanReach(Hero);
    const bool bMelee = bReachable && Range <= AttackRange;
    Board->PauseObserverNotifications();
    Board->SetValueAsObject(TEXT("Target"), bHasTarget ? Hero : nullptr);
    Board->SetValueAsBool(TEXT("FinishingAction"), bEngaged && bTimed && Now < StateEnd);
    Board->SetValueAsBool(TEXT("CanAttack"), bMelee && Now >= NextAttack);
    Board->SetValueAsBool(TEXT("InMeleeRange"), bMelee);
    Board->SetValueAsBool(TEXT("CanRoar"), bReachable && Range <= RoarRadius && !bSlowed && !bDidRoar && !bEnraged);
    Board->SetValueAsBool(TEXT("Slowed"), bEngaged && bSlowed);
    Board->SetValueAsBool(TEXT("Enraged"), bEngaged && bEnraged);
    Board->SetValueAsBool(TEXT("Engaged"), bEngaged);
    Board->ResumeObserverNotifications(true);
}

void AFrostZombie::PlayAction(EFrostAction Action, AFrostHero* Hero, float DeltaSeconds)
{
    if (!Hero || Action == EFrostAction::Idle)
    {
        Enter(EZombieState::Idle);
        return;
    }
    Act(static_cast<int32>(Action), static_cast<int32>(State), Hero, DeltaSeconds, GetWorld()->GetTimeSeconds());
}

void AFrostZombie::Blast(float Damage, AFrostHero* Hero)
{
    if (!IsAlive())
    {
        return;
    }
    TakeDamage(FMath::Min(Damage, GetHealth() - 1.f), FDamageEvent(), Hero->GetController(), Hero);
    ReactToBlast();
}

void AFrostZombie::Chill(float Damage, AFrostHero* Hero)
{
    if (!IsAlive())
    {
        return;
    }
    TakeDamage(Damage, FDamageEvent(), Hero->GetController(), Hero);
    if (IsAlive())
    {
        ReactToFrost();
    }
}

void AFrostZombie::ShowFrost()
{
    AFrostSpell::FrostMark(this);
}

void AFrostZombie::Die()
{
    Super::Die();
    Enter(EZombieState::Dead);
    SetLifeSpan(6.f);
    if (AFrostGame* Game = GetWorld()->GetAuthGameMode<AFrostGame>())
    {
        Game->ZombieDown(this);
    }
}
