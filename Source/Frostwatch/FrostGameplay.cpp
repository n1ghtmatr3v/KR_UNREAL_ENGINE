#include "FrostCharacter.h"
#include "FrostAnimation.h"
#include "FrostCombatComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FrostGame.h"
#include "FrostSpell.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"

AFrostCharacter::AFrostCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    Combat = CreateDefaultSubobject<UFrostCombatComponent>(TEXT("Combat"));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetCanEverAffectNavigation(false);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void AFrostCharacter::BeginPlay()
{
    Super::BeginPlay();
    Combat->ResetHealth();
    GetCharacterMovement()->SetDefaultMovementMode();
    Pose(TEXT("Idle"), true);
}

void AFrostCharacter::ChangeSpeed(float Speed)
{
    GetCharacterMovement()->MaxWalkSpeed = Speed;
}

float AFrostCharacter::Pose(FName Name, bool bLoop, float Rate)
{
    UAnimSequence* Clip = Clips.FindRef(Name);
    if (!Clip)
    {
        return 0.f;
    }
    if (UFrostAnimation* Anim = Cast<UFrostAnimation>(GetMesh()->GetAnimInstance()))
    {
        Anim->SetClip(Clip, bLoop, Rate);
    }
    return Clip->GetPlayLength() / Rate;
}

float AFrostCharacter::TakeDamage(float Amount, const FDamageEvent& Event, AController* Attacker, AActor* Causer)
{
    const float Taken = Combat->ApplyDamage(Amount);
    if (Taken <= 0.f)
    {
        return 0.f;
    }
    Super::TakeDamage(Taken, Event, Attacker, Causer);
    if (!IsAlive())
    {
        Die();
    }
    return Taken;
}

float AFrostCharacter::GetHealth() const { return Combat->GetHealth(); }
float AFrostCharacter::GetMaxHealth() const { return Combat->GetMaxHealth(); }

void AFrostCharacter::Die()
{
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFrostHero::BeginPlay()
{
    Camera = FindComponentByClass<UCameraComponent>();
    CastLight = FindComponentByClass<UPointLightComponent>();
    Super::BeginPlay();
}

void AFrostHero::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    NewController->SetControlRotation(FRotator(-7.f, GetActorRotation().Yaw, 0.f));
    if (APlayerController* Player = Cast<APlayerController>(NewController); Player && Player->IsLocalController())
    {
        GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(Player, [Player]
        {
            FInputModeGameOnly InputMode;
            InputMode.SetConsumeCaptureMouseDown(false);
            Player->SetInputMode(InputMode);
        }));
    }
}

FVector AFrostHero::MovementAxis(bool bRight) const
{
    return Controller ? FRotationMatrix(FRotator(0, Controller->GetControlRotation().Yaw, 0))
        .GetUnitAxis(bRight ? EAxis::Y : EAxis::X) : FVector::ZeroVector;
}

void AFrostHero::ReleaseSpell()
{
    if (ActiveSpell == 2)
    {
        AFrostSpell::CastFrost(this, GetActorForwardVector());
        return;
    }
    const FVector ViewLocation = Camera->GetComponentLocation();
    const FVector ViewDirection = Camera->GetForwardVector();
    const FVector TraceEnd = ViewLocation + ViewDirection * 3900.f;
    const FVector Origin = GetActorLocation() + FVector(0, 0, 20);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellAim), false, this);
    FHitResult Hit;
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, Query);
    const FVector Target = bHit ? Hit.ImpactPoint : TraceEnd;
    AFrostSpell::CastFire(this, Origin, (Target - Origin).GetSafeNormal(SMALL_NUMBER, ViewDirection));
}

void AFrostHero::UpdateCamera()
{
    const bool bCloseSkyView = IsAlive() && Camera->GetForwardVector().Z > 0.94f &&
        FVector::DistSquared(Camera->GetComponentLocation(), GetActorLocation()) < FMath::Square(180.f);
    GetMesh()->SetOwnerNoSee(bCloseSkyView);
}

int32 AFrostHero::MovementPose() const
{
    if (GetCharacterMovement()->IsFalling())
    {
        return 1;
    }
    const FVector Local = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
    if (Local.SizeSquared2D() < FMath::Square(16.f))
    {
        return 0;
    }
    if (FMath::Abs(Local.Y) > FMath::Abs(Local.X))
    {
        return Local.Y < 0.f ? 2 : 3;
    }
    return Local.X < 0.f ? 4 : 5;
}

