#pragma once

#include "GameFramework/HUD.h"
#include "FrostHUD.generated.h"

class AFrostGame;
class AFrostHero;

UCLASS()
class FROSTWATCH_API AFrostHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

protected:
    UFUNCTION(BlueprintCallable, Category="Canvas")
    void Block(float X, float Y, float Width, float Height, FLinearColor Color);

    UFUNCTION(BlueprintCallable, Category="Canvas")
    void Label(const FString& Value, float X, float Y, float Size, FLinearColor Color, bool bCenter = false);

    UFUNCTION(BlueprintPure, Category="Canvas")
    static FString ClockText(float Seconds);

    UFUNCTION(BlueprintPure, Category="Canvas")
    static FString CountText(int32 Value);

    UFUNCTION(BlueprintPure, Category="Canvas")
    static FString CooldownText(float Seconds);

    UFUNCTION(BlueprintPure, Category="Canvas")
    static FString RoundText(const AFrostGame* Game);

    UFUNCTION(BlueprintPure, Category="Canvas")
    static FString VitalsText(const AFrostHero* Hero);

    UFUNCTION(BlueprintImplementableEvent, Category="Canvas")
    void DrawFrame(const AFrostGame* Game, const AFrostHero* Hero, float Width, float Height);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawStatus(const AFrostGame* Game, float Width);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawAim(float Width, float Height, float Cast, bool bFrost);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawEquipment(const AFrostHero* Hero, float Width, float Height);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawControls(float Width, float Height);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawSummary(const AFrostGame* Game, float Width, float Height, bool bPaused);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawDamage(float Width, float Height, float Amount);

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Canvas")
    void DrawWave(float Width, bool bFirst);

private:
    float Scale = 1.f;
};
