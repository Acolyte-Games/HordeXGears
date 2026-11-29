// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Building/CoralisBuildManager.h"
#include "Components/ActorComponent.h"
#include "UI/CoralisBuildWidget.h"
#include "CoralisBuildHUDComponent.generated.h"

/**
 * Shows the local player their credits, the build menu while building, and the health bars over placed pieces.
 * Shows nothing in levels without a build manager.
 */
UCLASS(ClassGroup = (Coralis), meta = (BlueprintSpawnableComponent))
class WAVESHOOTERPROTO_API UCoralisBuildHUDComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoralisBuildHUDComponent();

	/** Off once a finished HUD shows credits and building itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|HUD")
	bool bShowBuildHUD = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|HUD")
	FCoralisBuildStyle Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coralis|HUD")
	int32 ZOrder = 5;

	/** The panel's text right now, credits first. Empty while nothing is shown. */
	UFUNCTION(BlueprintPure, Category = "Coralis|HUD")
	TArray<FText> GetShownLines() const;

	/** How many health bars are over pieces on screen right now. */
	UFUNCTION(BlueprintPure, Category = "Coralis|HUD")
	int32 GetShownBarCount() const { return Widget ? Widget->Bars.Num() : 0; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	const FText& GetReasonText(ECoralisPlaceResult Result) const;
	void FillBars(class APlayerController& PC);
	void FillPanel(class APlayerController& PC);
	void RemoveWidget();

	UPROPERTY(Transient)
	TObjectPtr<UCoralisBuildWidget> Widget;

	TWeakObjectPtr<ACoralisBuildManager> Manager;

	int32 LastCredits = INDEX_NONE;
	int32 RecentGain = 0;
	double GainEndTime = 0.0;
};
