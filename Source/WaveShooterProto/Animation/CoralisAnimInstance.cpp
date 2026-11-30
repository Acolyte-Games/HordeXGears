// Copyright Acolyte Games. All Rights Reserved.

#include "Animation/CoralisAnimInstance.h"

#include "Characters/CoralisCharacterBase.h"
#include "Combat/CoralisWeaponComponent.h"
#include "Combat/CoralisWeaponSettings.h"
#include "Combat/CoralisWeaponVisualSettings.h"
#include "KismetAnimationLibrary.h"
#include "Movement/CoralisMovementComponent.h"

void UCoralisAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(TryGetPawnOwner());
	const UCoralisMovementComponent* Move = Character ? Character->GetCoralisMovement() : nullptr;
	if (!Move)
	{
		return;
	}

	const FVector Velocity = Character->GetVelocity();
	LocoSpeed = Velocity.Size2D();
	LocoDirection = LocoSpeed > MoveSpeedThreshold ? UKismetAnimationLibrary::CalculateDirection(Velocity, Character->GetActorRotation()) : 0.f;
	bLocoFalling = Move->IsFalling();
	UpdateMirror(Character->IsLeftHanded());

	// Proxies have no acceleration; treat speed alone as intent there.
	const bool bHasAccel = Character->GetLocalRole() == ROLE_SimulatedProxy || !Move->GetCurrentAcceleration().IsNearlyZero();
	bLocoShouldMove = LocoSpeed > MoveSpeedThreshold && bHasAccel;
	UpdateCardinal(LocoSpeed > MoveSpeedThreshold);

	AimPitch = FRotator::NormalizeAxis(Character->GetBaseAimRotation().Pitch);

	bAiming = Move->IsAiming();
	UpdateBlendDirection(LocoSpeed > MoveSpeedThreshold, DeltaSeconds);
	bSprinting = Move->IsSprinting();
	bCrouching = Character->bIsCrouched;
	bDodging = Move->IsDodging();
	bRecovering = Move->IsRecovering();
	UpdateSprintLean(DeltaSeconds);
	UpdateCrouch(DeltaSeconds);
	UpdateClipWarps(LocoSpeed > MoveSpeedThreshold, DeltaSeconds);
	bLocoUseClips = LocoSpeed > MoveSpeedThreshold && !bAiming && !bSprinting && !bDodging && !bLocoFalling;

	const float TwistTarget = (bSprinting || bDodging) ? 0.f : FMath::Clamp(Character->GetAimYawOffset(), -TorsoTwistLimit, TorsoTwistLimit);
	LookTwistYaw = FMath::FInterpConstantTo(LookTwistYaw, TwistTarget, DeltaSeconds, TorsoTwistRate);
	TorsoTwistYaw = LookTwistYaw;
	UpdateAimPose(*Character, DeltaSeconds);
	LocoPlayRate = CardinalClipSpeed > 0.f ? FMath::Clamp(LocoSpeed / CardinalClipSpeed, MinLocoPlayRate, MaxLocoPlayRate) : 1.f;
	bCanUseWeapon = Move->CanUseWeapon();

	StateTags.Reset();
	Character->GetOwnedGameplayTags(StateTags);
}

void UCoralisAnimInstance::UpdateAimPose(const ACoralisCharacterBase& Character, float DeltaSeconds)
{
	const UCoralisWeaponComponent* Weapon = Character.GetWeapon();
	const UCoralisWeaponVisualSettings* Visual = Weapon && Weapon->Settings ? Weapon->Settings->Visual.Get() : nullptr;
	if (!Visual)
	{
		AdsPoseAlpha = HipPoseAlpha = 0.f;
		return;
	}

	const bool bHolding = !bSprinting && !bDodging && !Character.IsDead();
	const float AdsTarget = bHolding && bAiming ? 1.f : 0.f;
	const float HipTarget = bHolding && !bAiming ? 1.f : 0.f;
	const float BlendTime = Visual->AimPoseBlendTime;
	AdsPoseAlpha = BlendTime > 0.f ? FMath::FInterpConstantTo(AdsPoseAlpha, AdsTarget, DeltaSeconds, 1.f / BlendTime) : AdsTarget;
	HipPoseAlpha = BlendTime > 0.f ? FMath::FInterpConstantTo(HipPoseAlpha, HipTarget, DeltaSeconds, 1.f / BlendTime) : HipTarget;

	AimPitch += Visual->AdsPitchOffset * AdsPoseAlpha + Visual->HipPitchOffset * HipPoseAlpha;
	// The graph turns the torso after mirroring the pose, so the side has to be flipped here.
	const float Yaw = Visual->AdsYawOffset * AdsPoseAlpha + Visual->HipYawOffset * HipPoseAlpha;
	TorsoTwistYaw += bMirrorPose ? -Yaw : Yaw;
}

