// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoralisWeaponVisualSettings.generated.h"

class UStaticMesh;

/**
 * What one weapon looks like and how it sits in the hands. Cosmetic only: shots still follow the weapon settings.
 * Changes show at once, also while the game runs.
 */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisWeaponVisualSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The weapon model. Its pivot goes into the trigger hand and its barrel points along +X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Model")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Model", meta = (ClampMin = "0.01"))
	float Scale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Model")
	bool bCastShadow = true;

	/** Socket or bone of the character mesh that holds the weapon in the right hand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Right Hand")
	FName RightHandSocket = TEXT("HandGrip_R");

	/** Where the model sits relative to that socket. Scale is ignored, use Scale above. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Right Hand")
	FTransform GripOffset = FTransform(FRotator(0.f, 90.f, 0.f));

	/** Socket or bone that holds the weapon while it is in the left hand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Left Hand")
	FName LeftHandSocket = TEXT("hand_l");

	/** Extra shift and turn for the left hand, along the weapon's own axes, on top of the mirrored right hand grip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Left Hand")
	FTransform LeftHandAdjust = FTransform::Identity;

	/** The axis that points from one side of the character mesh to the other. Matches the mirror data table. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Left Hand")
	TEnumAsByte<EAxis::Type> MirrorAxis = EAxis::X;

	/** Time the weapon takes to change hands. Match the mirror blend in the animation blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Left Hand", meta = (ClampMin = "0", Units = "Seconds"))
	float HandSwitchBlendTime = 0.2f;

	/** The roll animation is not mirrored, so the weapon goes to the right hand while rolling. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Left Hand")
	bool bRightHandWhileRolling = true;

	/**
	 * Raises (positive) or lowers the arms, weapon and head while aiming down sights, on top of where the camera looks.
	 * Looks only: shots still go where the crosshair points.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pose", meta = (ClampMin = "-45", ClampMax = "45", Units = "Degrees"))
	float AdsPitchOffset = 0.f;

	/** Turns the upper body while aiming down sights. Positive = to the right, mirrored with the weapon in the left hand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pose", meta = (ClampMin = "-45", ClampMax = "45", Units = "Degrees"))
	float AdsYawOffset = 0.f;

	/** The same as Ads Pitch Offset while not aiming down sights. Not used while sprinting, rolling or dead. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pose", meta = (ClampMin = "-45", ClampMax = "45", Units = "Degrees"))
	float HipPitchOffset = 0.f;

	/** The same as Ads Yaw Offset while not aiming down sights. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pose", meta = (ClampMin = "-45", ClampMax = "45", Units = "Degrees"))
	float HipYawOffset = 0.f;

	/** Time to blend an offset in or out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pose", meta = (ClampMin = "0", Units = "Seconds"))
	float AimPoseBlendTime = 0.15f;

	/** Socket on the model where tracers and muzzle effects start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle")
	FName MuzzleSocket = TEXT("Muzzle");

	/** Draw tracers from the model's muzzle. Off = from the gameplay shot origin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle")
	bool bTracersFromMuzzle = true;

	/** Brightness of the light that flashes at the muzzle on each shot, in candelas. 0 = no flash. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle Flash", meta = (ClampMin = "0"))
	float FlashIntensity = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle Flash")
	FLinearColor FlashColor = FLinearColor(0.2f, 0.7f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle Flash", meta = (ClampMin = "1", Units = "Centimeters"))
	float FlashRadius = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle Flash", meta = (ClampMin = "0", Units = "Seconds"))
	float FlashDuration = 0.05f;

	/** Where the flash sits relative to the muzzle socket. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Muzzle Flash")
	FVector FlashOffset = FVector(5.f, 0.f, 0.f);
};
