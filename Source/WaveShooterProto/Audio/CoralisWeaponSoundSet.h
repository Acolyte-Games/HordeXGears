// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "CoralisWeaponSoundSet.generated.h"

struct FCoralisScrubClip;
class USoundAttenuation;
class USoundWave;
class USoundBase;
class USoundConcurrency;

/** What makes a weapon sound play. The first group plays once at a moment, the second lasts as long as a state does. */
UENUM(BlueprintType)
enum class ECoralisWeaponSoundTrigger : uint8
{
	Shot UMETA(DisplayName = "Moment: shot fired"),
	Jam UMETA(DisplayName = "Moment: weapon jams"),
	JamEnd UMETA(DisplayName = "Moment: jam is over"),
	VentStart UMETA(DisplayName = "Moment: normal vent starts"),
	SweetVentStart UMETA(DisplayName = "Moment: sweet spot vent starts"),
	VentEnd UMETA(DisplayName = "Moment: any vent is over"),
	HeatLevel UMETA(DisplayName = "While: heat is high"),
	PassiveCooling UMETA(DisplayName = "While: cooling by itself after firing"),
	Venting UMETA(DisplayName = "While: venting"),
	Jammed UMETA(DisplayName = "While: jammed"),
	Custom UMETA(DisplayName = "Moment: custom event (called by name)")
};

