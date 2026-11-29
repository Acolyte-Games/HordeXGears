// Copyright Acolyte Games. All Rights Reserved.

#include "Building/CoralisBuildArea.h"

#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"

ACoralisBuildArea::ACoralisBuildArea()
{
	PrimaryActorTick.bCanEverTick = false;

	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	SetRootComponent(Area);
	Area->SetBoxExtent(FVector(1000.f, 1000.f, 300.f));
	Area->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Area->SetCanEverAffectNavigation(false);
	Area->SetHiddenInGame(true);
	Area->ShapeColor = FColor(60, 200, 255);
	Area->SetLineThickness(6.f);

	Outline = CreateDefaultSubobject<UBoxComponent>(TEXT("Outline"));
	Outline->SetupAttachment(Area);
	Outline->SetBoxExtent(FVector::ZeroVector);
	Outline->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Outline->SetCanEverAffectNavigation(false);
	Outline->SetHiddenInGame(true);
	Outline->ShapeColor = FColor(60, 200, 255);
	Outline->SetLineThickness(6.f);
}

bool ACoralisBuildArea::ContainsPoint(const FVector& Point) const
{
	// Unscaled, so scaling the actor in the level works like resizing the box.
	const FVector Local = Area->GetComponentTransform().InverseTransformPosition(Point);
	const FVector Extent = Area->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

void ACoralisBuildArea::SetOutlineVisible(bool bVisible, ECollisionChannel GroundChannel)
{
	if (bVisible)
	{
		FitOutline(GroundChannel);
	}
	Outline->SetHiddenInGame(!bVisible);
}

void ACoralisBuildArea::FitOutline(ECollisionChannel GroundChannel)
{
	const FTransform Transform = Area->GetComponentTransform();
	const FVector Extent = Area->GetUnscaledBoxExtent();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(CoralisBuildAreaOutline), false, this);

	// With no ground under it, the band stays on the box's lower face.
	double Ground = TNumericLimits<double>::Max();
	for (const FVector2D& Corner : {FVector2D(0.0, 0.0), FVector2D(1.0, 1.0), FVector2D(1.0, -1.0), FVector2D(-1.0, 1.0), FVector2D(-1.0, -1.0)})
	{
		const FVector Top = Transform.TransformPosition(FVector(Corner.X * Extent.X, Corner.Y * Extent.Y, Extent.Z));
		const FVector Bottom = Transform.TransformPosition(FVector(Corner.X * Extent.X, Corner.Y * Extent.Y, -Extent.Z));
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Top, Bottom, GroundChannel, Params))
		{
			Ground = FMath::Min(Ground, Transform.InverseTransformPosition(Hit.ImpactPoint).Z);
		}
	}
	if (Ground == TNumericLimits<double>::Max())
	{
		Ground = -Extent.Z;
	}

	const double HalfHeight = 0.5 * OutlineHeight / FMath::Max(FMath::Abs(Transform.GetScale3D().Z), UE_KINDA_SMALL_NUMBER);
	Outline->SetBoxExtent(FVector(Extent.X, Extent.Y, HalfHeight), false);
	Outline->SetRelativeLocation(FVector(0.0, 0.0, Ground + HalfHeight));
}
