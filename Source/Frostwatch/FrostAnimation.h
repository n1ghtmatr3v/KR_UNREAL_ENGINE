#pragma once

#include "Animation/AnimInstance.h"
#include "FrostAnimation.generated.h"

class UAnimSequence;
class UAnimSequenceBase;

UCLASS()
class FROSTWATCH_API UFrostAnimation : public UAnimInstance
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintImplementableEvent, Category="Pose")
    void SetClip(UAnimSequence* Clip, bool bLoop, float Rate = 1.f);

    UPROPERTY(BlueprintReadWrite, Category="Pose")
    TObjectPtr<UAnimSequence> CurrentClip;

    UPROPERTY(BlueprintReadWrite, Category="Pose")
    TObjectPtr<UAnimSequence> PreviousClip;

    UPROPERTY(BlueprintReadWrite, Category="Pose")
    float CurrentTime = 0.f;

    UPROPERTY(BlueprintReadWrite, Category="Pose")
    float PreviousTime = 0.f;

    UPROPERTY(BlueprintReadWrite, Category="Pose")
    float Blend = 1.f;

    UPROPERTY(BlueprintReadWrite, Category="Pose")
    float PlayRate = 1.f;
    UPROPERTY(BlueprintReadWrite, Category="Pose")
    bool bLooping = true;
};
