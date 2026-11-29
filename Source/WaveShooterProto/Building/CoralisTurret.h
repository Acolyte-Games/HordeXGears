// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Building/CoralisBuildable.h"
#include "Combat/CoralisShooter.h"
#include "CoralisTurret.generated.h"

class ACoralisEnemyCharacter;
class UCoralisTurretData;
class UCoralisWeaponAudioComponent;
class UCoralisWeaponComponent;

/**
 * A static gun: the server picks the nearest enemy it can see, turns to it and fires. Shots go through the ordinary
 * weapon component, so they hit, heat and sound like any other weapon. Its kills count for the player who built it.
 */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisTurret : public ACoralisBuildable, public ICoralisShooter
{
	GENERATED_BODY()

public:
	ACoralisTurret();

	UFUNCTION(BlueprintPure, Category = "Coralis|Turret")
	AActor* GetTurretTarget() const;

	/** Which way the barrel points, in the world. */
	UFUNCTION(BlueprintPure, Category = "Coralis|Turret")
	FRotator GetBarrelRotation() const;

	virtual void GetShooterView(FVector& OutOrigin, FRotator& OutRotation) const override;
	virtual FVector GetShooterMuzzle() const override;
	virtual AController* GetShooterController() const override;

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void ApplyData() override;
	virtual USceneComponent* GetMountComponent(uint8 Mount) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Turret")
	TObjectPtr<USceneComponent> YawPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Turret")
	TObjectPtr<USceneComponent> PitchPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Turret")
	TObjectPtr<USceneComponent> MuzzlePoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Turret")
	TObjectPtr<UCoralisWeaponComponent> Weapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Coralis|Turret")
	TObjectPtr<UCoralisWeaponAudioComponent> WeaponAudio;

private:
	const UCoralisTurretData* GetTurretData() const;
	void UpdateTarget(const UCoralisTurretData& T);
	bool CanSee(const ACoralisEnemyCharacter& Enemy, const UCoralisTurretData& T) const;
	FVector GetAimPointOn(const AActor& Enemy) const;
	void ApplyAim();

	/** Pitch and yaw of the barrel relative to the turret. */
	UPROPERTY(Replicated)
	FRotator ServerAim = FRotator::ZeroRotator;

	/** What is shown: on clients it follows ServerAim. */
	FRotator ShownAim = FRotator::ZeroRotator;

	TWeakObjectPtr<ACoralisEnemyCharacter> Target;
	double NextRetargetTime = 0.0;
	double TargetSinceTime = 0.0;
};
