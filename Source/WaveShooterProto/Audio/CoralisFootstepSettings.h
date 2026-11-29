// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Audio/CoralisWeaponSoundSet.h"
#include "Engine/DataAsset.h"
#include "CoralisFootstepSettings.generated.h"

class USoundBase;

/** How a character is moving when a foot comes down. */
UENUM(BlueprintType)
enum class ECoralisFootstepGait : uint8
{
	Walk,
	Run,
	Sprint,
	Crouch
};

/** How a step is noticed. */
UENUM(BlueprintType)
enum class ECoralisFootstepMethod : uint8
{
	/** Follows the feet in the animation. A body that is not on screen is not animated, so those use the stride length. */
	FeetThenStride UMETA(DisplayName = "Feet, stride length when off screen"),
	StrideOnly UMETA(DisplayName = "Stride length only")
};

/** One sound of a footstep list. */
USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisFootstepSound
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps")
	TObjectPtr<USoundBase> Sound;

	/** Playback begins this far into the file, to cut off silence before the step. Measured in the file, whatever the pitch. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps", meta = (ClampMin = "0", Units = "Seconds"))
	float StartFrom = 0.f;
};

/** The sound of one way of moving. */
USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisFootstepGaitSound
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps")
	bool bEnabled = true;

	/** Used instead of the shared list. Empty = the shared list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps", meta = (TitleProperty = "Sound"))
	TArray<FCoralisFootstepSound> StepSounds;

	/** Volume multiplier, picked at random between the two on each step. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps")
	FFloatInterval Volume = FFloatInterval(1.f, 1.f);

	/** Pitch multiplier, picked at random between the two on each step. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps")
	FFloatInterval Pitch = FFloatInterval(1.f, 1.f);

	/** Ground covered by one step. Only used where the feet are not followed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Footsteps", meta = (ClampMin = "10", Units = "Centimeters"))
	float StrideLength = 105.f;
};

/**
 * The footsteps of a character: which sounds, how loud for each way of moving and each listener, and when a step counts.
 * Set it on the Footsteps component of a character. Each machine plays footsteps for itself.
 */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisFootstepSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	UCoralisFootstepSettings();

	const FCoralisFootstepGaitSound& GetGait(ECoralisFootstepGait Gait) const;

	/** The shared list. One is picked at random on each step, never the same one twice in a row. Empty = silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (TitleProperty = "Sound"))
	TArray<FCoralisFootstepSound> StepSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaits")
	FCoralisFootstepGaitSound Walk;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaits")
	FCoralisFootstepGaitSound Run;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaits")
	FCoralisFootstepGaitSound Sprint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaits")
	FCoralisFootstepGaitSound Crouch;

	/** Slower than this counts as walking, faster as running. Sprinting and crouching are known by themselves. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gaits", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float RunSpeed = 220.f;

	/** The player at this screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Played For")
	FCoralisWeaponSoundListener OwnSteps;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Played For")
	FCoralisWeaponSoundListener OtherPlayers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Played For")
	FCoralisWeaponSoundListener Enemies;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection")
	ECoralisFootstepMethod Method = ECoralisFootstepMethod::FeetThenStride;

	/** The bones watched, one for each foot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection")
	TArray<FName> FootBones;

	/** A foot has to rise this far above its own lowest point before it can step again. Lower = also catches flatter steps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0.1", Units = "Centimeters"))
	float SwingRise = 3.f;

	/**
	 * The step sounds when a lifted foot has come down until this share of its lift is left. 0 = all the way down.
	 * Higher = earlier.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", ClampMax = "1"))
	float LandFraction = 0.1f;

	/** A foot that stops going down (falls slower than this many cm per second) has landed, even if it stayed higher than before. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float LandStopSpeed = 5.f;

	/** A foot never counts as landed before it has come down this far from its highest point. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", Units = "Centimeters"))
	float MinDrop = 1.5f;

	/** No steps below this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float MinSpeed = 40.f;

	/** Two steps of the same foot are never closer together than this. By stride length: two steps of one character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", Units = "Seconds"))
	float MinTimeBetweenSteps = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection")
	bool bSilentWhileRolling = true;

	/** A body counts as on screen if it was drawn this recently. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", Units = "Seconds"))
	float OnScreenMemory = 0.2f;

	/** Characters farther from the listener than this make no step sounds at all. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Step Detection", meta = (ClampMin = "0", Units = "Centimeters"))
	float MaxDistance = 4000.f;
};
