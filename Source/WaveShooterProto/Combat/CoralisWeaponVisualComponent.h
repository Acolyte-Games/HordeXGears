// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoralisWeaponVisualComponent.generated.h"

class ACoralisCharacterBase;
class UCoralisWeaponComponent;
class UCoralisWeaponVisualSettings;
class UPointLightComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/**
 * Shows the carried weapon's model in the character's hands, on every machine, from the weapon settings' visual asset.
 * It follows the stance side: the left hand gets a mirror image of the right hand grip, to match the mirrored pose.
 */
UCLASS(ClassGroup = (Coralis), meta = (BlueprintSpawnableComponent))
class WAVESHOOTERPROTO_API UCoralisWeaponVisualComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoralisWeaponVisualComponent();

	/** The muzzle of the model as it is held now. False = there is no model or it has no muzzle socket. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Weapon")
	bool GetMuzzleTransform(FTransform& OutTransform) const;

	/** The component showing the model, for attaching effects to. Null until there is one. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Weapon")
	UStaticMeshComponent* GetWeaponMesh() const { return GunMesh; }

	UFUNCTION(BlueprintPure, Category = "Coralis|Weapon")
	bool IsHeldInLeftHand() const { return bInLeftHand; }

	const UCoralisWeaponVisualSettings* GetVisualSettings() const;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleShotFired(FVector Start, FVector End);

	bool WantsLeftHand(const UCoralisWeaponVisualSettings& Visual) const;
	/** Where the model sits relative to the socket of the given hand. False = the mesh lacks a needed bone. */
	bool GetHandTransform(const UCoralisWeaponVisualSettings& Visual, const USkeletalMeshComponent& Body, bool bLeft, FTransform& Out) const;
	void UpdateFlash(const UCoralisWeaponVisualSettings* Visual, float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GunMesh;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> FlashLight;

	FName AttachedSocket;
	bool bInLeftHand = false;

	/** Hand change in progress: where the weapon was, relative to the socket it left. */
	FName BlendFromSocket;
	FTransform BlendFromRelative;
	float BlendAlpha = 1.f;

	float FlashTimeLeft = 0.f;
};