/** One sound rule. Several rules can share a trigger to layer sounds, or to give different listeners different ones. */
USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisWeaponSoundRule
{
	GENERATED_BODY()

	/** Only a name for this list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	ECoralisWeaponSoundTrigger Trigger = ECoralisWeaponSoundTrigger::Shot;

	/** The name Play Custom Weapon Sound is called with. Those calls are only heard on the machine that makes them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule", meta = (EditCondition = "Trigger == ECoralisWeaponSoundTrigger::Custom", EditConditionHides))
	FName CustomEvent;

	/** One is picked at random each time, never the same one twice in a row. Wave, cue or MetaSound. Empty = silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rule")
	TArray<TObjectPtr<USoundBase>> Sounds;

	// --- Who hears it ---

	/** The weapon of the player at this screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Played For")
	bool bOwnWeapon = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Played For")
	bool bOtherPlayers = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Played For")
	bool bEnemies = true;

	// --- Level ---

	/** Volume multiplier, picked at random between the two on each play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FFloatInterval Volume = FFloatInterval(1.f, 1.f);

	/** Pitch multiplier, picked at random between the two on each play. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	FFloatInterval Pitch = FFloatInterval(1.f, 1.f);

	// --- Timing ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0", Units = "Seconds"))
	float Delay = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0", Units = "Seconds"))
	float FadeInTime = 0.f;

	/** Used when the sound is cut short: its state ends, or the character dies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0", Units = "Seconds"))
	float FadeOutTime = 0.15f;

	/** Starts this far into the file, to skip a quiet beginning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0", Units = "Seconds"))
	float StartOffset = 0.f;

	/** The rule does not play again sooner than this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing", meta = (ClampMin = "0", Units = "Seconds"))
	float MinInterval = 0.f;

	/** "While" rules: start the sound again whenever it finishes, for as long as the state lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing")
	bool bLoop = false;

	/** "Moment" rules: cut the sound off as soon as the weapon leaves the state it was in (ready, venting or jammed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Timing")
	bool bStopWhenStateChanges = false;

	// --- Heat (fractions of max heat) ---

	/** "While" rules start at this heat or above. "Moment" rules are skipped below it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (ClampMin = "0", ClampMax = "1"))
	float MinHeat = 0.f;

	/** "While" rules stop when heat drops to this. Keep it at or below Min Heat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (ClampMin = "0", ClampMax = "1"))
	float StopHeat = 0.f;

	/** "While: heat is high" rules: stay silent while the weapon is venting or jammed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (EditCondition = "Trigger == ECoralisWeaponSoundTrigger::HeatLevel", EditConditionHides))
	bool bSilentWhileVentingOrJammed = false;

	/** Volume and pitch also change with the heat, going from the "at min" values at Min Heat to the "at max" ones at full heat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat")
	bool bFollowHeat = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (ClampMin = "0", EditCondition = "bFollowHeat"))
	float VolumeAtMinHeat = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (ClampMin = "0", EditCondition = "bFollowHeat"))
	float VolumeAtMaxHeat = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (ClampMin = "0.01", EditCondition = "bFollowHeat"))
	float PitchAtMinHeat = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (ClampMin = "0.01", EditCondition = "bFollowHeat"))
	float PitchAtMaxHeat = 1.f;

	/**
	 * "While" rules: volume drawn over the heat bar (time 0..1 = heat, value = volume multiplier). With any key in it,
	 * it is used instead of Volume At Min Heat and Volume At Max Heat. Empty = not used.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heat", meta = (XAxisName = "Heat", YAxisName = "Volume"))
	FRuntimeFloatCurve VolumeOverHeat;

	// --- Hold and fade ---

	/**
	 * "While: heat is high" rules: the sound is only fed while the heat is going up. When it stops going up, or is under
	 * Min Heat, the sound stays at the spot it reached and fades out; it never follows the heat back down.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold and Fade", meta = (EditCondition = "Trigger == ECoralisWeaponSoundTrigger::HeatLevel"))
	bool bHoldAndFade = false;

	/** How long the fade out takes once the heat stops going up. Fade In Time is how fast it comes back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold and Fade", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bHoldAndFade"))
	float HoldFadeTime = 1.5f;

	/** The heat still counts as going up this long after its last step. Keep it above the time between two shots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Hold and Fade", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bHoldAndFade"))
	float RiseGraceTime = 0.2f;

	// --- Sweet spot ---

	/**
	 * "While: heat is high" rules: timed to the sweet spot window, wherever it is this time, instead of to Min Heat.
	 * With Position Follows Heat the file runs at its own speed while firing, so that Sweet Spot File Time is reached
	 * as the heat enters the window.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sweet Spot", meta = (EditCondition = "Trigger == ECoralisWeaponSoundTrigger::HeatLevel"))
	bool bTiedToSweetSpot = false;

	/** How long before the sweet spot the sound starts, in seconds of unbroken fire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sweet Spot", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bTiedToSweetSpot"))
	float SweetSpotLeadTime = 1.f;

	/** The moment in the file that belongs to the start of the window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sweet Spot", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bTiedToSweetSpot && bPositionFollowsHeat"))
	float SweetSpotFileTime = 0.f;

	/** Stops once the heat is past the end of the window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sweet Spot", meta = (EditCondition = "bTiedToSweetSpot"))
	bool bSilentPastSweetSpot = true;

	// --- Throttle ---

	/**
	 * "While" rules: the heat bar sets where in the file the sound is, over the whole bar. Rising heat plays the file
	 * forward, falling heat plays it backwards, and steady heat keeps it going at that spot. Zero heat is at Start Offset.
	 * Needs a plain wave file (no cue or MetaSound); Loop is not used.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throttle")
	bool bPositionFollowsHeat = false;

	/** Where in the file full heat is. 0 = the end of the file. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throttle", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bPositionFollowsHeat"))
	float FullHeatTime = 0.f;

	/** How long the position takes to catch up with the heat, which goes up in steps with each shot. Higher = smoother, later. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throttle", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bPositionFollowsHeat"))
	float PositionSmoothingTime = 0.12f;

	/**
	 * While the heat holds still or rises gently, this much of the file around the spot keeps playing on and then starts
	 * over. Higher = less stutter, but the held sound wanders further from the spot. 0 = repeat the spot itself.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throttle", meta = (ClampMin = "0", ClampMax = "1", Units = "Seconds", EditCondition = "bPositionFollowsHeat"))
	float HoldWindowTime = 0.3f;

	/** 0 = the held stretch repeats evenly (for rhythms), 1 = each repeat starts somewhere else (for steady tones). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throttle", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bPositionFollowsHeat"))
	float HoldRandomness = 1.f;

	/** Length of the overlapping pieces the sound is built from. Shorter follows faster, longer keeps low tones cleaner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Throttle", meta = (ClampMin = "0.02", ClampMax = "0.25", Units = "Seconds", EditCondition = "bPositionFollowsHeat"))
	float GrainTime = 0.08f;

	/** How far a piece may be shifted to line up with the one before it. About one cycle of the lowest tone in the file. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Throttle", meta = (ClampMin = "0", ClampMax = "0.03", Units = "Seconds", EditCondition = "bPositionFollowsHeat"))
	float GrainAlignTime = 0.012f;

	// --- Space ---

	/** Distance falloff for this rule only. Empty = the listener group's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Space")
	TObjectPtr<USoundAttenuation> AttenuationOverride;

	/** Limit how many play at once with the listener group's concurrency asset. Turn off for sounds that must not be dropped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Space")
	bool bUseGroupConcurrency = true;

	/** A concurrency asset for this rule only. Used instead of the listener group's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Space")
	TObjectPtr<USoundConcurrency> ConcurrencyOverride;
};

/** How one group of weapons is heard: your own, other players' or the enemies'. */
USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisWeaponSoundListener
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
	bool bEnabled = true;

	/** Applied on top of each rule's volume. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group", meta = (ClampMin = "0"))
	float VolumeScale = 1.f;

	/** Applied on top of each rule's pitch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group", meta = (ClampMin = "0.01"))
	float PitchScale = 1.f;

	/** Play straight into the ears, with no position and no distance falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
	bool bPlay2D = false;

	/** Distance falloff and how the sound sits in space. Empty = whatever the sound asset has. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group", meta = (EditCondition = "!bPlay2D"))
	TObjectPtr<USoundAttenuation> Attenuation;

	/** How many of these sounds may play at once. Empty = no limit beyond the sound asset's own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
	TObjectPtr<USoundConcurrency> Concurrency;
};

/** The audio of a wave that a throttle rule plays, kept for packaged games, which can't read it from the wave itself. */
USTRUCT()
struct FCoralisCookedScrubClip
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<USoundWave> Wave;

	UPROPERTY()
	int32 NumChannels = 0;

	UPROPERTY()
	int32 SampleRate = 0;

	/** Interleaved 16 bit samples. */
	UPROPERTY()
	TArray<uint8> Pcm;
};

