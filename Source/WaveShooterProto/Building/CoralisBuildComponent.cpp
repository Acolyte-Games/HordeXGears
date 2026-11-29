// Copyright Acolyte Games. All Rights Reserved.

#include "Building/CoralisBuildComponent.h"

#include "Building/CoralisBuildArea.h"
#include "Building/CoralisBuildSettings.h"
#include "Building/CoralisBuildable.h"
#include "Building/CoralisBuildableData.h"
#include "Characters/CoralisCharacterBase.h"
#include "Combat/CoralisWeaponComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

UCoralisBuildComponent::UCoralisBuildComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After the camera has moved, so the preview doesn't trail the aim.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetIsReplicatedByDefault(true);
}

void UCoralisBuildComponent::SetBuilding(bool bNewBuilding)
{
	ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	if (bNewBuilding)
	{
		if (!Character || !Character->IsLocallyControlled() || !Character->IsPlayerControlled() || Character->IsDead())
		{
			return;
		}
		Manager = ACoralisBuildManager::Find(GetWorld());
		if (!Manager.IsValid() || !Manager->BuildSettings || Manager->BuildSettings->Pieces.IsEmpty())
		{
			return;
		}
		SelectedIndex = FMath::Clamp(SelectedIndex, 0, Manager->BuildSettings->Pieces.Num() - 1);
		// Hands on the build tool: no shooting or aiming until done.
		Character->GetWeapon()->StopFire();
		Character->SetAiming(false);
	}
	if (bBuilding == bNewBuilding)
	{
		return;
	}
	bBuilding = bNewBuilding;
	LastResultTime = -1.0;
	SetAreasVisible(bBuilding);
	if (!bBuilding)
	{
		RemovePreview();
	}
}

void UCoralisBuildComponent::SelectPiece(int32 Index)
{
	if (bBuilding && Manager.IsValid() && Manager->BuildSettings && Manager->BuildSettings->Pieces.IsValidIndex(Index))
	{
		SelectedIndex = Index;
		LastResultTime = -1.0;
	}
}

void UCoralisBuildComponent::CyclePiece(int32 Direction)
{
	if (bBuilding && Manager.IsValid() && Manager->BuildSettings && !Manager->BuildSettings->Pieces.IsEmpty())
	{
		const int32 Num = Manager->BuildSettings->Pieces.Num();
		SelectPiece(((SelectedIndex + Direction) % Num + Num) % Num);
	}
}

void UCoralisBuildComponent::RotatePiece(int32 Steps)
{
	if (bBuilding && Manager.IsValid() && Manager->BuildSettings)
	{
		YawOffset = FRotator::NormalizeAxis(YawOffset + Steps * Manager->BuildSettings->RotationStep);
	}
}

void UCoralisBuildComponent::TryPlace()
{
	if (!bBuilding)
	{
		return;
	}
	// A red preview says why; there is nothing to ask the server.
	if (PreviewResult != ECoralisPlaceResult::Valid)
	{
		LastResult = PreviewResult;
		LastResultTime = GetWorld()->GetTimeSeconds();
		return;
	}
	RequestPlace(SelectedIndex, PreviewLocation, PreviewYaw);
}

void UCoralisBuildComponent::RequestPlace(int32 Index, FVector Location, float Yaw)
{
	ServerPlace(Index, Location, Yaw);
}

void UCoralisBuildComponent::ServerPlace_Implementation(int32 Index, FVector_NetQuantize10 Location, float Yaw)
{
	ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	// Editor scripts run RPCs on the calling machine, so check the authority.
	if (!Character || !Character->HasAuthority())
	{
		return;
	}
	ACoralisBuildManager* Found = ACoralisBuildManager::Find(GetWorld());
	ECoralisPlaceResult Result = ECoralisPlaceResult::NotAvailable;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Found && Found->BuildSettings && Found->BuildSettings->Pieces.IsValidIndex(Index) && !Character->IsDead()
		&& (LastPlaceTime < 0.0 || Now - LastPlaceTime >= Found->BuildSettings->PlaceCooldown))
	{
		Result = Found->PlacePiece(Found->BuildSettings->Pieces[Index], Character, Location, Yaw,
			Found->BuildSettings->ServerDistanceTolerance);
		if (Result == ECoralisPlaceResult::Valid)
		{
			LastPlaceTime = Now;
		}
	}
	ClientPlaceResult(Result);
}

void UCoralisBuildComponent::ClientPlaceResult_Implementation(ECoralisPlaceResult Result)
{
	LastResult = Result;
	LastResultTime = GetWorld()->GetTimeSeconds();
}

bool UCoralisBuildComponent::GetRecentResult(ECoralisPlaceResult& OutResult) const
{
	OutResult = LastResult;
	return LastResultTime >= 0.0 && GetWorld() && GetWorld()->GetTimeSeconds() - LastResultTime <= ResultShowTime;
}

void UCoralisBuildComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bBuilding)
	{
		return;
	}
	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	if (!Character || Character->IsDead() || !Character->IsLocallyControlled() || !Manager.IsValid() || !Manager->BuildSettings)
	{
		SetBuilding(false);
		return;
	}
	UpdatePreview();
}

