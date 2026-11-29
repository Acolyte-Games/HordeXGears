// Copyright Acolyte Games. All Rights Reserved.

#include "Building/CoralisBuildManager.h"

#include "AI/CoralisEnemyCharacter.h"
#include "Building/CoralisBuildArea.h"
#include "Building/CoralisBuildSettings.h"
#include "Building/CoralisBuildable.h"
#include "Building/CoralisBuildableData.h"
#include "Building/CoralisEconomySettings.h"
#include "Building/CoralisTurret.h"
#include "Combat/CoralisHealthComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Waves/CoralisWaveDirector.h"

ACoralisBuildManager::ACoralisBuildManager()
{
	PrimaryActorTick.bCanEverTick = true;
	// Only for giving joining players their wallet, so it needn't run often.
	PrimaryActorTick.TickInterval = 0.25f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ACoralisBuildManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACoralisBuildManager, Wallets);
	DOREPLIFETIME(ACoralisBuildManager, SharedCredits);
}

ACoralisBuildManager* ACoralisBuildManager::Find(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	TActorIterator<ACoralisBuildManager> It(World);
	return It ? *It : nullptr;
}

const UCoralisEconomySettings& ACoralisBuildManager::GetEconomy() const
{
	return Economy ? *Economy : *GetDefault<UCoralisEconomySettings>();
}

void ACoralisBuildManager::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority())
	{
		return;
	}
	DeathHandle = ACoralisCharacterBase::OnAnyDied.AddUObject(this, &ThisClass::HandleCharacterDied);
	if (ACoralisWaveDirector* Found = GetDirector())
	{
		Found->OnWaveCleared.AddUObject(this, &ThisClass::HandleWaveCleared);
		Found->OnRunStarted.AddUObject(this, &ThisClass::HandleRunStarted);
	}
	ResetCredits();
}

void ACoralisBuildManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ACoralisCharacterBase::OnAnyDied.Remove(DeathHandle);
	Super::EndPlay(EndPlayReason);
}

void ACoralisBuildManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!HasAuthority() || !GameState)
	{
		return;
	}
	Wallets.RemoveAll([](const FCoralisWallet& Wallet) { return !IsValid(Wallet.Player); });
	for (APlayerState* Player : GameState->PlayerArray)
	{
		OpenWallet(Player);
	}
}

ACoralisWaveDirector* ACoralisBuildManager::GetDirector() const
{
	if (!Director.IsValid())
	{
		TActorIterator<ACoralisWaveDirector> It(GetWorld());
		Director = It ? *It : nullptr;
	}
	return Director.Get();
}

const FCoralisWallet* ACoralisBuildManager::FindWallet(const APlayerState* Player) const
{
	return Wallets.FindByPredicate([Player](const FCoralisWallet& Wallet) { return Wallet.Player == Player; });
}

FCoralisWallet* ACoralisBuildManager::OpenWallet(APlayerState* Player)
{
	if (!HasAuthority() || !IsValid(Player) || Player->IsOnlyASpectator())
	{
		return nullptr;
	}
	if (FCoralisWallet* Wallet = Wallets.FindByPredicate([Player](const FCoralisWallet& W) { return W.Player == Player; }))
	{
		return Wallet;
	}
	FCoralisWallet& Wallet = Wallets.AddDefaulted_GetRef();
	Wallet.Player = Player;
	Wallet.Credits = GetEconomy().StartingCredits;
	return &Wallet;
}

void ACoralisBuildManager::ResetCredits()
{
	SharedCredits = GetEconomy().StartingCredits;
	for (FCoralisWallet& Wallet : Wallets)
	{
		Wallet.Credits = GetEconomy().StartingCredits;
	}
}

int32 ACoralisBuildManager::GetCredits(const APlayerState* Player) const
{
	if (GetEconomy().bSharedCredits)
	{
		return SharedCredits;
	}
	const FCoralisWallet* Wallet = FindWallet(Player);
	return Wallet ? Wallet->Credits : 0;
}

