// Copyright Acolyte Games. All Rights Reserved.

#include "Combat/CoralisWeaponVisualComponent.h"

#include "Characters/CoralisCharacterBase.h"
#include "Combat/CoralisWeaponComponent.h"
#include "Combat/CoralisWeaponSettings.h"
#include "Combat/CoralisWeaponVisualSettings.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Engine/StaticMesh.h"
#include "Movement/CoralisMovementComponent.h"

namespace
{
	/** A bone in the mesh's reference pose, in component space. */
	FTransform GetRefBoneTransform(const FReferenceSkeleton& Skeleton, int32 BoneIndex)
	{
		FTransform Result = FTransform::Identity;
		for (int32 Index = BoneIndex; Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
		{
			Result *= Skeleton.GetRefBonePose()[Index];
		}
		return Result;
	}

	/** A socket (or bone) in the reference pose, in component space. */
	bool GetRefSocketTransform(const USkeletalMesh& Mesh, FName Name, FTransform& Out)
	{
		FTransform Local = FTransform::Identity;
		FName BoneName = Name;
		if (const USkeletalMeshSocket* Socket = Mesh.FindSocket(Name))
		{
			Local = Socket->GetSocketLocalTransform();
			BoneName = Socket->BoneName;
		}
		const int32 BoneIndex = Mesh.GetRefSkeleton().FindBoneIndex(BoneName);
		if (BoneIndex == INDEX_NONE)
		{
			return false;
		}
		Out = Local * GetRefBoneTransform(Mesh.GetRefSkeleton(), BoneIndex);
		return true;
	}

	FVector Reflect(const FVector& Value, EAxis::Type Axis)
	{
		FVector Result = Value;
		switch (Axis)
		{
		case EAxis::Y: Result.Y = -Result.Y; break;
		case EAxis::Z: Result.Z = -Result.Z; break;
		default: Result.X = -Result.X; break;
		}
		return Result;
	}
}

UCoralisWeaponVisualComponent::UCoralisWeaponVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After animation, so a hand change blends between this frame's hand positions.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UCoralisWeaponVisualComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
		return;
	}
	if (const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner()))
	{
		if (UCoralisWeaponComponent* Weapon = Character->GetWeapon())
		{
			Weapon->OnShotFired.AddUniqueDynamic(this, &ThisClass::HandleShotFired);
		}
	}
}

void UCoralisWeaponVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (FlashLight)
	{
		FlashLight->DestroyComponent();
		FlashLight = nullptr;
	}
	if (GunMesh)
	{
		GunMesh->DestroyComponent();
		GunMesh = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

const UCoralisWeaponVisualSettings* UCoralisWeaponVisualComponent::GetVisualSettings() const
{
	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	const UCoralisWeaponComponent* Weapon = Character ? Character->GetWeapon() : nullptr;
	return Weapon && Weapon->Settings ? Weapon->Settings->Visual : nullptr;
}

bool UCoralisWeaponVisualComponent::WantsLeftHand(const UCoralisWeaponVisualSettings& Visual) const
{
	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	if (!Character || !Character->IsLeftHanded())
	{
		return false;
	}
	// A dead body keeps the weapon where it was.
	if (Character->IsDead())
	{
		return bInLeftHand;
	}
	const UCoralisMovementComponent* Move = Character->GetCoralisMovement();
	return !(Visual.bRightHandWhileRolling && Move && Move->IsDodging());
}

bool UCoralisWeaponVisualComponent::GetHandTransform(const UCoralisWeaponVisualSettings& Visual, const USkeletalMeshComponent& Body, bool bLeft, FTransform& Out) const
{
	const FVector Scale(Visual.Scale);
	FTransform Grip = Visual.GripOffset;
	Grip.SetScale3D(FVector::OneVector);
	if (!bLeft)
	{
		Out = Grip;
		Out.SetScale3D(Scale);
		return Body.DoesSocketExist(Visual.RightHandSocket);
	}

	const USkeletalMesh* Mesh = Body.GetSkeletalMeshAsset();
	FTransform Right, Left;
	if (!Mesh || !GetRefSocketTransform(*Mesh, Visual.RightHandSocket, Right) || !GetRefSocketTransform(*Mesh, Visual.LeftHandSocket, Left))
	{
		return false;
	}
	// Mirror where the right hand holds it in the reference pose. The model's own sideways axis is flipped back,
	// because a model can only be turned, not turned inside out.
	const FTransform Held = Grip * Right;
	const EAxis::Type Axis = Visual.MirrorAxis;
	const FQuat Rotation = Held.GetRotation();
	const FTransform Mirrored(
		FRotationMatrix::MakeFromXZ(Reflect(Rotation.GetAxisX(), Axis), Reflect(Rotation.GetAxisZ(), Axis)).ToQuat(),
		Reflect(Held.GetLocation(), Axis));
	FTransform Adjust = Visual.LeftHandAdjust;
	Adjust.SetScale3D(FVector::OneVector);
	Left.SetScale3D(FVector::OneVector);
	Out = (Adjust * Mirrored).GetRelativeTransform(Left);
	Out.SetScale3D(Scale);
	return true;
}

void UCoralisWeaponVisualComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	const UCoralisWeaponVisualSettings* Visual = GetVisualSettings();
	if (!Body || !Visual || !Visual->Mesh)
	{
		if (GunMesh)
		{
			GunMesh->SetVisibility(false, true);
		}
		UpdateFlash(nullptr, DeltaTime);
		return;
	}

	const bool bLeft = WantsLeftHand(*Visual);
	FTransform Target;
	if (!GetHandTransform(*Visual, *Body, bLeft, Target))
	{
		return;
	}
	const FName Socket = bLeft ? Visual->LeftHandSocket : Visual->RightHandSocket;

	if (!GunMesh)
	{
		GunMesh = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("WeaponModel"), RF_Transient);
		GunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GunMesh->SetGenerateOverlapEvents(false);
		GunMesh->SetCanEverAffectNavigation(false);
		GunMesh->SetupAttachment(Body, Socket);
		GunMesh->RegisterComponent();
		AttachedSocket = Socket;
		bInLeftHand = bLeft;
		GunMesh->SetRelativeTransform(Target);
	}
	GunMesh->SetStaticMesh(Visual->Mesh);
	GunMesh->SetCastShadow(Visual->bCastShadow);
	GunMesh->SetVisibility(true, false);

	if (Socket != AttachedSocket)
	{
		BlendFromSocket = AttachedSocket;
		BlendFromRelative = GunMesh->GetRelativeTransform();
		BlendAlpha = 0.f;
		AttachedSocket = Socket;
		GunMesh->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, Socket);
	}
	bInLeftHand = bLeft;

	FTransform Relative = Target;
	if (BlendAlpha < 1.f)
	{
		BlendAlpha = Visual->HandSwitchBlendTime > 0.f ? FMath::Min(1.f, BlendAlpha + DeltaTime / Visual->HandSwitchBlendTime) : 1.f;
		const FTransform ToSocket = Body->GetSocketTransform(Socket);
		const FTransform From = BlendFromRelative * Body->GetSocketTransform(BlendFromSocket);
		const FTransform To = Target * ToSocket;
		const float Smooth = FMath::SmoothStep(0.f, 1.f, BlendAlpha);
		FTransform Blended;
		Blended.Blend(From, To, Smooth);
		Relative = Blended.GetRelativeTransform(ToSocket);
	}
	if (!Relative.Equals(GunMesh->GetRelativeTransform()))
	{
		GunMesh->SetRelativeTransform(Relative);
	}

	UpdateFlash(Visual, DeltaTime);
}

bool UCoralisWeaponVisualComponent::GetMuzzleTransform(FTransform& OutTransform) const
{
	const UCoralisWeaponVisualSettings* Visual = GetVisualSettings();
	if (!Visual || !GunMesh || !GunMesh->IsVisible() || !GunMesh->DoesSocketExist(Visual->MuzzleSocket))
	{
		return false;
	}
	OutTransform = GunMesh->GetSocketTransform(Visual->MuzzleSocket);
	return true;
}

void UCoralisWeaponVisualComponent::HandleShotFired(FVector Start, FVector End)
{
	const UCoralisWeaponVisualSettings* Visual = GetVisualSettings();
	if (!Visual || !GunMesh || Visual->FlashIntensity <= 0.f || Visual->FlashDuration <= 0.f)
	{
		return;
	}
	if (!FlashLight)
	{
		FlashLight = NewObject<UPointLightComponent>(GetOwner(), TEXT("WeaponMuzzleFlash"), RF_Transient);
		FlashLight->SetMobility(EComponentMobility::Movable);
		FlashLight->SetCastShadows(false);
		FlashLight->SetIntensityUnits(ELightUnits::Candelas);
		FlashLight->SetupAttachment(GunMesh, Visual->MuzzleSocket);
		FlashLight->RegisterComponent();
	}
	FlashLight->SetIntensity(Visual->FlashIntensity);
	FlashLight->SetLightColor(Visual->FlashColor);
	FlashLight->SetAttenuationRadius(Visual->FlashRadius);
	// The model is scaled; the offset is meant in centimetres.
	FlashLight->SetRelativeLocation(Visual->FlashOffset / FMath::Max(Visual->Scale, 0.01f));
	FlashLight->SetVisibility(true);
	FlashTimeLeft = Visual->FlashDuration;
}

void UCoralisWeaponVisualComponent::UpdateFlash(const UCoralisWeaponVisualSettings* Visual, float DeltaTime)
{
	if (!FlashLight || !FlashLight->IsVisible())
	{
		return;
	}
	FlashTimeLeft -= DeltaTime;
	if (!Visual || FlashTimeLeft <= 0.f)
	{
		FlashLight->SetVisibility(false);
	}
}