FVector UCoralisBuildComponent::FindAimedSpot(const FVector& PieceSize, float MaxDistance, float& OutViewYaw) const
{
	const APawn* Pawn = CastChecked<APawn>(GetOwner());
	const APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	FVector ViewLocation = Pawn->GetPawnViewLocation();
	FRotator ViewRotation = Pawn->GetViewRotation();
	if (PC)
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	OutViewYaw = ViewRotation.Yaw;

	const FVector Direction = ViewRotation.Vector();
	const FVector Feet = Pawn->GetActorLocation() - FVector(0.f, 0.f, Pawn->GetSimpleCollisionHalfHeight());
	const float Length = FVector::Dist(ViewLocation, Pawn->GetActorLocation()) + MaxDistance * 2.f;
	// From level with the player, so that nothing between the camera and them gets in the way.
	const float Skip = FMath::Max(0.f, FVector::DotProduct(Pawn->GetActorLocation() - ViewLocation, Direction));
	const FVector Start = ViewLocation + Direction * Skip;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CoralisBuildAim), false, Pawn);
	FHitResult Hit;
	FVector Spot = Start + Direction * Length;
	bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, Spot, Manager->BuildSettings->GroundChannel, Params);
	if (bHit)
	{
		Spot = Hit.ImpactPoint;
		// Aiming at a wall: step back from it, so the piece goes in front.
		if (FMath::Abs(Hit.ImpactNormal.Z) < 0.5f)
		{
			Spot += Hit.ImpactNormal * (FMath::Min(PieceSize.X, PieceSize.Y) * 0.5f + 1.f);
		}
	}
	const FVector Flat(Spot.X - Pawn->GetActorLocation().X, Spot.Y - Pawn->GetActorLocation().Y, 0.f);
	if (!bHit || Flat.Size() > MaxDistance)
	{
		// Out of reach: as far as allowed that way, at the height the player stands on.
		const FVector Way = Flat.IsNearlyZero() ? FRotator(0.f, ViewRotation.Yaw, 0.f).Vector() : Flat.GetSafeNormal();
		const float Reach = FMath::Min(MaxDistance - 1.f, bHit ? Flat.Size() : MaxDistance);
		Spot = FVector(Pawn->GetActorLocation().X, Pawn->GetActorLocation().Y, Feet.Z) + Way * Reach;
	}
	return Spot;
}

void UCoralisBuildComponent::UpdatePreview()
{
	const UCoralisBuildSettings& S = *Manager->BuildSettings;
	UCoralisBuildableData* Piece = S.Pieces.IsValidIndex(SelectedIndex) ? S.Pieces[SelectedIndex] : nullptr;
	if (!Piece)
	{
		RemovePreview();
		return;
	}
	float ViewYaw = 0.f;
	const FVector Spot = FindAimedSpot(Piece->Size, S.MaxPlaceDistance, ViewYaw);
	PreviewYaw = FRotator::NormalizeAxis(ViewYaw + YawOffset);
	PreviewResult = Manager->CheckPlacement(Piece, CastChecked<APawn>(GetOwner()), Spot, PreviewYaw, 0.f, PreviewLocation);

	const FTransform Transform(FRotator(0.f, PreviewYaw, 0.f), PreviewLocation);
	if (Ghost && GhostIndex != SelectedIndex)
	{
		RemovePreview();
	}
	if (!Ghost)
	{
		UClass* Class = Piece->ActorClass ? Piece->ActorClass.Get() : ACoralisBuildable::StaticClass();
		Ghost = GetWorld()->SpawnActorDeferred<ACoralisBuildable>(Class, Transform, GetOwner(), nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Ghost)
		{
			return;
		}
		Ghost->InitGhost(Piece);
		Ghost->FinishSpawning(Transform);
		GhostIndex = SelectedIndex;
		if (S.GhostMaterial)
		{
			GhostMaterial = UMaterialInstanceDynamic::Create(S.GhostMaterial, this);
			Ghost->SetGhostMaterial(GhostMaterial);
		}
	}
	Ghost->SetActorTransform(Transform);
	if (GhostMaterial)
	{
		GhostMaterial->SetVectorParameterValue(S.GhostColorParameter,
			PreviewResult == ECoralisPlaceResult::Valid ? S.ValidColor : S.InvalidColor);
	}
}

void UCoralisBuildComponent::RemovePreview()
{
	if (Ghost)
	{
		Ghost->Destroy();
		Ghost = nullptr;
	}
	GhostMaterial = nullptr;
	GhostIndex = INDEX_NONE;
	PreviewResult = ECoralisPlaceResult::NotAvailable;
}

void UCoralisBuildComponent::SetAreasVisible(bool bVisible) const
{
	const ECollisionChannel GroundChannel = Manager.IsValid() && Manager->BuildSettings
		? Manager->BuildSettings->GroundChannel.GetValue() : ECC_Visibility;
	if (const UWorld* World = GetWorld())
	{
		for (TActorIterator<ACoralisBuildArea> It(World); It; ++It)
		{
			It->SetOutlineVisible(bVisible, GroundChannel);
		}
	}
}

void UCoralisBuildComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bBuilding && EndPlayReason == EEndPlayReason::Destroyed)
	{
		bBuilding = false;
		SetAreasVisible(false);
		RemovePreview();
	}
	Super::EndPlay(EndPlayReason);
}
