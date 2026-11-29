// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoralisEconomySettings.generated.h"

class ACoralisEnemyCharacter;

USTRUCT(BlueprintType)
struct WAVESHOOTERPROTO_API FCoralisKillReward
{
	GENERATED_BODY()

	/** This kind of enemy and its children. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward")
	TSubclassOf<ACoralisEnemyCharacter> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reward", meta = (ClampMin = "0"))
	int32 Credits = 20;
};

/** How credits are earned. What each piece costs is set on the piece. */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisEconomySettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** One pot for the whole squad. Off = each player earns and spends their own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Credits")
	bool bSharedCredits = false;

	/** What each player starts a run with; with a shared pot, what the pot starts with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Credits", meta = (ClampMin = "0"))
	int32 StartingCredits = 300;

	/** For any enemy not listed below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kills", meta = (ClampMin = "0"))
	int32 KillReward = 20;

	/** The first entry that fits the enemy wins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kills")
	TArray<FCoralisKillReward> KillRewardsByEnemy;

	/** A kill whose last hit was to the head pays this much more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kills", meta = (ClampMin = "0"))
	float HeadshotMultiplier = 1.5f;

	/** A turret's kill pays its owner this share of the kill reward. 0 = turret kills pay nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kills", meta = (ClampMin = "0"))
	float TurretKillMultiplier = 1.f;

	/** The headshot multiplier also applies when a turret's last hit was to the head. Off = only players' own aim is paid extra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kills")
	bool bTurretHeadshotsPayExtra = false;

	/** Paid when a wave is cleared: to every player, or once into the shared pot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves", meta = (ClampMin = "0"))
	int32 WaveReward = 100;

	/** Added to the wave reward for each wave after the first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waves", meta = (ClampMin = "0"))
	int32 WaveRewardIncrease = 0;
};
