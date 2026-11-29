// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CoralisShooter.generated.h"

class AController;

UINTERFACE(meta = (CannotImplementInterfaceInBlueprint))
class WAVESHOOTERPROTO_API UCoralisShooter : public UInterface
{
	GENERATED_BODY()
};

/** For a weapon carried by something that is not a character, such as a turret: where it aims from and who it works for. */
class WAVESHOOTERPROTO_API ICoralisShooter
{
	GENERATED_BODY()

public:
	/** Where the next shot is aimed from, and which way. Spread is added by the weapon. */
	virtual void GetShooterView(FVector& OutOrigin, FRotator& OutRotation) const = 0;

	/** Where the shot leaves the weapon. */
	virtual FVector GetShooterMuzzle() const = 0;

	/** Server: who gets the blame and the credit for its hits. May be null. */
	virtual AController* GetShooterController() const = 0;
};
