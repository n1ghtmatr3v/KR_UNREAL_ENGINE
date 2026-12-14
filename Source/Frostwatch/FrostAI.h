#pragma once

#include "AIController.h"
#include "FrostAI.generated.h"

UENUM()
enum class EFrostAction : uint8
{
    Finish, Attack, Recover, Roar, Slow, Run, Walk, Idle
};

UCLASS()
class FROSTWATCH_API AFrostAI : public AAIController
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Zombie")
    static void RunAction(AAIController* AI, APawn* Controlled, int32 Action, float Delta);

protected:
    virtual void OnPossess(APawn* InPawn) override;
};
