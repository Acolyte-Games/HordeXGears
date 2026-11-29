// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Audio/CoralisWeaponSoundSet.h"
#include "Combat/CoralisHeatModel.h"
#include "Components/ActorComponent.h"
#include "CoralisWeaponAudioComponent.generated.h"

class UAudioComponent;
class UCoralisHeatScrubWave;
class UCoralisWeaponComponent;

/**
 * Plays the carried weapon's sound set on this machine. It listens for shots and watches the heat state, which every
 * machine has, so nothing about sound is sent over the network. The sound set comes from the weapon settings.
 */
UCLASS(ClassGroup = (Coralis), meta = (BlueprintSpawnableComponent))
class WAVESHOOTERPROTO_API UCoralisWeaponAudioComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoralisWeaponAudioComponent();

	/** Plays the "custom event" rules with this name, on this machine only. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Weapon")
	void PlayCustomWeaponSound(FName Event);

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** What is remembered about one rule of the sound set. */
	struct FRuleState
	{
		double LastPlayTime = -1.e9;
		int32 LastVariation = INDEX_NONE;

		// "While" rules.
		bool bActive = false;
		bool bStarted = false;
		double NextStartTime = 0.0;
		TWeakObjectPtr<UAudioComponent> Sound;
		float BaseVolume = 1.f;
		float BasePitch = 1.f;
		double NextPositionLogTime = 0.0;

		// Hold and fade rules: how far faded in, whether the rising heat is feeding it, and the heat it holds at.
		float Gain = 0.f;
		bool bFed = false;
		float HeldHeat = 0.f;
	};

	/** A "moment" sound that waits out its delay, or may have to be cut off later. */
	struct FOneShot
	{
		int32 Rule = INDEX_NONE;
		double PlayTime = 0.0;
		ECoralisHeatPhase Phase = ECoralisHeatPhase::Ready;
		bool bWaiting = false;
		TWeakObjectPtr<UAudioComponent> Sound;
	};

	UFUNCTION()
	void HandleShotFired(FVector Start, FVector End);

	UCoralisWeaponComponent* GetWeapon() const;
	const UCoralisWeaponSoundSet* GetSoundSet() const;
	const FCoralisWeaponSoundListener& GetListener(const UCoralisWeaponSoundSet& Set) const;
	bool IsRuleForListener(const FCoralisWeaponSoundRule& Rule) const;
	/** Starts over when the sound set or its number of rules changes. */
	bool SyncRules(const UCoralisWeaponSoundSet* Set);

	void FireTrigger(ECoralisWeaponSoundTrigger Trigger, float HeatFraction, ECoralisHeatPhase Phase, FName CustomEvent = NAME_None);
	bool IsStateActive(const FCoralisWeaponSoundRule& Rule, const FRuleState& State, const FCoralisHeatState& Heat, float HeatFraction) const;
	void UpdateStates(const UCoralisWeaponSoundSet& Set, const FCoralisHeatState& Heat, float HeatFraction, float DeltaTime);
	/** How much heat unbroken fire adds in a second, as a fraction of max heat. */
	float GetFiringHeatRate() const;
	/** The heat a sweet spot rule starts at and the end of the window. False when the weapon has no sweet spot. */
	bool GetSweetSpotRange(const FCoralisWeaponSoundRule& Rule, float& OutStartHeat, float& OutWindowStart, float& OutWindowEnd) const;
	/** Where in its file a sound that follows the heat should be (s). */
	float GetScrubTargetTime(const FCoralisWeaponSoundRule& Rule, const UCoralisHeatScrubWave& Scrub, float HeatFraction) const;
	void UpdateOneShots(const UCoralisWeaponSoundSet& Set, ECoralisHeatPhase Phase, float HeatFraction);

	UAudioComponent* PlayRule(const UCoralisWeaponSoundSet& Set, int32 RuleIndex, float HeatFraction, bool bFadeIn, float* OutBaseVolume = nullptr, float* OutBasePitch = nullptr, float Gain = 1.f);
	/** The version of a sound whose position follows the heat, or null when the sound can't be played that way. */
	UCoralisHeatScrubWave* MakeScrubWave(const UCoralisWeaponSoundSet& Set, const FCoralisWeaponSoundRule& Rule, USoundBase* Sound, UObject* Outer, float HeatFraction) const;

	/** How often the debug log reports the position of a sound that follows the heat (s). */
	static constexpr double PositionLogInterval = 0.2;
	/** A smaller step up than this is not the heat going up (network corrections move it a little). */
	static constexpr float MinHeatRise = 0.005f;
	/** The volume a fading sound starts from; at exactly zero the engine may not start it at all. */
	static constexpr float MinStartGain = 0.001f;

	static void GetHeatScale(const FCoralisWeaponSoundRule& Rule, float HeatFraction, float& OutVolume, float& OutPitch);
	static void StopSound(TWeakObjectPtr<UAudioComponent>& Sound, float FadeOutTime);
	void StopEverything(const UCoralisWeaponSoundSet* Set, bool bFade);

	TArray<FRuleState> RuleStates;
	TArray<FOneShot> OneShots;
	TWeakObjectPtr<const UCoralisWeaponSoundSet> ActiveSet;
	ECoralisHeatPhase LastPhase = ECoralisHeatPhase::Ready;
	float LastHeatFraction = 0.f;
	double LastHeatRiseTime = -1.e9;
};