/**
 * Every sound one weapon makes. Add a rule for a new sound; make a copy of the asset for another weapon.
 * Sounds are cosmetic: each machine plays them itself from what it sees the weapon do.
 */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisWeaponSoundSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (TitleProperty = "Name"))
	TArray<FCoralisWeaponSoundRule> Rules;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Listeners")
	FCoralisWeaponSoundListener OwnWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Listeners")
	FCoralisWeaponSoundListener OtherPlayers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Listeners")
	FCoralisWeaponSoundListener Enemies;

	/** A looping sound that could not play (out of range, over a limit) is tried again after this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, AdvancedDisplay, Category = "Sounds", meta = (ClampMin = "0.05", Units = "Seconds"))
	float LoopRetryTime = 0.25f;

	/** The audio of a wave, for a rule with Position Follows Heat. Null when it can't be read. */
	TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe> GetScrubClip(USoundWave* Wave) const;

#if WITH_EDITOR
	virtual void PreSave(FObjectPreSaveContext SaveContext) override;
#endif

private:
	/** Only filled in the cooked copy of the asset. */
	UPROPERTY()
	TArray<FCoralisCookedScrubClip> CookedScrubClips;

	/** Decoded waves; the key changes when a wave is imported again. */
	mutable TMap<FString, TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe>> ScrubClipCache;
};
