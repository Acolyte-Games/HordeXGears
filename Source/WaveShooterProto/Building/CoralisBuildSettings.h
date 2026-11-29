// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "CoralisBuildSettings.generated.h"

class UCoralisBuildableData;
class UMaterialInterface;
class UStaticMesh;

/** What can be built, and the rules for putting it down. */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisBuildSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** In build menu order: the first is picked with the first selection key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pieces")
	TArray<TObjectPtr<UCoralisBuildableData>> Pieces;

	/** Off = building works during waves too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bOnlyBetweenWaves = true;

	/** Off = building works anywhere, without a build area. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bOnlyInBuildAreas = true;

	/** Farthest from the player a piece can be put. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "100", Units = "Centimeters"))
	float MaxPlaceDistance = 800.f;

	/** Slack the server allows on top of that, for a player who moved while the request was on its way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "0", Units = "Centimeters"))
	float ServerDistanceTolerance = 200.f;

	/** Turn per press of a rotate key or notch of the wheel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "1", Units = "Degrees"))
	float RotationStep = 15.f;

	/** Steepest ground a piece can stand on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "0", ClampMax = "89", Units = "Degrees"))
	float MaxGroundSlope = 20.f;

	/** The ground under each corner may differ this much from the ground under the middle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "0", Units = "Centimeters"))
	float MaxGroundStep = 20.f;

	/** How far above and below the aimed point ground is looked for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "10", Units = "Centimeters"))
	float GroundSearchHeight = 200.f;

	/** Ground height ignored by the overlap check, so the floor itself doesn't count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "0", Units = "Centimeters"))
	float OverlapGroundClearance = 22.f;

	/** Surfaces on an actor with this tag can't be built on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing")
	FName NoBuildTag = TEXT("NoBuild");

	/** What the aim traces against to find where to put the piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing")
	TEnumAsByte<ECollisionChannel> GroundChannel = ECC_Visibility;

	/** Shortest time between two placements by one player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Placing", meta = (ClampMin = "0", Units = "Seconds"))
	float PlaceCooldown = 0.3f;

	/** See-through material of the preview. Its colour parameter is set to the colours below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preview")
	TObjectPtr<UMaterialInterface> GhostMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preview")
	FName GhostColorParameter = TEXT("Color");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preview")
	FLinearColor ValidColor = FLinearColor(0.05f, 1.f, 0.15f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preview")
	FLinearColor InvalidColor = FLinearColor(1.f, 0.05f, 0.02f);
};
