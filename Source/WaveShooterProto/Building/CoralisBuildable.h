// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoralisBuildable.generated.h"

class APlayerState;
class UBoxComponent;
class UCoralisBuildableData;
class UCoralisHealthComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Something a player has built: cover, a decoy, or (see ACoralisTurret) a turret. Everything about it comes from its
 * data asset. The origin is on the ground under its middle and X is the way it faces, so anything that works with a
 * piece (such as taking cover behind it) can use GetPieceSize and the actor transform.
 * The same class, made a ghost, is the preview shown while placing.
 */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisBuildable : public AActor
{
	GENERATED_BODY()

public:
	ACoralisBuildable();

	/** Set between deferred spawning and finishing it. */
	void InitPiece(UCoralisBuildableData* InData, APlayerState* InBuilder);

	/** Set between deferred spawning and finishing it: a local preview that nothing can touch. */
	void InitGhost(UCoralisBuildableData* InData);

	void SetGhostMaterial(UMaterialInterface* Material);

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	UCoralisBuildableData* GetData() const { return Data; }

	/** The player who built it. May be null once they leave. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	APlayerState* GetBuilder() const { return Builder; }

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	UCoralisHealthComponent* GetHealthComponent() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	bool IsGhost() const { return bGhost; }

	/** Standing in the world and not yet destroyed. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	bool IsAlive() const;

	/** X depth, Y width, Z height. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	FVector GetPieceSize() const;

	/** The middle of the piece: what gets aimed at. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	FVector GetAimLocation() const;

	/** Where it is looked at to decide whether it can be seen. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	FVector GetViewLocation() const;

	/** Whether this shooter's shots hurt it. */
	bool CanBeDamagedBy(const AActor* Shooter) const;

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	/** Builds the collision and the looks from the data. Runs once, on every machine. */
	virtual void ApplyData();

	/** What a mesh with this mount hangs from. */
	virtual USceneComponent* GetMountComponent(uint8 Mount) const;

	UFUNCTION()
	virtual void HandleDepleted(AController* Killer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Building")
	TObjectPtr<USceneComponent> Base;

	/** Takes the hits, blocks the way and cuts the paths. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Building")
	TObjectPtr<UBoxComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Building")
	TObjectPtr<UCoralisHealthComponent> Health;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Data)
	TObjectPtr<UCoralisBuildableData> Data;

	UPROPERTY(Replicated)
	TObjectPtr<APlayerState> Builder;

	/** Shown, stretched to size, by a piece without parts. */
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Meshes;

	UFUNCTION()
	void OnRep_Data();

	bool bGhost = false;
	bool bDataApplied = false;
};
