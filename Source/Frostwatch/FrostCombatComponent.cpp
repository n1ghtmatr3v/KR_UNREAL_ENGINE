#include "FrostCombatComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "FrostSpell.h"
#include "FrostCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Kismet/GameplayStatics.h"

float UFrostCombatComponent::ApplyDamage(float Amount)
{
    const float Taken = FMath::Clamp(Amount, 0.f, Health);
    Health -= Taken;
    return Taken;
}

TArray<FOverlapResult> UFrostCombatComponent::Targets(UWorld* World, const FVector& Position, float Radius, AActor* Ignore)
{
    TArray<FOverlapResult> Hits;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CombatTargets), false, Ignore);
    World->OverlapMultiByObjectType(Hits, Position, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
        FCollisionShape::MakeSphere(Radius), Query);
    return Hits;
}

bool UFrostCombatComponent::ClearPath(const FVector& Origin, const AActor* Target, AActor* Ignore)
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellOcclusion), false, Ignore);
    Query.AddIgnoredActor(Target);
    return !Target->GetWorld()->LineTraceTestByObjectType(Origin, Target->GetActorLocation(),
        FCollisionObjectQueryParams(ECC_WorldStatic), Query);
}

namespace
{
    constexpr float BlastRadius = 385.f;
    constexpr float FrostRange = 650.f;
    constexpr float FrostHalfAngle = 38.f;

}

AFrostSpell::AFrostSpell()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}

AFrostSpell* AFrostSpell::Spawn(UWorld* World, AActor* Owner, const FVector& Origin, EEffect Kind, const FVector& Direction)
{
    const TCHAR* Classes[] = { TEXT("/Game/Blueprints/BP_Fireball.BP_Fireball_C"), TEXT("/Game/Blueprints/BP_Burst.BP_Burst_C"),
        TEXT("/Game/Blueprints/BP_Spark.BP_Spark_C"), TEXT("/Game/Blueprints/BP_Spark.BP_Spark_C") };
    UClass* Class = LoadClass<AFrostSpell>(nullptr, Classes[static_cast<int32>(Kind)]);
    if (!Class)
    {
        return nullptr;
    }
    FActorSpawnParameters Params;
    Params.Owner = Owner;
    auto* Spell = World->SpawnActor<AFrostSpell>(Class, Origin, FRotator::ZeroRotator, Params);
    if (Spell)
    {
        Spell->Setup(Kind, Direction);
    }
    return Spell;
}

void AFrostSpell::Setup(EEffect Kind, const FVector& Direction)
{
    Core = FindComponentByTag<UStaticMeshComponent>(TEXT("Core"));
    Ring = FindComponentByTag<UStaticMeshComponent>(TEXT("GroundWave"));
    Sparks = FindComponentByClass<UInstancedStaticMeshComponent>();
    Light = FindComponentByClass<UPointLightComponent>();
    Effect = Kind;
    Flight = Direction;
    ConfigureEffect(static_cast<int32>(Kind));
}

void AFrostSpell::MakeParticles(int32 Count)
{
    TArray<FTransform> Instances;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FVector Random = FMath::VRand();
        const FVector Axis = Effect == EEffect::Frost
            ? Flight.RotateAngleAxis(FMath::RandRange(-FrostHalfAngle, FrostHalfAngle), FVector::UpVector)
            : Random;
        FSpark& Spark = Particles.AddDefaulted_GetRef();
        Spark.Offset = Effect == EEffect::Fireball ? Random * 19.f : Random * 11.f;
        Spark.Velocity = Axis * FMath::RandRange(240.f, Effect == EEffect::Frost ? 1150.f : 530.f);
        if (Effect != EEffect::Fireball)
        {
            Spark.Velocity.Z = FMath::RandRange(90.f, 260.f);
        }
        Spark.Size = FMath::RandRange(0.045f, 0.13f);
        Instances.Emplace(FQuat::Identity, Spark.Offset, FVector(Spark.Size));
    }
    Sparks->AddInstances(Instances, false, false, false);
}

void AFrostSpell::CastFire(AFrostHero* Hero, const FVector& Origin, const FVector& Direction)
{
    if (AFrostSpell* Orb = Spawn(Hero->GetWorld(), Hero, Origin, EEffect::Fireball, Direction))
    {
        Orb->PlayEffectSound();
    }
}

void AFrostSpell::CastFrost(AFrostHero* Hero, const FVector& Direction)
{
    const FVector Origin = Hero->GetActorLocation();
    if (AFrostSpell* Wave = Spawn(Hero->GetWorld(), Hero, Origin + FVector(0, 0, -50), EEffect::Frost, Direction))
    {
        Wave->PlayEffectSound();
    }
    const float MinimumDot = FMath::Cos(FMath::DegreesToRadians(FrostHalfAngle));
    for (const FOverlapResult& Hit : UFrostCombatComponent::Targets(Hero->GetWorld(), Origin, FrostRange, Hero))
    {
        AFrostZombie* Target = Cast<AFrostZombie>(Hit.GetActor());
        if (Target && Target->IsAlive())
        {
            const FVector Offset = Target->GetActorLocation() - Origin;
            if (Offset.SizeSquared2D() <= FMath::Square(FrostRange) && FMath::Abs(Offset.Z) < 190.f
                && FVector::DotProduct(Offset.GetSafeNormal2D(), Direction) >= MinimumDot && UFrostCombatComponent::ClearPath(Origin, Target, Hero))
            {
                Target->Chill(28.f, Hero);
            }
        }
    }
}

