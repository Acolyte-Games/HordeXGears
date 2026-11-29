// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Building/CoralisBuildManager.h"
#include "Components/ActorComponent.h"
#include "CoralisBuildComponent.generated.h"

class ACoralisBuildable;
class UMaterialInstanceDynamic;

/**
 * A player's build mode: pick a piece, aim where it goes, turn it, put it down. The preview exists only for the player
 * building; the server checks every request again. What can be built comes from the level's build manager.
 */
UCLASS(ClassGroup = (Coralis), meta = (BlueprintSpawnableComponent))
class WAVESHOOTERPROTO_API UCoralisBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoralisBuildComponent();

	/** How long the answer to the last placement stays worth showing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coralis|Building", meta = (ClampMin = "0", Units = "Seconds"))
	float ResultShowTime = 2.f;

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	bool IsBuilding() const { return bBuilding; }

	/** Local player only. Does nothing in a level without a build manager, or while dead. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void SetBuilding(bool bNewBuilding);

	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void ToggleBuilding() { SetBuilding(!bBuilding); }

	/** Picks a piece by its place in the build menu. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void SelectPiece(int32 Index);

	/** Picks the next (+1) or previous (-1) piece. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void CyclePiece(int32 Direction);

	/** Turns the piece by that many rotation steps. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void RotatePiece(int32 Steps);

	/** Asks the server to build the previewed piece. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void TryPlace();

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	/** What the preview shows right now. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	ECoralisPlaceResult GetPreviewResult() const { return PreviewResult; }

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	FVector GetPreviewLocation() const { return PreviewLocation; }

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	float GetPreviewYaw() const { return PreviewYaw; }

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	ACoralisBuildable* GetPreviewPiece() const { return Ghost; }

	/** The server's answer to the last request. False when there is no recent one. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	bool GetRecentResult(ECoralisPlaceResult& OutResult) const;

	/** Asks the server for a piece at an exact place, bypassing the preview. The server checks it like any other. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Building")
	void RequestPlace(int32 Index, FVector Location, float Yaw);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerPlace(int32 Index, FVector_NetQuantize10 Location, float Yaw);

	UFUNCTION(Client, Reliable)
	void ClientPlaceResult(ECoralisPlaceResult Result);

	void UpdatePreview();
	void RemovePreview();
	void SetAreasVisible(bool bVisible) const;
	/** Where the player is pointing, as a spot near the ground within reach. */
	FVector FindAimedSpot(const FVector& PieceSize, float MaxDistance, float& OutViewYaw) const;

	UPROPERTY(Transient)
	TObjectPtr<ACoralisBuildable> Ghost;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;

	TWeakObjectPtr<ACoralisBuildManager> Manager;

	bool bBuilding = false;
	int32 SelectedIndex = 0;
	/** Which piece the preview shows. */
	int32 GhostIndex = INDEX_NONE;
	/** Turn of the piece from straight ahead of the camera. */
	float YawOffset = 0.f;
	ECoralisPlaceResult PreviewResult = ECoralisPlaceResult::NotAvailable;
	FVector PreviewLocation = FVector::ZeroVector;
	float PreviewYaw = 0.f;

	ECoralisPlaceResult LastResult = ECoralisPlaceResult::Valid;
	double LastResultTime = -1.0;
	/** Server: when this player last built. */
	double LastPlaceTime = -1.0;
};