void UCoralisAnimInstance::UpdateMirror(bool bLeftHanded)
{
	// Everything that picks and turns the leg clips works on the unmirrored pose, so with the pose mirrored it has to
	// be fed the travel direction flipped left to right. The graph flips the result back.
	ClipDirection = bLeftHanded ? FRotator::NormalizeAxis(-LocoDirection) : LocoDirection;
	if (bMirrorPose == bLeftHanded)
	{
		return;
	}
	bMirrorPose = bLeftHanded;
	// Carry the held directions over to the other side at once; the graph's inertialization smooths the change.
	LocoCardinalAngle = FRotator::NormalizeAxis(-LocoCardinalAngle);
	LocoBlendDirection = FRotator::NormalizeAxis(-LocoBlendDirection);
	LastTravelDirection = FRotator::NormalizeAxis(-LastTravelDirection);
	CrouchBlendDirection = FRotator::NormalizeAxis(-CrouchBlendDirection);
	LocoWarpAngle = -LocoWarpAngle;
	LocoWarpForward = -LocoWarpForward;
	LocoWarpBack = -LocoWarpBack;
	const float OldRight = LocoWarpRight;
	LocoWarpRight = -LocoWarpLeft;
	LocoWarpLeft = -OldRight;
	if (LocoCardinalIndex == 1 || LocoCardinalIndex == 3)
	{
		LocoCardinalIndex = 4 - LocoCardinalIndex;
	}
	bHadCardinal = false;
	bHadBlendDirection = false;
}

void UCoralisAnimInstance::UpdateCardinal(bool bMoving)
{
	if (!bMoving)
	{
		// Keep the last clip while slowing to a stop; the next start picks fresh.
		bHadCardinal = false;
		return;
	}

	// Forward, right, back, left; the side ones can be switched off when a clip is unusable.
	const float Cardinals[] = { 0.f, 90.f, 180.f, -90.f };
	const bool bAllowed[] = { true, bUseRightCardinal, true, bUseLeftCardinal };
	auto Score = [this](float Cardinal, float Dir)
	{
		const bool bSide = FMath::IsNearlyEqual(FMath::Abs(Cardinal), 90.f);
		const bool bBack = FMath::IsNearlyEqual(FMath::Abs(Cardinal), 180.f);
		return FMath::Abs(FMath::FindDeltaAngleDegrees(Cardinal, Dir)) + (bSide ? SideCardinalBias : 0.f) + (bBack ? BackCardinalBias : 0.f);
	};

	float Best = LocoCardinalAngle;
	float BestScore = TNumericLimits<float>::Max();
	for (int32 i = 0; i < UE_ARRAY_COUNT(Cardinals); ++i)
	{
		const float S = bAllowed[i] ? Score(Cardinals[i], ClipDirection) : TNumericLimits<float>::Max();
		if (S < BestScore)
		{
			BestScore = S;
			Best = Cardinals[i];
		}
	}
	// Keep the current cardinal until another one is clearly better.
	if (!bHadCardinal || BestScore + CardinalHysteresis < Score(LocoCardinalAngle, ClipDirection))
	{
		LocoCardinalAngle = Best;
	}
	bHadCardinal = true;
	LocoCardinalIndex = FMath::IsNearlyZero(LocoCardinalAngle) ? 0 : (FMath::IsNearlyEqual(LocoCardinalAngle, 90.f) ? 1 : (LocoCardinalAngle > 0.f ? 2 : 3));
}

void UCoralisAnimInstance::UpdateBlendDirection(bool bMoving, float DeltaSeconds)
{
	if (!bMoving)
	{
		// Hold the last direction while slowing down so the stop doesn't jump to the forward pose.
		// Ease the legs back to straight instead of snapping when stopping.
		LocoWarpAngle = FMath::FInterpConstantTo(LocoWarpAngle, 0.f, DeltaSeconds, WarpTurnRate);
		return;
	}
	// Aiming uses the 8-way blendspace directly; otherwise the cardinal set plus leg warping.
	const float Target = bAiming ? ClipDirection : LocoCardinalAngle;
	if (!bHadBlendDirection)
	{
		LocoBlendDirection = Target;
		bHadBlendDirection = true;
	}
	else
	{
		const float Step = DirectionBlendRate * DeltaSeconds;
		float Delta = FMath::FindDeltaAngleDegrees(LocoBlendDirection, Target);
		// If the short way round would swing through the direction opposite to travel (e.g. back -> forward while
		// moving left would pass through right), go the other way so the legs never point away from where they go.
		const float ToOpposite = FMath::FindDeltaAngleDegrees(LocoBlendDirection, ClipDirection + 180.f);
		if (FMath::Sign(ToOpposite) == FMath::Sign(Delta) && FMath::Abs(ToOpposite) < FMath::Abs(Delta))
		{
			Delta -= FMath::Sign(Delta) * 360.f;
		}
		LocoBlendDirection = FRotator::NormalizeAxis(LocoBlendDirection + FMath::Clamp(Delta, -Step, Step));
	}
	// Not aiming, the legs play one discrete clip (forward / right / back / left), so turn them by what is left
	// between that clip and the travel direction. Aiming uses the 8-way blendspace (the warp is zeroed in the graph).
	const float WarpBase = bAiming ? LocoBlendDirection : LocoCardinalAngle;
	const float Warp = FMath::Clamp(FMath::FindDeltaAngleDegrees(WarpBase, ClipDirection), -MaxWarpAngle, MaxWarpAngle);
	// The legs turn in gradually and only fully once moving at pace, so starts and stops don't snap the hips.
	const float SpeedWeight = WarpFullSpeed > 0.f ? FMath::Clamp(LocoSpeed / WarpFullSpeed, 0.f, 1.f) : 1.f;
	LocoWarpAngle = FMath::FInterpConstantTo(LocoWarpAngle, Warp * SpeedWeight, DeltaSeconds, WarpTurnRate);
}

