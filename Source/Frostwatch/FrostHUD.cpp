#include "FrostHUD.h"
#include "FrostCharacter.h"
#include "FrostGame.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void AFrostHUD::Block(float X, float Y, float W, float H, FLinearColor Color)
{
    DrawRect(Color, X * Scale, Y * Scale, W * Scale, H * Scale);
}

void AFrostHUD::Label(const FString& Value, float X, float Y, float Size, FLinearColor Color, bool bCenter)
{
    FCanvasTextItem Text(FVector2D(X * Scale, Y * Scale), FText::FromString(Value), GEngine->GetLargeFont(), Color);
    Text.Scale = FVector2D(Size * 1.65f * Scale);
    Text.bCentreX = bCenter;
    Text.EnableShadow(FLinearColor(0, 0, 0, 0.85f), FVector2D(1.f, 1.f));
    Canvas->DrawItem(Text);
}

FString AFrostHUD::ClockText(float Seconds)
{
    const int32 Whole = FMath::FloorToInt(Seconds);
    return FString::Printf(TEXT("%02d:%02d"), Whole / 60, Whole % 60);
}

FString AFrostHUD::CountText(int32 Value) { return FString::Printf(TEXT("%02d"), Value); }
FString AFrostHUD::CooldownText(float Seconds) { return Seconds > 0.f ? FString::Printf(TEXT("%.1f s"), Seconds) : TEXT("READY"); }

FString AFrostHUD::RoundText(const AFrostGame* Game)
{
    const FString Time = ClockText(Game->GetTimeAlive());
    if (Game->IsFinished())
    {
        return FString::Printf(TEXT("%s   /   УБИТО: %d   /   ВОЛНА: %d"), *Time, Game->GetKills(), Game->GetWave());
    }
    return FString::Printf(TEXT("%s   /   УБИТО %02d   /   ВОЛНА %02d"), *Time, Game->GetKills(), Game->GetWave());
}

FString AFrostHUD::VitalsText(const AFrostHero* Hero)
{
    return FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Hero->GetHealth()), FMath::RoundToInt(Hero->GetMaxHealth()));
}

void AFrostHUD::DrawHUD()
{
    Super::DrawHUD();
    const AFrostHero* Hero = Cast<AFrostHero>(GetOwningPawn());
    const AFrostGame* Game = GetWorld()->GetAuthGameMode<AFrostGame>();
    if (!Canvas || !Hero || !Game)
    {
        return;
    }
    Scale = FMath::Max(0.1f, FMath::Min(Canvas->SizeX / 1440.f, Canvas->SizeY / 810.f));
    DrawFrame(Game, Hero, Canvas->SizeX / Scale, Canvas->SizeY / Scale);
}
