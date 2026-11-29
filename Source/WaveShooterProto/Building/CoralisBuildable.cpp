// Copyright Acolyte Games. All Rights Reserved.

#include "Building/CoralisBuildable.h"

#include "Building/CoralisBuildableData.h"
#include "Combat/CoralisHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "NavAreas/NavArea_Null.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** The engine's cube is this long on each side. */
	constexpr float CubeMeshSize = 100.f;
}

ACoralisBuildable::ACoralisBuildable()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	// There are only a few, and their bars and cover matter from anywhere on the map.
	bAlwaysRelevant = true;

	// A hard reference, so the cube is packaged with the game.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);

	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetupAttachment(Base);
	Body->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Body->CanCharacterStepUpOn = ECB_No;
	// A modifier on the navigation mesh, so it can be cut at run time without rebuilding the geometry.
	Body->bDynamicObstacle = true;
	Body->SetAreaClassOverride(UNavArea_Null::StaticClass());

	Health = CreateDefaultSubobject<UCoralisHealthComponent>(TEXT("Health"));
	Health->bTraceAgainstMeshBodies = false;
}

void ACoralisBuildable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACoralisBuildable, Data);
	DOREPLIFETIME(ACoralisBuildable, Builder);
}

void ACoralisBuildable::InitPiece(UCoralisBuildableData* InData, APlayerState* InBuilder)
{
	Data = InData;
	Builder = InBuilder;
	ApplyData();
}

void ACoralisBuildable::InitGhost(UCoralisBuildableData* InData)
{
	bGhost = true;
	SetReplicates(false);
	Data = InData;
	ApplyData();
}

void ACoralisBuildable::ApplyData()
{
	if (bDataApplied || !Data)
	{
		return;
	}
	bDataApplied = true;

	const FVector Size = Data->Size.ComponentMax(FVector(1.f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, Size.Z * 0.5f));
	if (bGhost || !Data->bBlocksEnemyPaths)
	{
		Body->SetCanEverAffectNavigation(false);
	}
	if (bGhost)
	{
		SetActorEnableCollision(false);
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Health->SetComponentTickEnabled(false);
	}
	else
	{
		Body->SetCollisionResponseToChannel(ECC_Camera, Data->bBlocksCamera ? ECR_Block : ECR_Ignore);
	}
	Body->SetBoxExtent(Size * 0.5f);
	Health->MaxHealth = Data->MaxHealth;

	auto AddMesh = [this](UStaticMesh* Mesh, USceneComponent* Parent, const FTransform& Transform)
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetupAttachment(Parent);
		Component->SetRelativeTransform(Transform);
		Component->RegisterComponent();
		Meshes.Add(Component);
		return Component;
	};

	for (const FCoralisBuildablePart& Part : Data->Parts)
	{
		if (Part.Mesh)
		{
			AddMesh(Part.Mesh, GetMountComponent(static_cast<uint8>(Part.Mount)), Part.Transform);
		}
	}
	if (Meshes.IsEmpty())
	{
		const FTransform BoxTransform(FQuat::Identity, FVector(0.f, 0.f, Size.Z * 0.5f), Size / CubeMeshSize);
		UStaticMeshComponent* Box = AddMesh(CubeMesh, Base, BoxTransform);
		if (Data->BoxMaterial)
		{
			Box->SetMaterial(0, Data->BoxMaterial);
		}
	}
}

USceneComponent* ACoralisBuildable::GetMountComponent(uint8 Mount) const
{
	return Base;
}

void ACoralisBuildable::SetGhostMaterial(UMaterialInterface* Material)
{
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			Mesh->SetMaterial(Slot, Material);
		}
		// Nanite meshes can't be drawn see-through.
		Mesh->SetForceDisableNanite(true);
		Mesh->SetCastShadow(false);
	}
}

void ACoralisBuildable::OnRep_Data()
{
	ApplyData();
}

void ACoralisBuildable::BeginPlay()
{
	ApplyData();
	Super::BeginPlay();
	if (HasAuthority() && !bGhost)
	{
		Health->OnDepleted.AddUniqueDynamic(this, &ThisClass::HandleDepleted);
		if (Data && Data->Duration > 0.f)
		{
			SetLifeSpan(Data->Duration);
		}
	}
}

void ACoralisBuildable::HandleDepleted(AController* Killer)
{
	UE_LOG(LogTemp, Log, TEXT("%s destroyed by %s"), *GetNameSafe(this), *GetNameSafe(Health->GetLastCauser()));
	Destroy();
}

bool ACoralisBuildable::IsAlive() const
{
	// On a client health reads zero until it has arrived, so only the server's zero means destroyed.
	return !bGhost && Data && !IsActorBeingDestroyed() && (!HasAuthority() || !Health->HasBegunPlay() || !Health->IsDepleted());
}

FVector ACoralisBuildable::GetPieceSize() const
{
	return Data ? Data->Size : FVector::ZeroVector;
}

FVector ACoralisBuildable::GetAimLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, GetPieceSize().Z * 0.5f);
}

FVector ACoralisBuildable::GetViewLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, GetPieceSize().Z * (Data ? Data->ViewHeightShare : 0.5f));
}

bool ACoralisBuildable::CanBeDamagedBy(const AActor* Shooter) const
{
	// A piece's own gun never hurts pieces.
	if (!Data || !Shooter || Shooter->IsA<ACoralisBuildable>())
	{
		return false;
	}
	const APawn* Pawn = Cast<APawn>(Shooter);
	return Pawn && Pawn->IsPlayerControlled() ? Data->bDamageableByPlayers : Data->bDamageableByEnemies;
}
