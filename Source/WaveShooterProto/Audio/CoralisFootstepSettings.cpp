// Copyright Acolyte Games. All Rights Reserved.

#include "Audio/CoralisFootstepSettings.h"

UCoralisFootstepSettings::UCoralisFootstepSettings()
{
	// Starting values only; the asset is what gets tuned.
	OwnSteps.bPlay2D = true;
	FootBones = { TEXT("foot_l"), TEXT("foot_r") };
}

const FCoralisFootstepGaitSound& UCoralisFootstepSettings::GetGait(ECoralisFootstepGait Gait) const
{
	switch (Gait)
	{
	case ECoralisFootstepGait::Walk:
		return Walk;
	case ECoralisFootstepGait::Sprint:
		return Sprint;
	case ECoralisFootstepGait::Crouch:
		return Crouch;
	default:
		return Run;
	}
}