void UCoralisAnimInstance::UpdateSprintLean(float DeltaSeconds)
{
	const float BlendTime = bSprinting ? SprintLeanInTime : SprintLeanOutTime;
	const float Target = bSprinting ? 1.f : 0.f;
	SprintLeanLinear = BlendTime > 0.f ? FMath::FInterpConstantTo(SprintLeanLinear, Target, DeltaSeconds, 1.f / BlendTime) : Target;
	// Ease in and out (smoothstep) so the lean starts and settles softly.
	SprintLeanAlpha = FMath::SmoothStep(0.f, 1.f, SprintLeanLinear);
	SprintLeanBoneRoll = SprintLeanAlpha * SprintLeanDegreesPerBone;
}

void UCoralisAnimInstance::UpdateCrouch(float DeltaSeconds)
{
	bCrouchPose = bCrouching && !bLocoFalling && !bDodging;
	CrouchWalkWeight = FMath::Clamp(LocoSpeed / FMath::Max(CrouchFullWalkSpeed, 1.f), 0.f, 1.f);
	// The idle plays at its own pace; the walk keeps pace with the ground.
	const float WalkRate = FMath::Clamp(LocoSpeed / FMath::Max(CrouchClipSpeed, 1.f), MinLocoPlayRate, MaxLocoPlayRate);
	CrouchPlayRate = FMath::Lerp(1.f, WalkRate, CrouchWalkWeight);

	const float HunchTime = bCrouchPose ? CrouchBlendInTime : CrouchBlendOutTime;
	const float HunchTarget = bCrouchPose ? 1.f : 0.f;
	CrouchHunchLinear = HunchTime > 0.f ? FMath::FInterpConstantTo(CrouchHunchLinear, HunchTarget, DeltaSeconds, 1.f / HunchTime) : HunchTarget;
	const float HunchAlpha = FMath::SmoothStep(0.f, 1.f, CrouchHunchLinear);
	const float HunchPerBone = HunchAlpha * FMath::Lerp(CrouchHunchIdleDegrees, CrouchHunchWalkDegrees, CrouchWalkWeight);
	// The graph bends spine_01..spine_03 by SprintLeanBoneRoll (already set from the sprint lean this frame).
	SprintLeanBoneRoll += HunchPerBone;
	constexpr float BentSpineBones = 3.f;
	CrouchHunchArmRotator = FRotator(0.f, 0.f, -BentSpineBones * HunchPerBone * CrouchHunchArmLevel);
	CrouchHunchNeckRotator = FRotator(0.f, 0.f, -HunchAlpha * CrouchHunchNeckDegrees);

	if (LocoSpeed <= MoveSpeedThreshold)
	{
		// The last direction is held while stopping; the next start picks fresh.
		bHadCrouchDirection = false;
		return;
	}
	if (!bHadCrouchDirection)
	{
		CrouchBlendDirection = ClipDirection;
		bHadCrouchDirection = true;
		return;
	}
	const float Step = DirectionBlendRate * DeltaSeconds;
	const float Delta = FMath::FindDeltaAngleDegrees(CrouchBlendDirection, ClipDirection);
	CrouchBlendDirection = FRotator::NormalizeAxis(CrouchBlendDirection + FMath::Clamp(Delta, -Step, Step));
}

void UCoralisAnimInstance::UpdateClipWarps(bool bMoving, float DeltaSeconds)
{
	if (bMoving)
	{
		LastTravelDirection = ClipDirection;
	}
	auto Step = [this, DeltaSeconds](float& Warp, float ClipAngle, float Limit)
	{
		const float Target = FMath::Clamp(FMath::FindDeltaAngleDegrees(ClipAngle, LastTravelDirection), -Limit, Limit);
		Warp = FMath::FInterpConstantTo(Warp, Target, DeltaSeconds, WarpTurnRate);
	};
	// Clip travel directions: forward 0, right 90, back 180, left -90 (left is the mirrored right clip).
	Step(LocoWarpForward, 0.f, MaxClipWarpAngle);
	// Side clips turn their legs toward the back only a little (like the backpedal), so the hips don't swing further
	// back just before the backpedal takes over; toward the front they turn freely.
	const float SideLimit = FMath::Abs(LastTravelDirection) > 90.f ? MaxBackClipWarpAngle : MaxClipWarpAngle;
	Step(LocoWarpRight, 90.f, SideLimit);
	Step(LocoWarpBack, 180.f, MaxBackClipWarpAngle);
	Step(LocoWarpLeft, LeftClipTravelAngle, FMath::Abs(LastTravelDirection) > 90.f ? MaxBackClipWarpAngle + 90.f : MaxLeftClipWarpAngle);
}