float AFrostHero::Cooldown(bool bFrost) const
{
    return FMath::Max(0.f, (bFrost ? FrostReady : FireReady) - GetWorld()->GetTimeSeconds());
}

float AFrostHero::CooldownMax(bool bFrost) const { return bFrost ? FrostRecharge : FireRecharge; }

float AFrostHero::CastProgress() const
{
    return ActiveSpell ? FMath::Clamp((GetWorld()->GetTimeSeconds() - CastAt) / (ReleaseAt - CastAt), 0.f, 1.f) : 0.f;
}

float AFrostHero::TakeDamage(float Amount, const FDamageEvent& Event, AController* Attacker, AActor* Causer)
{
    const float Now = GetWorld()->GetTimeSeconds();
    const bool bZombieHit = IsValid(Causer) && Causer->IsA<AFrostZombie>();
    if (!bZombieHit && Now < ImmuneUntil)
    {
        return 0.f;
    }
    const float Taken = Super::TakeDamage(Amount, Event, Attacker, Causer);
    if (Taken > 0.f)
    {
        ReactToHit(Now);
    }
    return Taken;
}

void AFrostHero::Die()
{
    Super::Die();
    bUseControllerRotationYaw = false;
    ReactToDeath();
    if (AFrostGame* Game = GetWorld()->GetAuthGameMode<AFrostGame>())
    {
        Game->EndRound();
    }
}

AFrostGame::AFrostGame()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AFrostGame::BeginPlay()
{
    Super::BeginPlay();
    StartedAt = GetWorld()->GetTimeSeconds();
    StartWave();
}

void AFrostGame::SpawnZombie(const FVector& Where, const FRotator& Facing)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    GetWorld()->SpawnActor<AFrostZombie>(ZombieClass ? ZombieClass.Get() : AFrostZombie::StaticClass(), Where, Facing, Params);
}

int32 AFrostGame::GetLivingZombieCount() const
{
    int32 Living = 0;
    for (TActorIterator<AFrostZombie> It(GetWorld()); It; ++It)
    {
        Living += It->IsAlive() ? 1 : 0;
    }
    return Living;
}

void AFrostGame::SpawnWave(bool bFirst, int32 Count, float MinDistance)
{
    APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
    const FVector Origin = Player ? Player->GetActorLocation() : FVector::ZeroVector;
    TArray<ATargetPoint*> Gates;
    if (bFirst)
    {
        for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
        {
            if (It->ActorHasTag(TEXT("First wave")))
            {
                SpawnZombie(It->GetActorLocation(), It->GetActorRotation());
            }
        }
        return;
    }

    for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("Gate")) && FVector::DistSquared2D(It->GetActorLocation(), Origin) > FMath::Square(MinDistance))
        {
            Gates.Add(*It);
        }
    }
    if (Gates.IsEmpty())
    {
        return;
    }
    Gates.Sort([&Origin](const ATargetPoint& A, const ATargetPoint& B)
    {
        return FVector::DistSquared2D(A.GetActorLocation(), Origin) < FVector::DistSquared2D(B.GetActorLocation(), Origin);
    });
    const int32 Offset = FMath::RandHelper(Gates.Num());
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const ATargetPoint* Gate = Gates[Index == 0 ? 0 : (Offset + Index) % Gates.Num()];
        const FVector Shift = Gate->GetActorRightVector() * (Index / Gates.Num()) * 125.f;
        SpawnZombie(Gate->GetActorLocation() + Shift, Gate->GetActorRotation());
    }
}

void AFrostGame::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!bFinished)
    {
        AdvanceRound(GetWorld()->GetTimeSeconds());
    }
}

float AFrostGame::GetTimeAlive() const
{
    return FMath::Max(0.f, (bFinished ? FinishedAt : GetWorld()->GetTimeSeconds()) - StartedAt);
}

float AFrostGame::GetWaveAge() const { return GetWorld()->GetTimeSeconds() - LastWaveAt; }
float AFrostGame::GetKillAge() const { return GetWorld()->GetTimeSeconds() - LastKillAt; }
