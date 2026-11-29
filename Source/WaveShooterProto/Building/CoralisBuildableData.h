// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoralisBuildableData.generated.h"

class ACoralisBuildable;
class UMaterialInterface;
class UStaticMesh;

/** How enemies treat a placed piece. */
UENUM(BlueprintType)
enum class ECoralisEnemyInterest : uint8
{
	/** Never picked as a target. It can still be hit. */
	Ignored,
	/** Competes with the players: the nearest wins. */
	Target,
	/** Draws fire: taken instead of anything else unless a player is closer to the enemy than it is. */
	Decoy
};

UENUM(BlueprintType)
enum class ECoralisHealthBarMode : uint8
{
	Never,
	OnceDamaged,
	Always
};

/** Which moving part of a piece a mesh rides on. Only turrets move. */
UENUM(BlueprintType)
enum class ECoralisPartMount : uint8
{
	Base,
	/** Turns left and right. */
	Yaw,
	/** Turns left and right, and tilts up and down. */
	Pitch
};

USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisBuildablePart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	ECoralisPartMount Mount = ECoralisPartMount::Base;

	/** Relative to what it is mounted on. The base is the ground under the middle of the piece, X forward. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part")
	FTransform Transform;
};

/** One kind of thing a player can build. */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisBuildableData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FText DisplayName;

	/** What gets spawned. Unset = a plain piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	TSubclassOf<ACoralisBuildable> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 Cost = 50;

	/** Most of these that may stand at once. 0 = no limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (ClampMin = "0"))
	int32 MaxCount = 0;

	/** The limit counts each player's own pieces. Off = one limit for the whole squad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	bool bMaxCountPerPlayer = false;

	/** Footprint and height: X is depth (the way it faces), Y width, Z height. Used for hits, overlap checks and paths. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (Units = "Centimeters"))
	FVector Size = FVector(100.f, 100.f, 100.f);

	/** Meshes to show. None = a box of Size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	TArray<FCoralisBuildablePart> Parts;

	/** Material of the box shown when there are no parts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	TObjectPtr<UMaterialInterface> BoxMaterial;

	/** Enemies walk round it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	bool bBlocksEnemyPaths = true;

	/** The player's camera is pushed in front of it, like a wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape")
	bool bBlocksCamera = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1"))
	float MaxHealth = 300.f;

	/** Players' shots hurt it (their own included). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	bool bDamageableByPlayers = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	bool bDamageableByEnemies = true;

	/** It goes away by itself after this long. 0 = it stays until destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "0", Units = "Seconds"))
	float Duration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar")
	ECoralisHealthBarMode HealthBar = ECoralisHealthBarMode::OnceDamaged;

	/** Height of the bar above the top of the piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Bar", meta = (Units = "Centimeters"))
	float HealthBarOffset = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies")
	ECoralisEnemyInterest EnemyInterest = ECoralisEnemyInterest::Ignored;

	/** Only enemies this close consider it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = "0", Units = "Centimeters",
		EditCondition = "EnemyInterest != ECoralisEnemyInterest::Ignored"))
	float EnemyInterestRange = 4000.f;

	/** Target: added to its distance when enemies compare targets. Positive makes players come first, negative the piece. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (Units = "Centimeters",
		EditCondition = "EnemyInterest == ECoralisEnemyInterest::Target"))
	float EnemyDistanceOffset = 0.f;

	/** Decoy: how much closer the other side must get before an enemy changes its mind, so it doesn't flicker. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = "0", Units = "Centimeters",
		EditCondition = "EnemyInterest == ECoralisEnemyInterest::Decoy"))
	float DecoySwitchMargin = 50.f;

	/** How high up enemies look to see it, as a share of its height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemies", meta = (ClampMin = "0", ClampMax = "1"))
	float ViewHeightShare = 0.85f;
};

/** A piece that picks enemies and shoots them. */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisTurretData : public UCoralisBuildableData
{
	GENERATED_BODY()

public:
	/** The gun: damage, fire rate, heat and sounds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret")
	TObjectPtr<class UCoralisWeaponSettings> Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0", Units = "Centimeters"))
	float Range = 2500.f;

	/** Left and right, and up and down, in degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "1"))
	float TurnRate = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "-89", ClampMax = "0"))
	float MinPitch = -25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0", ClampMax = "89"))
	float MaxPitch = 40.f;

	/** Fires only while it points this close to the target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0.1", Units = "Degrees"))
	float FireAngleTolerance = 4.f;

	/** Aims this high above the target's middle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (Units = "Centimeters"))
	float AimHeightOffset = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0.02", Units = "Seconds"))
	float RetargetInterval = 0.2f;

	/** It leaves its target only for one this much closer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0", Units = "Centimeters"))
	float SwitchDistanceAdvantage = 300.f;

	/** Time between picking up a target and the first shot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0", Units = "Seconds"))
	float ReactionTime = 0.4f;

	/** What blocks its sight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim")
	TEnumAsByte<ECollisionChannel> SightChannel = ECC_Visibility;

	/** Vents the gun once it is this hot, so it doesn't jam. Above 1 = never vents. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Aim", meta = (ClampMin = "0"))
	float VentAtHeat = 0.85f;

	/** Where the turning part sits, from the ground under the middle of the turret. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Shape")
	FVector YawPivot = FVector(0.f, 0.f, 90.f);

	/** The tilt axis, from the turning pivot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Shape")
	FVector PitchPivot = FVector(0.f, 0.f, 20.f);

	/** Where shots leave, from the tilt axis, X along the barrel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Turret|Shape")
	FVector Muzzle = FVector(70.f, 0.f, 0.f);
};
