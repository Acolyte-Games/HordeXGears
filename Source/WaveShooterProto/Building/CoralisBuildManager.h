// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoralisBuildManager.generated.h"

class ACoralisBuildable;
class ACoralisCharacterBase;
class ACoralisWaveDirector;
class APlayerState;
class UCoralisBuildSettings;
class UCoralisBuildableData;
class UCoralisEconomySettings;

/** Whether a piece can go somewhere, and if not, the first reason why. */
UENUM(BlueprintType)
enum class ECoralisPlaceResult : uint8
{
	Valid,
	/** Building is only possible between waves. */
	WrongPhase,
	NotEnoughCredits,
	/** The type's limit is reached. */
	CapReached,
	/** No ground under the spot. */
	NoSurface,
	TooFar,
	OutsideArea,
	/** Too steep, uneven, or a surface that doesn't allow building. */
	BadSurface,
	/** A player, an enemy, a piece or part of the level is in the way. */
	Blocked,
	/** Nothing to build, no one to build it, or asked again too soon. */
	NotAvailable
};

/** One player's credits. */
USTRUCT()
struct FCoralisWallet
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Player;

	UPROPERTY()
	int32 Credits = 0;
};

/**
 * Building rules and credits for a level. Place one and give it the build and economy settings.
 * The server pays kills and cleared waves, checks every placement and spawns the pieces; it clears pieces and credits
 * when the wave director starts a new run. Credits replicate to everyone.
 * Without a wave director, building is always open and there are no wave rewards.
 */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisBuildManager : public AActor
{
	GENERATED_BODY()

public:
	ACoralisBuildManager();

	/** The level's manager, if it has one. */
	static ACoralisBuildManager* Find(const UWorld* World);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|Building")
	TObjectPtr<UCoralisBuildSettings> BuildSettings;

	/** Unset = the class defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|Building")
	TObjectPtr<UCoralisEconomySettings> Economy;

	const UCoralisEconomySettings& GetEconomy() const;

	/** What this player can spend: their own credits, or the squad's pot. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Economy")
	int32 GetCredits(const APlayerState* Player) const;

	/** Server only. Adds (or with a negative amount, takes) credits; never below zero. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Economy")
	void AddCredits(APlayerState* Player, int32 Amount);

	/** Standing pieces of this type: this player's own if the type counts per player, else everyone's. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	int32 CountPieces(const UCoralisBuildableData* Piece, const APlayerState* Player) const;

	/** Whether the wave flow allows building right now. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	bool IsBuildPhase() const;

	/**
	 * Whether Builder may put Piece at Location (a point near the ground under the middle of the piece) turned to Yaw.
	 * OutLocation is Location dropped onto the ground. Works on every machine; the server's answer is the one that counts.
	 * ExtraDistance is added to the farthest allowed distance.
	 */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	ECoralisPlaceResult CheckPlacement(const UCoralisBuildableData* Piece, const APawn* Builder, FVector Location, float Yaw,
		float ExtraDistance, FVector& OutLocation) const;

	/** Server only. Checks, builds and charges. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	ECoralisPlaceResult PlacePiece(UCoralisBuildableData* Piece, APawn* Builder, FVector Location, float Yaw, float ExtraDistance);

	/** Server only. Removes every piece. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void RemoveAllPieces();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	ECoralisPlaceResult CheckSpot(const UCoralisBuildableData& Piece, const APawn& Builder, const FVector& Location, float Yaw,
		float ExtraDistance, FVector& OutLocation) const;
	bool TraceGround(const FVector& Location, FHitResult& OutHit) const;

	const FCoralisWallet* FindWallet(const APlayerState* Player) const;
	/** Server: the player's wallet, opened with the starting credits if they have none yet. */
	FCoralisWallet* OpenWallet(APlayerState* Player);
	void ResetCredits();

	void HandleCharacterDied(ACoralisCharacterBase* Character, AController* Killer);
	void HandleWaveCleared(int32 Wave);
	void HandleRunStarted();

	UPROPERTY(Replicated)
	TArray<FCoralisWallet> Wallets;

	UPROPERTY(Replicated)
	int32 SharedCredits = 0;

	UPROPERTY(Transient)
	mutable TWeakObjectPtr<ACoralisWaveDirector> Director;

	ACoralisWaveDirector* GetDirector() const;

	FDelegateHandle DeathHandle;
};