void ACoralisBuildManager::AddCredits(APlayerState* Player, int32 Amount)
{
	if (!HasAuthority())
	{
		return;
	}
	if (GetEconomy().bSharedCredits)
	{
		SharedCredits = FMath::Max(0, SharedCredits + Amount);
	}
	else if (FCoralisWallet* Wallet = OpenWallet(Player))
	{
		Wallet->Credits = FMath::Max(0, Wallet->Credits + Amount);
	}
}

void ACoralisBuildManager::HandleCharacterDied(ACoralisCharacterBase* Character, AController* Killer)
{
	// Only enemies pay, and only in this world: the delegate hears every one.
	const ACoralisEnemyCharacter* Enemy = Cast<ACoralisEnemyCharacter>(Character);
	if (!Enemy || Enemy->GetWorld() != GetWorld() || !Enemy->GetHealthComponent())
	{
		return;
	}
	const UCoralisHealthComponent* Health = Enemy->GetHealthComponent();
	const UCoralisEconomySettings& E = GetEconomy();

	int32 Base = E.KillReward;
	for (const FCoralisKillReward& Entry : E.KillRewardsByEnemy)
	{
		if (Entry.EnemyClass && Enemy->IsA(Entry.EnemyClass))
		{
			Base = Entry.Credits;
			break;
		}
	}

	const ACoralisTurret* Turret = Cast<ACoralisTurret>(Health->GetLastCauser());
	APlayerState* Earner = nullptr;
	float Multiplier = 1.f;
	if (Turret)
	{
		Earner = Turret->GetBuilder();
		Multiplier = E.TurretKillMultiplier;
	}
	else if (const APlayerController* PC = Cast<APlayerController>(Killer))
	{
		Earner = PC->PlayerState;
	}
	else
	{
		return;
	}
	const bool bHeadshot = Health->GetLastDamage().Zone == ECoralisHitZone::Head;
	if (bHeadshot && (!Turret || E.bTurretHeadshotsPayExtra))
	{
		Multiplier *= E.HeadshotMultiplier;
	}
	const int32 Reward = FMath::RoundToInt(Base * Multiplier);
	if (Reward <= 0 || (!Earner && !E.bSharedCredits))
	{
		return;
	}
	AddCredits(Earner, Reward);
	UE_LOG(LogTemp, Log, TEXT("Credits: %s gets %d for %s (%s%s)"), *GetNameSafe(Earner), Reward, *Enemy->GetName(),
		Turret ? TEXT("turret kill") : TEXT("kill"), bHeadshot ? TEXT(", headshot") : TEXT(""));
}

void ACoralisBuildManager::HandleWaveCleared(int32 Wave)
{
	const UCoralisEconomySettings& E = GetEconomy();
	const int32 Reward = E.WaveReward + E.WaveRewardIncrease * FMath::Max(0, Wave - 1);
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (Reward <= 0 || !GameState)
	{
		return;
	}
	if (E.bSharedCredits)
	{
		AddCredits(nullptr, Reward);
	}
	else
	{
		for (APlayerState* Player : GameState->PlayerArray)
		{
			AddCredits(Player, Reward);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("Credits: wave %d cleared, %d %s"), Wave, Reward, E.bSharedCredits ? TEXT("to the pot") : TEXT("to each player"));
}

void ACoralisBuildManager::HandleRunStarted()
{
	RemoveAllPieces();
	ResetCredits();
}

void ACoralisBuildManager::RemoveAllPieces()
{
	if (!HasAuthority())
	{
		return;
	}
	for (TActorIterator<ACoralisBuildable> It(GetWorld()); It; ++It)
	{
		if (!It->IsGhost())
		{
			It->Destroy();
		}
	}
}

int32 ACoralisBuildManager::CountPieces(const UCoralisBuildableData* Piece, const APlayerState* Player) const
{
	int32 Count = 0;
	for (TActorIterator<ACoralisBuildable> It(GetWorld()); It; ++It)
	{
		if (It->IsAlive() && It->GetData() == Piece && (!Piece->bMaxCountPerPlayer || It->GetBuilder() == Player))
		{
			++Count;
		}
	}
	return Count;
}

bool ACoralisBuildManager::IsBuildPhase() const
{
	if (!BuildSettings || !BuildSettings->bOnlyBetweenWaves)
	{
		return true;
	}
	const ACoralisWaveDirector* Found = GetDirector();
	if (!Found)
	{
		return true;
	}
	const ECoralisWavePhase Phase = Found->GetWaveState().Phase;
	return Phase != ECoralisWavePhase::Fighting && Phase != ECoralisWavePhase::Restarting;
}

bool ACoralisBuildManager::TraceGround(const FVector& Location, FHitResult& OutHit) const
{
	const FVector Reach(0.f, 0.f, BuildSettings->GroundSearchHeight);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CoralisBuildGround), false);
	return GetWorld()->LineTraceSingleByChannel(OutHit, Location + Reach, Location - Reach, BuildSettings->GroundChannel, Params);
}

