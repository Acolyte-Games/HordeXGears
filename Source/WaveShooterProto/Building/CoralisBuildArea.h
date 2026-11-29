// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoralisBuildArea.generated.h"

class UBoxComponent;

/**
 * Where pieces may be put. Place one or more around the base and size the box in the level: the whole footprint of a
 * piece, and the ground it stands on, have to be inside one of them. Players see the outline while building.
 */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisBuildArea : public AActor
{
	GENERATED_BODY()

public:
	ACoralisBuildArea();

	UFUNCTION(BlueprintPure, Category = "Coralis|Building")
	bool ContainsPoint(const FVector& Point) const;

	/** Shows or hides the outline on this machine. It is drawn on the ground found under the box. */
	void SetOutlineVisible(bool bVisible, ECollisionChannel GroundChannel);

protected:
	/** Size it with the box extent. It collides with nothing and only shows in the editor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Building")
	TObjectPtr<UBoxComponent> Area;

	/** What players see while building: the area's edges as a low band. Color and line thickness are set here. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Building")
	TObjectPtr<UBoxComponent> Outline;

	/** Height of the band players see. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coralis|Building", meta = (ClampMin = "0", Units = "Centimeters"))
	float OutlineHeight = 30.f;

private:
	/** Puts the band on the lowest ground under the middle and the corners of the box. */
	void FitOutline(ECollisionChannel GroundChannel);
};
