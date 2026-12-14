#pragma once

#include "GameFramework/GameModeBase.h"
#include "FrostGame.generated.h"

class AFrostZombie;
class USoundBase;

UCLASS()
class FROSTWATCH_API AFrostGame : public AGameModeBase
{
    GENERATED_BODY()

public:
    AFrostGame();
    virtual void Tick(float DeltaSeconds) override;
    UFUNCTION(BlueprintImplementableEvent, Category="Round")
    void ZombieDown(AFrostZombie* Zombie);
    UFUNCTION(BlueprintImplementableEvent, Category="Round")
    void EndRound();
    UFUNCTION(BlueprintPure, Category="Round")
    int32 GetKills() const { return Kills; }

    UFUNCTION(BlueprintPure, Category="Round")
    int32 GetWave() const { return Wave; }

    UFUNCTION(BlueprintPure, Category="Round")
    float GetTimeAlive() const;

    UFUNCTION(BlueprintPure, Category="Round")
    float GetWaveAge() const;

    UFUNCTION(BlueprintPure, Category="Round")
    float GetKillAge() const;
    UFUNCTION(BlueprintPure, Category="Round")
    bool IsFinished() const { return bFinished; }

protected:
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Waves")
    void StartWave();

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Waves")
    void ScheduleWave(int32 Number, float Started);

    UFUNCTION(BlueprintImplementableEvent, Category="Waves")
    void AdvanceRound(float Now);

    UFUNCTION(BlueprintCallable, Category="Waves")
    void SpawnWave(bool bFirst, int32 Count, float MinDistance);

    UFUNCTION(BlueprintPure, Category="Waves")
    int32 GetLivingZombieCount() const;

    UPROPERTY(BlueprintReadWrite, Category="Waves")
    float NextWaveAt = 0.f;

    UPROPERTY(EditDefaultsOnly, Category="Waves")
    TSubclassOf<AFrostZombie> ZombieClass;

    UPROPERTY(BlueprintReadWrite, Category="Round")
    int32 Kills = 0;
    UPROPERTY(BlueprintReadWrite, Category="Round")
    int32 Wave = 0;
    UPROPERTY(BlueprintReadWrite, Category="Round")
    float StartedAt = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Round")
    float LastWaveAt = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Round")
    float LastKillAt = -100.f;
    UPROPERTY(BlueprintReadWrite, Category="Round")
    float FinishedAt = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Round")
    bool bFinished = false;

private:
    void SpawnZombie(const FVector& Where, const FRotator& Facing);
};