ECoralisPlaceResult ACoralisBuildManager::CheckSpot(const UCoralisBuildableData& Piece, const APawn& Builder,
	const FVector& Location, float Yaw, float ExtraDistance, FVector& OutLocation) const
{
	const UCoralisBuildSettings& S = *BuildSettings;
	OutLocation = Location;

	FHitResult Ground;
	if (!TraceGround(Location, Ground))
	{
		return ECoralisPlaceResult::NoSurface;
	}
	// Starting inside something: a wall or a piece taller than the search.
	if (Ground.bStartPenetrating)
	{
		return ECoralisPlaceResult::Blocked;
	}
	OutLocation = FVector(Location.X, Location.Y, Ground.ImpactPoint.Z);

	if (FVector::Dist2D(Builder.GetActorLocation(), OutLocation) > S.MaxPlaceDistance + ExtraDistance)
	{
		return ECoralisPlaceResult::TooFar;
	}

	const FVector Size = Piece.Size.ComponentMax(FVector(1.f));
	const FQuat Rotation = FRotator(0.f, Yaw, 0.f).Quaternion();
	const FVector Corners[] = {
		FVector(Size.X, Size.Y, 0.f) * 0.5f, FVector(Size.X, -Size.Y, 0.f) * 0.5f,
		FVector(-Size.X, Size.Y, 0.f) * 0.5f, FVector(-Size.X, -Size.Y, 0.f) * 0.5f };

	if (S.bOnlyInBuildAreas)
	{
		bool bInside = false;
		for (TActorIterator<ACoralisBuildArea> It(GetWorld()); It && !bInside; ++It)
		{
			bInside = It->ContainsPoint(OutLocation);
			for (const FVector& Corner : Corners)
			{
				bInside = bInside && It->ContainsPoint(OutLocation + Rotation.RotateVector(Corner));
			}
		}
		if (!bInside)
		{
			return ECoralisPlaceResult::OutsideArea;
		}
	}

	if (Ground.GetActor() && (Ground.GetActor()->IsA<ACoralisBuildable>() || Ground.GetActor()->IsA<APawn>()))
	{
		return ECoralisPlaceResult::Blocked;
	}
	const UPrimitiveComponent* Surface = Ground.GetComponent();
	const float MinNormalZ = FMath::Cos(FMath::DegreesToRadians(S.MaxGroundSlope));
	if (Ground.ImpactNormal.Z < MinNormalZ || (Surface && Surface->IsSimulatingPhysics())
		|| (Ground.GetActor() && Ground.GetActor()->ActorHasTag(S.NoBuildTag)))
	{
		return ECoralisPlaceResult::BadSurface;
	}
	for (const FVector& Corner : Corners)
	{
		FHitResult CornerGround;
		if (!TraceGround(OutLocation + Rotation.RotateVector(Corner), CornerGround)
			|| FMath::Abs(CornerGround.ImpactPoint.Z - OutLocation.Z) > S.MaxGroundStep)
		{
			return ECoralisPlaceResult::BadSurface;
		}
	}

	// The piece's space, lifted off the floor so that the floor itself doesn't count.
	const float Lift = FMath::Min(S.OverlapGroundClearance, Size.Z - 1.f);
	const FVector HalfExtent(Size.X * 0.5f, Size.Y * 0.5f, (Size.Z - Lift) * 0.5f);
	const FVector Center = OutLocation + FVector(0.f, 0.f, Lift + HalfExtent.Z);
	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectTypes.AddObjectTypesToQuery(ECC_Pawn);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, Rotation, ObjectTypes, FCollisionShape::MakeBox(HalfExtent),
		FCollisionQueryParams(SCENE_QUERY_STAT(CoralisBuildOverlap), false));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		// Only what would stop a body counts, so trigger volumes don't.
		const UPrimitiveComponent* Other = Overlap.GetComponent();
		if (Other && Other->IsQueryCollisionEnabled() && Other->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
		{
			return ECoralisPlaceResult::Blocked;
		}
	}
	return ECoralisPlaceResult::Valid;
}

