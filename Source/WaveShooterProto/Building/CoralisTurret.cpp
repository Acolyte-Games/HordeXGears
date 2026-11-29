// Copyright Acolyte Games. All Rights Reserved.

#include "Building/CoralisTurret.h"

#include "AI/CoralisEnemyCharacter.h"
#include "Audio/CoralisWeaponAudioComponent.h"
#include "Building/CoralisBuildableData.h"
#include "Combat/CoralisHeatModel.h"
#include "Combat/CoralisWeaponComponent.h"
#include "Combat/CoralisWeaponSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

ACoralisTurret::ACoralisTurret()
{
	PrimaryActorTick.bCanEverTick = true;

	YawPivot = CreateDefaultSubobject<USceneComponent>(TEXT("YawPivot"));
	YawPivot->SetupAttachment(Base);
	PitchPivot = CreateDefaultSubobject<USceneComponent>(TEXT("PitchPivot"));
	PitchPivot->SetupAttachment(YawPivot);
	MuzzlePoint = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzlePoint"));
	MuzzlePoint->SetupAttachment(PitchPivot);

	Weapon = CreateDefaultSubobject<UCoralisWeaponComponent>(TEXT("Weapon"));
	WeaponAudio = CreateDefaultSubobject<UCoralisWeaponAudioComponent>(TEXT("WeaponAudio"));
}

void ACoralisTurret::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACoralisTurret, ServerAim);
}

const UCoralisTurretData* ACoralisTurret::GetTurretData() const
{
	return Cast<UCoralisTurretData>(GetData());
}

void ACoralisTurret::ApplyData()
{
	if (const UCoralisTurretData* T = GetTurretData())
	{
		YawPivot->SetRelativeLocation(T->YawPivot);
		PitchPivot->SetRelativeLocation(T->PitchPivot);
		MuzzlePoint->SetRelativeLocation(T->Muzzle);
		Weapon->Settings = IsGhost() ? nullptr : T->Weapon;
	}
	Super::ApplyData();
}

USceneComponent* ACoralisTurret::GetMountComponent(uint8 Mount) const
{
	switch (static_cast<ECoralisPartMount>(Mount))
	{
	case ECoralisPartMount::Yaw:
		return YawPivot;
	case ECoralisPartMount::Pitch:
		return PitchPivot;
	default:
		return Base;
	}
}

void ACoralisTurret::BeginPlay()
{
	Super::BeginPlay();
	if (IsGhost())
	{
		SetActorTickEnabled(false);
		Weapon->SetComponentTickEnabled(false);
		WeaponAudio->SetComponentTickEnabled(false);
	}
	ShownAim = ServerAim;
}

AActor* ACoralisTurret::GetTurretTarget() const
{
	return Target.Get();
}

FRotator ACoralisTurret::GetBarrelRotation() const
{
	return PitchPivot->GetComponentRotation();
}

FVector ACoralisTurret::GetAimPointOn(const AActor& Enemy) const
{
	const UCoralisTurretData* T = GetTurretData();
	return Enemy.GetActorLocation() + FVector(0.f, 0.f, T ? T->AimHeightOffset : 0.f);
}

void ACoralisTurret::GetShooterView(FVector& OutOrigin, FRotator& OutRotation) const
{
	OutOrigin = GetShooterMuzzle();
	// The shot goes at the target itself; the barrel is within the fire tolerance of it.
	const ACoralisEnemyCharacter* Enemy = Target.Get();
	OutRotation = Enemy ? (GetAimPointOn(*Enemy) - OutOrigin).Rotation() : GetBarrelRotation();
}

FVector ACoralisTurret::GetShooterMuzzle() const
{
	return MuzzlePoint->GetComponentLocation();
}

AController* ACoralisTurret::GetShooterController() const
{
	const APlayerState* Player = GetBuilder();
	return Player ? Player->GetPlayerController() : nullptr;
}

bool ACoralisTurret::CanSee(const ACoralisEnemyCharacter& Enemy, const UCoralisTurretData& T) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CoralisTurretSight), false, this);
	Params.AddIgnoredActor(&Enemy);
	FHitResult Hit;
	// From the tilt axis, which doesn't move as the barrel swings.
	return !GetWorld()->LineTraceSingleByChannel(Hit, PitchPivot->GetComponentLocation(), GetAimPointOn(Enemy), T.SightChannel, Params);
}

