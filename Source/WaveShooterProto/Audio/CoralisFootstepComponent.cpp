// Copyright Acolyte Games. All Rights Reserved.

#include "Audio/CoralisFootstepComponent.h"

#include "AI/CoralisEnemyCharacter.h"
#include "Characters/CoralisCharacterBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Movement/CoralisMovementComponent.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoralisFootsteps, Log, All);

namespace
{
	TAutoConsoleVariable<bool> CVarShowFootstepDebug(
		TEXT("Coralis.Footsteps.ShowDebug"), false,
		TEXT("Logs every footstep this machine plays."));
}

UCoralisFootstepComponent::UCoralisFootstepComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After the animation has posed the feet for this frame.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UCoralisFootstepComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
		return;
	}
	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	if (Character && Character->GetMesh())
	{
		AddTickPrerequisiteComponent(Character->GetMesh());
	}
}

void UCoralisFootstepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr;
	if (!Settings || !Mesh || !Capsule)
	{
		return;
	}

	const float Speed = Character->GetVelocity().Size2D();
	if (!CanStep(*Character, Speed))
	{
		// Whatever the feet do now (rolling, falling, dying) must not turn into a step afterwards.
		Feet.Reset();
		StrideCovered = 0.f;
		return;
	}

	const ECoralisFootstepGait Gait = GetGait(*Character, Speed);
	const FVector Floor = Character->GetActorLocation() - FVector(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight());
	const bool bFollowFeet = Settings->Method == ECoralisFootstepMethod::FeetThenStride
		&& Mesh->WasRecentlyRendered(Settings->OnScreenMemory);

	if (bFollowFeet)
	{
		Feet.SetNum(Settings->FootBones.Num());
		// Ready to take over half a step from now if the body leaves the screen.
		StrideCovered = Settings->GetGait(Gait).StrideLength * 0.5f;
		for (int32 Index = 0; Index < Settings->FootBones.Num(); ++Index)
		{
			const FName Bone = Settings->FootBones[Index];
			if (Mesh->GetBoneIndex(Bone) == INDEX_NONE)
			{
				continue;
			}
			// Height in the animated pose, so it does not depend on where the body stands.
			const FVector Location = Mesh->GetSocketLocation(Bone);
			const float Height = Mesh->GetComponentTransform().InverseTransformPosition(Location).Z;
			if (FollowFoot(Feet[Index], Height, DeltaTime))
			{
				PlayStep(*Character, Gait, Location, Bone);
			}
		}
	}
	else
	{
		Feet.Reset();
		StrideCovered += Speed * DeltaTime;
		const float Stride = Settings->GetGait(Gait).StrideLength;
		if (StrideCovered >= Stride)
		{
			StrideCovered = FMath::Fmod(StrideCovered, Stride);
			const double Now = GetWorld()->GetTimeSeconds();
			if (Now - LastStrideStepTime >= Settings->MinTimeBetweenSteps)
			{
				LastStrideStepTime = Now;
				PlayStep(*Character, Gait, Floor, TEXT("stride"));
			}
		}
	}
}

bool UCoralisFootstepComponent::FollowFoot(FFoot& Foot, float Height, float DeltaTime) const
{
	// Each foot is measured against itself: how high it lifts differs between animations and between the two feet.
	if (!Foot.bTracked || DeltaTime <= 0.f)
	{
		Foot.bTracked = true;
		Foot.bLifted = false;
		Foot.Low = Foot.LastHeight = Height;
		return false;
	}
	const float FallSpeed = (Foot.LastHeight - Height) / DeltaTime;
	Foot.LastHeight = Height;

	if (!Foot.bLifted)
	{
		Foot.Low = FMath::Min(Foot.Low, Height);
		if (Height - Foot.Low >= Settings->SwingRise)
		{
			Foot.bLifted = true;
			Foot.Peak = Height;
		}
		return false;
	}

	Foot.Peak = FMath::Max(Foot.Peak, Height);
	const bool bDownFarEnough = Height <= FMath::Lerp(Foot.Low, Foot.Peak, Settings->LandFraction);
	if (Foot.Peak - Height < Settings->MinDrop || (!bDownFarEnough && FallSpeed > Settings->LandStopSpeed))
	{
		return false;
	}
	Foot.bLifted = false;
	Foot.Low = Height;

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - Foot.LastStepTime < Settings->MinTimeBetweenSteps)
	{
		return false;
	}
	Foot.LastStepTime = Now;
	return true;
}