void AFrostSpell::FrostMark(AFrostZombie* Zombie)
{
    if (AFrostSpell* Mark = Spawn(Zombie->GetWorld(), Zombie, Zombie->GetActorLocation(), EEffect::Mark, FVector::ForwardVector))
    {
        Mark->AttachToActor(Zombie, FAttachmentTransformRules::KeepWorldTransform);
    }
}

void AFrostSpell::Detonate(const FVector& Where, AFrostZombie* DirectHit)
{
    AFrostHero* Hero = Cast<AFrostHero>(GetOwner());
    if (!Hero)
    {
        Destroy();
        return;
    }
    if (DirectHit && DirectHit->IsAlive())
    {
        DirectHit->TakeDamage(10000.f, FDamageEvent(), Hero->GetController(), Hero);
    }
    for (const FOverlapResult& Hit : UFrostCombatComponent::Targets(GetWorld(), Where, BlastRadius, Hero))
    {
        AFrostZombie* Target = Cast<AFrostZombie>(Hit.GetActor());
        if (Target && Target != DirectHit && Target->IsAlive() && UFrostCombatComponent::ClearPath(Where, Target, Hero))
        {
            FVector ClosestPoint;
            const float CapsuleDistance = Target->GetCapsuleComponent()->GetClosestPointOnCollision(Where, ClosestPoint);
            const float Distance = CapsuleDistance >= 0.f ? CapsuleDistance : FVector::Dist(Where, Target->GetActorLocation());
            const float Fraction = 1.f - FMath::Clamp(Distance / BlastRadius, 0.f, 1.f);
            if (Fraction > 0.f)
            {
                Target->Blast(58.f * Fraction, Hero);
            }
        }
    }
    if (AFrostSpell* Burst = Spawn(GetWorld(), nullptr, Where, EEffect::Explosion, FVector::ForwardVector))
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(BlastGround), false, Hero);
        FHitResult Floor;
        if (GetWorld()->LineTraceSingleByObjectType(Floor, Where + FVector(0, 0, 16), Where - FVector(0, 0, 500),
            FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        {
            Burst->Ring->SetWorldLocation(Floor.ImpactPoint + FVector(0, 0, 3));
            const float Height = Where.Z - Floor.ImpactPoint.Z;
            Burst->GroundRadius = FMath::Sqrt(FMath::Max(0.f, FMath::Square(BlastRadius) - FMath::Square(Height)));
        }
        Burst->Ring->SetVisibility(Burst->GroundRadius > 0.f);
        Burst->PlayEffectSound();
    }
    Destroy();
}

void AFrostSpell::StepFireball(float DeltaSeconds)
{
    const FVector Position = GetActorLocation();
    const FVector End = Position + Flight * 1820.f * DeltaSeconds;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Fireball), false, GetOwner());
    Query.AddIgnoredActor(this);
    FCollisionObjectQueryParams Objects(ECC_WorldStatic);
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    FHitResult Hit;
    if (GetWorld()->SweepSingleByObjectType(Hit, Position, End, FQuat::Identity, Objects, FCollisionShape::MakeSphere(19.f), Query))
    {
        Detonate(Hit.Location + Hit.ImpactNormal * 6.f, Cast<AFrostZombie>(Hit.GetActor()));
        return;
    }
    SetActorLocation(End);
    for (int32 Index = 0; Index < Particles.Num(); ++Index)
    {
        const FSpark& Spark = Particles[Index];
        const float Travel = FMath::Fmod(Age * 4.7f + Index / float(Particles.Num()), 1.f);
        const FVector PositionInTrail = Spark.Offset * (1.f + Travel) - Flight * Travel * 210.f;
        Sparks->UpdateInstanceTransform(Index, FTransform(Flight.Rotation().Quaternion(), PositionInTrail,
            FVector(Spark.Size * (1.f - 0.75f * Travel))), false, Index == Particles.Num() - 1);
    }
}

void AFrostSpell::StepParticles(float DeltaSeconds, float Progress)
{
    for (int32 Index = 0; Index < Particles.Num(); ++Index)
    {
        FSpark& Spark = Particles[Index];
        Spark.Offset += Spark.Velocity * DeltaSeconds;
        Spark.Velocity.Z -= 335.f * DeltaSeconds;
        const FRotator Rotation(Age * 220.f + Index * 32.f, Index * 57.f, Age * 110.f);
        const FVector Scale = FVector(0.58, 0.58, Effect == EEffect::Frost ? 3.4 : 1.5) * Spark.Size * (1.f - 0.72f * Progress);
        Sparks->UpdateInstanceTransform(Index, FTransform(Rotation, Spark.Offset, Scale), false, Index == Particles.Num() - 1);
    }
}