void ACoralisTurret::UpdateTarget(const UCoralisTurretData& T)
{
	const FVector From = PitchPivot->GetComponentLocation();
	ACoralisEnemyCharacter* Current = Target.Get();
	float CurrentDistance = TNumericLimits<float>::Max();
	ACoralisEnemyCharacter* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (TActorIterator<ACoralisEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsDead())
		{
			continue;
		}
		const float Distance = FVector::Dist(From, It->GetActorLocation());
		if (Distance > T.Range || (Distance >= BestDistance && *It != Current))
		{
			continue;
		}
		// Out of reach of the tilt: too far above or below.
		const float Pitch = (GetAimPointOn(**It) - From).Rotation().Pitch;
		if (Pitch < T.MinPitch || Pitch > T.MaxPitch || !CanSee(**It, T))
		{
			continue;
		}
		if (*It == Current)
		{
			CurrentDistance = Distance;
		}
		if (Distance < BestDistance)
		{
			Best = *It;
			BestDistance = Distance;
		}
	}
	const bool bKeep = CurrentDistance < TNumericLimits<float>::Max() && BestDistance > CurrentDistance - T.SwitchDistanceAdvantage;
	if (!bKeep && Best != Current)
	{
		Target = Best;
		TargetSinceTime = GetWorld()->GetTimeSeconds();
	}
	else if (!Best)
	{
		Target = nullptr;
	}
}

void ACoralisTurret::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UCoralisTurretData* T = GetTurretData();
	if (!T || IsGhost())
	{
		return;
	}
	if (!HasAuthority())
	{
		ShownAim = FMath::RInterpConstantTo(ShownAim, ServerAim, DeltaSeconds, T->TurnRate * 1.5f);
		ApplyAim();
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Target.IsValid() && Target->IsDead())
	{
		Target = nullptr;
		NextRetargetTime = Now;
	}
	if (Now >= NextRetargetTime)
	{
		NextRetargetTime = Now + T->RetargetInterval;
		UpdateTarget(*T);
	}

	bool bOnTarget = false;
	if (const ACoralisEnemyCharacter* Enemy = Target.Get())
	{
		const FRotator Wanted = (GetAimPointOn(*Enemy) - PitchPivot->GetComponentLocation()).Rotation();
		FRotator Local = (Wanted - GetActorRotation()).GetNormalized();
		Local.Pitch = FMath::Clamp(Local.Pitch, T->MinPitch, T->MaxPitch);
		Local.Roll = 0.f;
		ServerAim = FMath::RInterpConstantTo(ServerAim, Local, DeltaSeconds, T->TurnRate);
		const FVector Barrel = (ServerAim + FRotator(0.f, GetActorRotation().Yaw, 0.f)).Vector();
		bOnTarget = FVector::DotProduct(Barrel, Wanted.Vector()) >= FMath::Cos(FMath::DegreesToRadians(T->FireAngleTolerance));
	}
	ShownAim = ServerAim;
	ApplyAim();

	if (!Weapon->Settings)
	{
		return;
	}
	const bool bReady = Weapon->GetHeatPhase() == ECoralisHeatPhase::Ready;
	const bool bMayShoot = bOnTarget && bReady && Now - TargetSinceTime >= T->ReactionTime;
	if (bReady && Weapon->GetHeatFraction() >= T->VentAtHeat)
	{
		Weapon->StopFire();
		Weapon->Vent();
	}
	else if (bMayShoot && !Weapon->IsTriggerHeld())
	{
		Weapon->StartFire();
	}
	else if (!bMayShoot && Weapon->IsTriggerHeld())
	{
		Weapon->StopFire();
	}
}

void ACoralisTurret::ApplyAim()
{
	YawPivot->SetRelativeRotation(FRotator(0.f, ShownAim.Yaw, 0.f));
	PitchPivot->SetRelativeRotation(FRotator(ShownAim.Pitch, 0.f, 0.f));
}