bool UCoralisFootstepComponent::CanStep(const ACoralisCharacterBase& Character, float Speed) const
{
	const UCoralisMovementComponent* Move = Character.GetCoralisMovement();
	if (Character.IsDead() || !Move || !Move->IsMovingOnGround() || Speed < Settings->MinSpeed)
	{
		return false;
	}
	// Other players' bodies are not simulated here; their state is what the server sends.
	const bool bRolling = Character.GetLocalRole() == ROLE_SimulatedProxy
		? Character.GetReplicatedMoveState().bDodging : Move->IsDodging();
	return !(Settings->bSilentWhileRolling && bRolling);
}

ECoralisFootstepGait UCoralisFootstepComponent::GetGait(const ACoralisCharacterBase& Character, float Speed) const
{
	if (Character.bIsCrouched)
	{
		return ECoralisFootstepGait::Crouch;
	}
	const UCoralisMovementComponent* Move = Character.GetCoralisMovement();
	const bool bSprinting = Character.GetLocalRole() == ROLE_SimulatedProxy
		? Character.GetReplicatedMoveState().bSprinting : (Move && Move->IsSprinting());
	if (bSprinting)
	{
		return ECoralisFootstepGait::Sprint;
	}
	return Speed < Settings->RunSpeed ? ECoralisFootstepGait::Walk : ECoralisFootstepGait::Run;
}

bool UCoralisFootstepComponent::IsInEarshot(const FVector& Location) const
{
	if (Settings->MaxDistance <= 0.f)
	{
		return true;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		if (Controller && Controller->IsLocalController())
		{
			FVector Ear, Front, Right;
			Controller->GetAudioListenerPosition(Ear, Front, Right);
			if (FVector::DistSquared(Ear, Location) <= FMath::Square(Settings->MaxDistance))
			{
				return true;
			}
		}
	}
	return false;
}

void UCoralisFootstepComponent::PlayStep(const ACoralisCharacterBase& Character, ECoralisFootstepGait Gait, const FVector& Location, FName Source)
{
	const bool bEnemy = Character.IsA<ACoralisEnemyCharacter>();
	const bool bOwn = !bEnemy && Character.IsLocallyControlled();
	const FCoralisWeaponSoundListener& Listener = bEnemy ? Settings->Enemies : (bOwn ? Settings->OwnSteps : Settings->OtherPlayers);
	const FCoralisFootstepGaitSound& Step = Settings->GetGait(Gait);
	if (!Listener.bEnabled || !Step.bEnabled || !IsInEarshot(Location))
	{
		return;
	}

	const TArray<FCoralisFootstepSound>& List = Step.StepSounds.Num() > 0 ? Step.StepSounds : Settings->StepSounds;
	TArray<int32, TInlineAllocator<16>> Choices;
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		if (List[Index].Sound)
		{
			Choices.Add(Index);
		}
	}
	if (Choices.Num() > 1)
	{
		Choices.Remove(LastVariation);
	}
	if (Choices.Num() == 0)
	{
		return;
	}
	LastVariation = Choices[FMath::RandRange(0, Choices.Num() - 1)];
	USoundBase* Sound = List[LastVariation].Sound;
	// A start at or past the end would leave the step silent.
	const float StartFrom = List[LastVariation].StartFrom < Sound->GetDuration() ? List[LastVariation].StartFrom : 0.f;

	const float Volume = FMath::FRandRange(Step.Volume.Min, Step.Volume.Max) * Listener.VolumeScale;
	const float Pitch = FMath::FRandRange(Step.Pitch.Min, Step.Pitch.Max) * Listener.PitchScale;
	if (Listener.bPlay2D)
	{
		UGameplayStatics::PlaySound2D(this, Sound, Volume, Pitch, StartFrom, Listener.Concurrency, GetOwner(), false);
	}
	else
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, FRotator::ZeroRotator, Volume, Pitch, StartFrom,
			Listener.Attenuation, Listener.Concurrency, GetOwner());
	}

	if (CVarShowFootstepDebug.GetValueOnGameThread())
	{
		const TCHAR* Machine = GetNetMode() == NM_Client ? TEXT("client") : (GetNetMode() == NM_Standalone ? TEXT("solo") : TEXT("host"));
		UE_LOG(LogCoralisFootsteps, Log, TEXT("[%s] %s (%s) step %s by %s: %s volume %.2f pitch %.2f from %.3f"), Machine,
			*Character.GetName(), bOwn ? TEXT("own") : (bEnemy ? TEXT("enemy") : TEXT("other player")),
			*StaticEnum<ECoralisFootstepGait>()->GetNameStringByValue(static_cast<int64>(Gait)), *Source.ToString(), *Sound->GetName(), Volume, Pitch, StartFrom);
	}
}
