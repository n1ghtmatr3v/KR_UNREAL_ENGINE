#pragma once

#include "Components/ActorComponent.h"
#include "FrostCombatComponent.generated.h"

struct FOverlapResult;

UCLASS(ClassGroup=(Frostwatch), meta=(BlueprintSpawnableComponent))
class FROSTWATCH_API UFrostCombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    float ApplyDamage(float Amount);
    void ResetHealth() { Health = MaxHealth; }
    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }

    static TArray<FOverlapResult> Targets(UWorld* World, const FVector& Position, float Radius, AActor* Ignore);
    static bool ClearPath(const FVector& Origin, const AActor* Target, AActor* Ignore);

private:
    UPROPERTY(EditAnywhere, Category="Health", meta=(ClampMin="1"))
    float MaxHealth = 100.f;

    float Health = 100.f;
};
