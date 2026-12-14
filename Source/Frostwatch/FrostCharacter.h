#pragma once

#include "GameFramework/Character.h"
#include "FrostCharacter.generated.h"

class UAnimSequence;
class UCameraComponent;
class UPointLightComponent;
class USceneComponent;
class USoundBase;
class USphereComponent;
class USpringArmComponent;
class UFrostCombatComponent;
class AFrostZombie;
enum class EFrostAction : uint8;

UCLASS(Abstract)
class FROSTWATCH_API AFrostCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AFrostCharacter();
    UFUNCTION(BlueprintPure, Category="Health")
    bool IsAlive() const { return GetHealth() > 0.f; }

    UFUNCTION(BlueprintPure, Category="Health")
    float GetHealth() const;

    UFUNCTION(BlueprintPure, Category="Health")
    float GetMaxHealth() const;

    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Attacker, AActor* Causer) override;

protected:
    virtual void BeginPlay() override;
    UFUNCTION(BlueprintCallable, Category="Animation")
    float Pose(FName Name, bool bLoop, float Rate = 1.f);

    UFUNCTION(BlueprintCallable, Category="Movement")
    void ChangeSpeed(float Speed);
    virtual void Die();

private:
    UPROPERTY(VisibleAnywhere, Category="Health")
    TObjectPtr<UFrostCombatComponent> Combat;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TMap<FName, TObjectPtr<UAnimSequence>> Clips;
};

UCLASS(Abstract)
class FROSTWATCH_API AFrostHero : public AFrostCharacter
{
    GENERATED_BODY()

public:
    virtual void PossessedBy(AController* NewController) override;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Attacker, AActor* Causer) override;
    UFUNCTION(BlueprintPure, Category="Spells")
    float Cooldown(bool bFrost) const;

    UFUNCTION(BlueprintPure, Category="Spells")
    float CooldownMax(bool bFrost) const;
    UFUNCTION(BlueprintPure, Category="Health")
    float HitFlash() const { return DamageFlash; }
    UFUNCTION(BlueprintPure, Category="Spells")
    float CastProgress() const;
    UFUNCTION(BlueprintPure, Category="Spells")
    bool IsFrostCasting() const { return ActiveSpell == 2; }
    UFUNCTION(BlueprintPure, Category="Controls")
    bool HasUsedControls() const { return bHasUsedControls; }

    UFUNCTION(BlueprintPure, Category="Controls")
    FVector MovementAxis(bool bRight) const;

    UFUNCTION(BlueprintCallable, Category="Controls")
    void MarkControlInput() { bHasUsedControls = true; }

    UFUNCTION(BlueprintCallable, Category="Controls")
    void SetWalking(bool bEnabled) { bWalking = bEnabled; }

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Spells")
    void StartSpell(int32 Spell);

protected:
    virtual void BeginPlay() override;
    virtual void Die() override;

    UFUNCTION(BlueprintCallable, Category="Spells")
    void ReleaseSpell();

    UFUNCTION(BlueprintCallable, Category="Controls")
    void UpdateCamera();

    UFUNCTION(BlueprintPure, Category="Animation")
    int32 MovementPose() const;

    UFUNCTION(BlueprintImplementableEvent, Category="Health")
    void ReactToHit(float Now);

    UFUNCTION(BlueprintImplementableEvent, Category="Health")
    void ReactToDeath();

private:
    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;

protected:
    UPROPERTY(BlueprintReadOnly, Category="Spells")
    TObjectPtr<UPointLightComponent> CastLight;

    UPROPERTY(EditDefaultsOnly, Category="Spells")
    float FireRecharge = 1.12f;

    UPROPERTY(EditDefaultsOnly, Category="Spells")
    float FrostRecharge = 4.5f;

    UPROPERTY(BlueprintReadWrite, Category="Spells")
    float FireReady = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Spells")
    float FrostReady = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Spells")
    float CastAt = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Spells")
    float ReleaseAt = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Spells")
    float CastEnd = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Health")
    float ImmuneUntil = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Health")
    float DamageFlash = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Health")
    float HurtUntil = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Spells")
    int32 ActiveSpell = 0;
    UPROPERTY(BlueprintReadWrite, Category="Spells")
    bool bReleased = false;
    UPROPERTY(BlueprintReadWrite, Category="Controls")
    bool bWalking = false;
    UPROPERTY(BlueprintReadWrite, Category="Controls")
    bool bHasUsedControls = false;
};

UENUM(BlueprintType)
enum class EZombieState : uint8
{
    Idle, Walk, Roar, Run, Attack, Stagger, Frozen, Slow, Dead, Recover
};

UCLASS()
class FROSTWATCH_API AFrostZombie : public AFrostCharacter
{
    GENERATED_BODY()

public:
    AFrostZombie();
    virtual void Tick(float DeltaSeconds) override;
    void Blast(float Damage, AFrostHero* Hero);
    void Chill(float Damage, AFrostHero* Hero);
    void PlayAction(EFrostAction Action, AFrostHero* Hero, float DeltaSeconds);
    EZombieState GetState() const { return State; }

protected:
    virtual void BeginPlay() override;
    virtual void Die() override;

    UFUNCTION(BlueprintImplementableEvent, Category="Zombie")
    void StateChanged(int32 Mode, float Started);

    UFUNCTION(BlueprintImplementableEvent, Category="Zombie")
    void Act(int32 Action, int32 Mode, AFrostHero* Hero, float Delta, float Now);

    UFUNCTION(BlueprintImplementableEvent, Category="Zombie")
    void ReactToBlast();

    UFUNCTION(BlueprintImplementableEvent, Category="Zombie")
    void ReactToFrost();

    UFUNCTION(BlueprintCallable, Category="Zombie")
    void ShowFrost();

    UFUNCTION(BlueprintCallable, Category="Zombie")
    void SetState(int32 Mode);

    UFUNCTION(BlueprintCallable, Category="Zombie")
    void Chase(AFrostHero* Hero, float Now);

    UFUNCTION(BlueprintCallable, Category="Zombie")
    void Swing(AFrostHero* Hero, float Now);

    UFUNCTION(BlueprintCallable, Category="Zombie")
    void Face(const AFrostHero* Hero, float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category="Zombie")
    void Stop();

private:
    void Enter(EZombieState Next);
    bool CanReach(const AFrostHero* Hero) const;
    FVector ClawPosition() const;

    UPROPERTY(EditAnywhere, Category="Zombie", meta=(ClampMin="100"))
    float AlertRadius = 1600.f;

    UPROPERTY(EditAnywhere, Category="Zombie", meta=(ClampMin="100"))
    float RoarRadius = 580.f;

    UPROPERTY(EditAnywhere, Category="Zombie", meta=(ClampMin="50"))
    float AttackRange = 128.f;

    UPROPERTY(EditAnywhere, Category="Zombie", meta=(ClampMin="1"))
    float BiteDamage = 16.f;

    UPROPERTY(VisibleAnywhere, Category="Zombie")
    TObjectPtr<USphereComponent> Claw;

    UPROPERTY(VisibleInstanceOnly, Category="Zombie")
    EZombieState State = EZombieState::Idle;

    FName HandBone;
    float MoveAt = 0.f;
    float NextAttack = 0.f;
protected:
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    float SlowUntil = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    bool bAggro = false;
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    float StateStart = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    float StateEnd = 0.f;
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    bool bEnraged = false;
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    bool bDidRoar = false;
    UPROPERTY(BlueprintReadWrite, Category="Zombie")
    bool bDidHit = false;
};
