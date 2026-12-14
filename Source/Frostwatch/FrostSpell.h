#pragma once

#include "GameFramework/Actor.h"
#include "FrostSpell.generated.h"

class AFrostHero;
class AFrostZombie;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS(Abstract)
class FROSTWATCH_API AFrostSpell : public AActor
{
    GENERATED_BODY()

public:
    AFrostSpell();
    static void CastFire(AFrostHero* Hero, const FVector& Origin, const FVector& Direction);
    static void CastFrost(AFrostHero* Hero, const FVector& Direction);
    static void FrostMark(AFrostZombie* Zombie);

protected:
    UFUNCTION(BlueprintImplementableEvent, Category="Effects")
    void ConfigureEffect(int32 Kind);

    UFUNCTION(BlueprintImplementableEvent, Category="Effects")
    void PlayEffectSound();

    UFUNCTION(BlueprintCallable, Category="Effects")
    void MakeParticles(int32 Count);

    UFUNCTION(BlueprintCallable, Category="Effects")
    void StepFireball(float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category="Effects")
    void StepParticles(float DeltaSeconds, float Progress);

    UFUNCTION(BlueprintPure, Category="Effects")
    int32 EffectKind() const { return static_cast<int32>(Effect); }

    UPROPERTY(BlueprintReadOnly, Category="Effects")
    TObjectPtr<UStaticMeshComponent> Core;
    UPROPERTY(BlueprintReadOnly, Category="Effects")
    TObjectPtr<UStaticMeshComponent> Ring;
    UPROPERTY(BlueprintReadOnly, Category="Effects")
    TObjectPtr<UInstancedStaticMeshComponent> Sparks;
    UPROPERTY(BlueprintReadOnly, Category="Effects")
    TObjectPtr<UPointLightComponent> Light;
    UPROPERTY(BlueprintReadWrite, Category="Effects")
    TObjectPtr<UMaterialInstanceDynamic> Glow;
    UPROPERTY(BlueprintReadWrite, Category="Effects")
    TObjectPtr<UMaterialInstanceDynamic> RingGlow;
    UPROPERTY(BlueprintReadWrite, Category="Effects")
    float Age = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Effects")
    float Duration = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Effects")
    float GroundRadius = 0.f;

private:
    enum class EEffect : uint8 { Fireball, Explosion, Frost, Mark };

    struct FSpark
    {
        FVector Offset;
        FVector Velocity;
        float Size;
    };

    static AFrostSpell* Spawn(UWorld* World, AActor* Owner, const FVector& Origin, EEffect Kind, const FVector& Direction);
    void Setup(EEffect Kind, const FVector& Direction);
    void Detonate(const FVector& Where, AFrostZombie* DirectHit);

    TArray<FSpark> Particles;
    FVector Flight = FVector::ForwardVector;
    EEffect Effect = EEffect::Fireball;
};
