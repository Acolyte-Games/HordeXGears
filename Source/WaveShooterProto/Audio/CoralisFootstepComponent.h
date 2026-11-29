// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Audio/CoralisFootstepSettings.h"
#include "Components/ActorComponent.h"
#include "CoralisFootstepComponent.generated.h"

class ACoralisCharacterBase;

/**
 * Plays a character's footsteps on this machine. It watches the animated feet and the movement state every machine has,
 * so nothing about footsteps is sent over the network. Without settings it does nothing.
 */
UCLASS(ClassGroup = (Coralis), meta = (BlueprintSpawnableComponent))
class WAVESHOOTERPROTO_API UCoralisFootstepComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoralisFootstepComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|Footsteps")
	TObjectPtr<UCoralisFootstepSettings> Settings;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	ECoralisFootstepGait GetGait(const ACoralisCharacterBase& Character, float Speed) const;
	bool CanStep(const ACoralisCharacterBase& Character, float Speed) const;
	bool IsInEarshot(const FVector& Location) const;
	void PlayStep(const ACoralisCharacterBase& Character, ECoralisFootstepGait Gait, const FVector& Location, FName Source);

	/** What is known about one watched foot. Heights are in the animated pose. */
	struct FFoot
	{
		bool bTracked = false;
		/** It has risen far enough that coming down is a step. */
		bool bLifted = false;
		float Low = 0.f;
		float Peak = 0.f;
		float LastHeight = 0.f;
		double LastStepTime = -1.e9;
	};

	/** True when this height completes a step of this foot. */
	bool FollowFoot(FFoot& Foot, float Height, float DeltaTime) const;

	/** One per watched bone. */
	TArray<FFoot> Feet;
	float StrideCovered = 0.f;
	double LastStrideStepTime = -1.e9;
	int32 LastVariation = INDEX_NONE;
};