ECoralisPlaceResult ACoralisBuildManager::CheckPlacement(const UCoralisBuildableData* Piece, const APawn* Builder, FVector Location,
	float Yaw, float ExtraDistance, FVector& OutLocation) const
{
	OutLocation = Location;
	const APlayerState* Player = Builder ? Builder->GetPlayerState() : nullptr;
	if (!BuildSettings || !Piece || !Player || !BuildSettings->Pieces.Contains(Piece)
		|| Location.ContainsNaN() || !FMath::IsFinite(Yaw))
	{
		return ECoralisPlaceResult::NotAvailable;
	}
	// The spot first, so that the preview sits on the ground whatever else is wrong.
	const ECoralisPlaceResult Spot = CheckSpot(*Piece, *Builder, Location, Yaw, ExtraDistance, OutLocation);
	if (!IsBuildPhase())
	{
		return ECoralisPlaceResult::WrongPhase;
	}
	if (Piece->MaxCount > 0 && CountPieces(Piece, Player) >= Piece->MaxCount)
	{
		return ECoralisPlaceResult::CapReached;
	}
	if (GetCredits(Player) < Piece->Cost)
	{
		return ECoralisPlaceResult::NotEnoughCredits;
	}
	return Spot;
}

ECoralisPlaceResult ACoralisBuildManager::PlacePiece(UCoralisBuildableData* Piece, APawn* Builder, FVector Location, float Yaw,
	float ExtraDistance)
{
	if (!HasAuthority())
	{
		return ECoralisPlaceResult::NotAvailable;
	}
	FVector Grounded;
	const ECoralisPlaceResult Result = CheckPlacement(Piece, Builder, Location, Yaw, ExtraDistance, Grounded);
	if (Result != ECoralisPlaceResult::Valid)
	{
		return Result;
	}
	APlayerState* Player = Builder->GetPlayerState();
	UClass* Class = Piece->ActorClass ? Piece->ActorClass.Get() : ACoralisBuildable::StaticClass();
	const FTransform Transform(FRotator(0.f, Yaw, 0.f), Grounded);
	ACoralisBuildable* Built = GetWorld()->SpawnActorDeferred<ACoralisBuildable>(Class, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Built)
	{
		return ECoralisPlaceResult::NotAvailable;
	}
	Built->InitPiece(Piece, Player);
	Built->FinishSpawning(Transform);
	AddCredits(Player, -Piece->Cost);
	UE_LOG(LogTemp, Log, TEXT("Credits: %s builds %s for %d"), *GetNameSafe(Player), *Piece->GetName(), Piece->Cost);
	return ECoralisPlaceResult::Valid;
}
