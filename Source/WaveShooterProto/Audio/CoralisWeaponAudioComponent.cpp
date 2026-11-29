// Copyright Acolyte Games. All Rights Reserved.

#include "Audio/CoralisWeaponAudioComponent.h"

#include "AI/CoralisEnemyCharacter.h"
#include "Audio/CoralisHeatScrubWave.h"
#include "Characters/CoralisCharacterBase.h"
#include "Combat/CoralisWeaponComponent.h"
#include "Combat/CoralisWeaponSettings.h"
#include "Combat/CoralisWeaponVisualComponent.h"
#include "Combat/CoralisWeaponVisualSettings.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"

namespace
{
	TAutoConsoleVariable<bool> CVarShowAudioDebug(
		TEXT("Coralis.Audio.ShowDebug"), false,
		TEXT("Logs every weapon sound that starts or is cut off."));

	DEFINE_LOG_CATEGORY_STATIC(LogCoralisAudio, Log, All);

	bool IsStateTrigger(ECoralisWeaponSoundTrigger Trigger)
	{
		return Trigger == ECoralisWeaponSoundTrigger::HeatLevel || Trigger == ECoralisWeaponSoundTrigger::PassiveCooling
			|| Trigger == ECoralisWeaponSoundTrigger::Venting || Trigger == ECoralisWeaponSoundTrigger::Jammed;
	}

	bool IsVentPhase(ECoralisHeatPhase Phase)
	{
		return Phase == ECoralisHeatPhase::Venting || Phase == ECoralisHeatPhase::SweetVenting;
	}

	const TCHAR* NetModeText(const UWorld* World)
	{
		switch (World ? World->GetNetMode() : NM_Standalone)
		{
		case NM_ListenServer: return TEXT("host");
		case NM_Client: return TEXT("client");
		default: return TEXT("standalone");
		}
	}
}

UCoralisWeaponAudioComponent::UCoralisWeaponAudioComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCoralisWeaponAudioComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
		return;
	}
	if (UCoralisWeaponComponent* Weapon = GetWeapon())
	{
		// Read the heat after the weapon has moved it on this frame.
		AddTickPrerequisiteComponent(Weapon);
		Weapon->OnShotFired.AddUniqueDynamic(this, &ThisClass::HandleShotFired);
		LastPhase = Weapon->GetHeatPhase();
	}
}

void UCoralisWeaponAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopEverything(ActiveSet.Get(), false);
	Super::EndPlay(EndPlayReason);
}

UCoralisWeaponComponent* UCoralisWeaponAudioComponent::GetWeapon() const
{
	// Looked up on whatever carries it: a character or a turret.
	return GetOwner() ? GetOwner()->FindComponentByClass<UCoralisWeaponComponent>() : nullptr;
}

const UCoralisWeaponSoundSet* UCoralisWeaponAudioComponent::GetSoundSet() const
{
	const UCoralisWeaponComponent* Weapon = GetWeapon();
	return Weapon && Weapon->Settings ? Weapon->Settings->Sounds : nullptr;
}

const FCoralisWeaponSoundListener& UCoralisWeaponAudioComponent::GetListener(const UCoralisWeaponSoundSet& Set) const
{
	if (Cast<ACoralisEnemyCharacter>(GetOwner()))
	{
		return Set.Enemies;
	}
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled() ? Set.OwnWeapon : Set.OtherPlayers;
}

bool UCoralisWeaponAudioComponent::IsRuleForListener(const FCoralisWeaponSoundRule& Rule) const
{
	if (Cast<ACoralisEnemyCharacter>(GetOwner()))
	{
		return Rule.bEnemies;
	}
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled() ? Rule.bOwnWeapon : Rule.bOtherPlayers;
}

bool UCoralisWeaponAudioComponent::SyncRules(const UCoralisWeaponSoundSet* Set)
{
	const int32 Count = Set ? Set->Rules.Num() : 0;
	if (ActiveSet.Get() != Set || RuleStates.Num() != Count)
	{
		StopEverything(ActiveSet.Get(), false);
		RuleStates.Reset();
		RuleStates.SetNum(Count);
		ActiveSet = Set;
	}
	return Set != nullptr;
}

void UCoralisWeaponAudioComponent::HandleShotFired(FVector Start, FVector End)
{
	const UCoralisWeaponComponent* Weapon = GetWeapon();
	if (Weapon && SyncRules(GetSoundSet()))
	{
		// A shot is fired by a ready weapon, even when it is the one that jams it.
		FireTrigger(ECoralisWeaponSoundTrigger::Shot, Weapon->GetHeatFraction(), ECoralisHeatPhase::Ready);
	}
}

void UCoralisWeaponAudioComponent::PlayCustomWeaponSound(FName Event)
{
	const UCoralisWeaponComponent* Weapon = GetWeapon();
	if (Weapon && GetNetMode() != NM_DedicatedServer && SyncRules(GetSoundSet()))
	{
		FireTrigger(ECoralisWeaponSoundTrigger::Custom, Weapon->GetHeatFraction(), Weapon->GetHeatPhase(), Event);
	}
}

void UCoralisWeaponAudioComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UCoralisWeaponComponent* Weapon = GetWeapon();
	const UCoralisWeaponSoundSet* Set = GetSoundSet();
	if (!Weapon || !SyncRules(Set))
	{
		return;
	}
	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	if (Character && Character->IsDead())
	{
		StopEverything(Set, true);
		return;
	}

	const FCoralisHeatState Heat = Weapon->GetHeatState();
	const float HeatFraction = Heat.Heat / FMath::Max(Weapon->Settings->MaxHeat, 1.f);
	const ECoralisHeatPhase Phase = Heat.Phase;
	if (Phase != LastPhase)
	{
		const ECoralisHeatPhase Previous = LastPhase;
		LastPhase = Phase;
		if (IsVentPhase(Previous) && !IsVentPhase(Phase))
		{
			FireTrigger(ECoralisWeaponSoundTrigger::VentEnd, HeatFraction, Phase);
		}
		if (Previous == ECoralisHeatPhase::Jammed)
		{
			FireTrigger(ECoralisWeaponSoundTrigger::JamEnd, HeatFraction, Phase);
		}
		if (Phase == ECoralisHeatPhase::Jammed)
		{
			FireTrigger(ECoralisWeaponSoundTrigger::Jam, HeatFraction, Phase);
		}
		else if (Phase == ECoralisHeatPhase::Venting)
		{
			FireTrigger(ECoralisWeaponSoundTrigger::VentStart, HeatFraction, Phase);
		}
		else if (Phase == ECoralisHeatPhase::SweetVenting)
		{
			FireTrigger(ECoralisWeaponSoundTrigger::SweetVentStart, HeatFraction, Phase);
		}
	}

	if (HeatFraction > LastHeatFraction + MinHeatRise)
	{
		LastHeatRiseTime = GetWorld()->GetTimeSeconds();
		LastHeatFraction = HeatFraction;
	}
	else
	{
		LastHeatFraction = FMath::Min(LastHeatFraction, HeatFraction);
	}

	UpdateOneShots(*Set, Phase, HeatFraction);
	UpdateStates(*Set, Heat, HeatFraction, DeltaTime);
}

void UCoralisWeaponAudioComponent::FireTrigger(ECoralisWeaponSoundTrigger Trigger, float HeatFraction, ECoralisHeatPhase Phase, FName CustomEvent)
{
	const UCoralisWeaponSoundSet* Set = ActiveSet.Get();
	const ACoralisCharacterBase* Character = Cast<ACoralisCharacterBase>(GetOwner());
	if (!Set || (Character && Character->IsDead()))
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < RuleStates.Num(); ++Index)
	{
		const FCoralisWeaponSoundRule& Rule = Set->Rules[Index];
		if (!Rule.bEnabled || Rule.Trigger != Trigger || !IsRuleForListener(Rule) || HeatFraction < Rule.MinHeat - UE_KINDA_SMALL_NUMBER
			|| (Trigger == ECoralisWeaponSoundTrigger::Custom && Rule.CustomEvent != CustomEvent)
			|| Now - RuleStates[Index].LastPlayTime < Rule.MinInterval)
		{
			continue;
		}
		RuleStates[Index].LastPlayTime = Now;

		FOneShot OneShot;
		OneShot.Rule = Index;
		OneShot.Phase = Phase;
		if (Rule.Delay > 0.f)
		{
			OneShot.bWaiting = true;
			OneShot.PlayTime = Now + Rule.Delay;
			OneShots.Add(OneShot);
			continue;
		}
		OneShot.Sound = PlayRule(*Set, Index, HeatFraction, true);
		// Only sounds that may be cut off later need to be remembered.
		if (OneShot.Sound.IsValid() && Rule.bStopWhenStateChanges)
		{
			OneShots.Add(OneShot);
		}
	}
}

void UCoralisWeaponAudioComponent::UpdateOneShots(const UCoralisWeaponSoundSet& Set, ECoralisHeatPhase Phase, float HeatFraction)
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 i = OneShots.Num() - 1; i >= 0; --i)
	{
		FOneShot& OneShot = OneShots[i];
		const FCoralisWeaponSoundRule& Rule = Set.Rules[OneShot.Rule];
		if (Rule.bStopWhenStateChanges && Phase != OneShot.Phase)
		{
			StopSound(OneShot.Sound, Rule.FadeOutTime);
			OneShots.RemoveAt(i);
			continue;
		}
		if (OneShot.bWaiting)
		{
			if (Now < OneShot.PlayTime)
			{
				continue;
			}
			OneShot.bWaiting = false;
			OneShot.Sound = PlayRule(Set, OneShot.Rule, HeatFraction, true);
		}
		if (!Rule.bStopWhenStateChanges || !OneShot.Sound.IsValid() || !OneShot.Sound->IsPlaying())
		{
			OneShots.RemoveAt(i);
		}
	}
}

bool UCoralisWeaponAudioComponent::IsStateActive(const FCoralisWeaponSoundRule& Rule, const FRuleState& State, const FCoralisHeatState& Heat, float HeatFraction) const
{
	bool bCondition = false;
	switch (Rule.Trigger)
	{
	case ECoralisWeaponSoundTrigger::HeatLevel:
		bCondition = !Rule.bSilentWhileVentingOrJammed || Heat.Phase == ECoralisHeatPhase::Ready;
		break;
	case ECoralisWeaponSoundTrigger::PassiveCooling:
		{
			const UCoralisWeaponSettings& Settings = *GetWeapon()->Settings;
			bCondition = Heat.Phase == ECoralisHeatPhase::Ready && Settings.PassiveCoolRate > 0.f
				&& Heat.Time - Heat.LastShotTime >= Settings.PassiveCoolDelay;
			break;
		}
	case ECoralisWeaponSoundTrigger::Venting:
		bCondition = IsVentPhase(Heat.Phase);
		break;
	case ECoralisWeaponSoundTrigger::Jammed:
		bCondition = Heat.Phase == ECoralisHeatPhase::Jammed;
		break;
	default:
		break;
	}
	if (!bCondition || HeatFraction <= 0.f)
	{
		return false;
	}
	if (Rule.bTiedToSweetSpot && Rule.Trigger == ECoralisWeaponSoundTrigger::HeatLevel)
	{
		float StartHeat, WindowStart, WindowEnd;
		const bool bInRange = GetSweetSpotRange(Rule, StartHeat, WindowStart, WindowEnd)
			&& HeatFraction >= StartHeat - UE_KINDA_SMALL_NUMBER
			&& (!Rule.bSilentPastSweetSpot || HeatFraction <= WindowEnd + UE_KINDA_SMALL_NUMBER);
		// A hold and fade rule stays on while it fades; being out of range only stops feeding it.
		return bInRange || (Rule.bHoldAndFade && State.bActive);
	}
	if (Rule.bHoldAndFade && Rule.Trigger == ECoralisWeaponSoundTrigger::HeatLevel)
	{
		return State.bActive || HeatFraction >= Rule.MinHeat - UE_KINDA_SMALL_NUMBER;
	}
	// Starts at Min Heat, then holds on down to Stop Heat.
	return State.bActive ? HeatFraction > FMath::Min(Rule.StopHeat, Rule.MinHeat) : HeatFraction >= Rule.MinHeat - UE_KINDA_SMALL_NUMBER;
}

float UCoralisWeaponAudioComponent::GetFiringHeatRate() const
{
	const UCoralisWeaponSettings& Settings = *GetWeapon()->Settings;
	return Settings.HeatPerShot * Settings.FireRate / FMath::Max(Settings.MaxHeat, 1.f);
}

bool UCoralisWeaponAudioComponent::GetSweetSpotRange(const FCoralisWeaponSoundRule& Rule, float& OutStartHeat, float& OutWindowStart, float& OutWindowEnd) const
{
	GetWeapon()->GetSweetSpotWindow(OutWindowStart, OutWindowEnd);
	OutStartHeat = FMath::Max(OutWindowStart - Rule.SweetSpotLeadTime * GetFiringHeatRate(), 0.f);
	return OutWindowEnd > OutWindowStart;
}

float UCoralisWeaponAudioComponent::GetScrubTargetTime(const FCoralisWeaponSoundRule& Rule, const UCoralisHeatScrubWave& Scrub, float HeatFraction) const
{
	if (Rule.bTiedToSweetSpot)
	{
		float StartHeat, WindowStart, WindowEnd;
		const float FiringRate = GetFiringHeatRate();
		if (GetSweetSpotRange(Rule, StartHeat, WindowStart, WindowEnd) && FiringRate > 0.f)
		{
			// One second of fire is one second of file.
			return Rule.SweetSpotFileTime + (HeatFraction - WindowStart) / FiringRate;
		}
	}
	const float FullTime = Rule.FullHeatTime > 0.f ? Rule.FullHeatTime : Scrub.GetEndTime();
	return FMath::Lerp(Rule.StartOffset, FullTime, HeatFraction);
}

void UCoralisWeaponAudioComponent::UpdateStates(const UCoralisWeaponSoundSet& Set, const FCoralisHeatState& Heat, float HeatFraction, float DeltaTime)
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < RuleStates.Num(); ++Index)
	{
		const FCoralisWeaponSoundRule& Rule = Set.Rules[Index];
		if (!IsStateTrigger(Rule.Trigger))
		{
			continue;
		}
		FRuleState& State = RuleStates[Index];
		const bool bActive = Rule.bEnabled && IsRuleForListener(Rule) && IsStateActive(Rule, State, Heat, HeatFraction);
		if (!bActive)
		{
			if (State.bActive)
			{
				StopSound(State.Sound, Rule.FadeOutTime);
				State.bActive = false;
				State.bFed = false;
				State.Gain = 0.f;
			}
			continue;
		}
		if (!State.bActive)
		{
			State.bActive = true;
			State.bStarted = false;
			State.bFed = false;
			State.Gain = 0.f;
			State.HeldHeat = HeatFraction;
			State.NextStartTime = FMath::Max(Now + Rule.Delay, State.LastPlayTime + Rule.MinInterval);
		}

		const bool bHoldAndFade = Rule.bHoldAndFade && Rule.Trigger == ECoralisWeaponSoundTrigger::HeatLevel;
		float SoundHeat = HeatFraction;
		bool bResumed = false;
		if (bHoldAndFade)
		{
			bool bInRange = HeatFraction >= Rule.MinHeat - UE_KINDA_SMALL_NUMBER;
			if (Rule.bTiedToSweetSpot)
			{
				float StartHeat, WindowStart, WindowEnd;
				bInRange = GetSweetSpotRange(Rule, StartHeat, WindowStart, WindowEnd) && HeatFraction >= StartHeat - UE_KINDA_SMALL_NUMBER
					&& (!Rule.bSilentPastSweetSpot || HeatFraction <= WindowEnd + UE_KINDA_SMALL_NUMBER);
			}
			const bool bFed = bInRange && Now - LastHeatRiseTime <= Rule.RiseGraceTime;
			bResumed = bFed && !State.bFed;
			State.bFed = bFed;
			if (bFed)
			{
				State.HeldHeat = HeatFraction;
			}
			SoundHeat = State.HeldHeat;
			const float FadeTime = bFed ? Rule.FadeInTime : Rule.HoldFadeTime;
			const float Step = FadeTime > 0.f ? DeltaTime / FadeTime : 1.f;
			State.Gain = FMath::Clamp(State.Gain + (bFed ? Step : -Step), 0.f, 1.f);
			if (!bFed && State.Gain <= 0.f)
			{
				// Faded away; the next rise starts it fresh.
				StopSound(State.Sound, 0.f);
				State.bStarted = false;
				continue;
			}
		}

		UAudioComponent* Playing = State.Sound.Get();
		if (Playing && Playing->IsPlaying())
		{
			if (UCoralisHeatScrubWave* Scrub = Cast<UCoralisHeatScrubWave>(Playing->Sound))
			{
				Scrub->SetTargetTime(GetScrubTargetTime(Rule, *Scrub, SoundHeat), bResumed);
				if (CVarShowAudioDebug.GetValueOnGameThread() && Now >= State.NextPositionLogTime)
				{
					State.NextPositionLogTime = Now + PositionLogInterval;
					UE_LOG(LogCoralisAudio, Log, TEXT("[%s] %s rule '%s' position %.2f s heat %.2f volume %.2f"), NetModeText(GetWorld()),
						*GetNameSafe(GetOwner()), *Rule.Name.ToString(), Scrub->GetPlayPosition(), HeatFraction, Playing->VolumeMultiplier);
				}
			}
			float Volume, Pitch;
			GetHeatScale(Rule, SoundHeat, Volume, Pitch);
			Playing->SetVolumeMultiplier(State.BaseVolume * Volume * (bHoldAndFade ? FMath::Max(State.Gain, MinStartGain) : 1.f));
			Playing->SetPitchMultiplier(State.BasePitch * Pitch);
		}
		// A sound whose position follows the heat has no end of its own, so it comes back if something cut it, like a loop.
		else if ((!State.bStarted || Rule.bLoop || Rule.bPositionFollowsHeat) && Now >= State.NextStartTime && (!bHoldAndFade || State.bFed))
		{
			// The fade in belongs to the start of the state, not to every repeat of a loop. Hold and fade rules fade by gain.
			State.Sound = PlayRule(Set, Index, SoundHeat, !State.bStarted && !bHoldAndFade, &State.BaseVolume, &State.BasePitch,
				bHoldAndFade ? FMath::Max(State.Gain, MinStartGain) : 1.f);
			State.bStarted = true;
			State.LastPlayTime = Now;
			State.NextStartTime = State.Sound.IsValid() && State.Sound->IsPlaying() ? Now : Now + Set.LoopRetryTime;
		}
	}
}

void UCoralisWeaponAudioComponent::GetHeatScale(const FCoralisWeaponSoundRule& Rule, float HeatFraction, float& OutVolume, float& OutPitch)
{
	const float Range = 1.f - Rule.MinHeat;
	const FRichCurve* Curve = Rule.VolumeOverHeat.GetRichCurveConst();
	const bool bHasCurve = Curve && Curve->GetNumKeys() > 0;
	const float Alpha = Range > UE_KINDA_SMALL_NUMBER ? FMath::Clamp((HeatFraction - Rule.MinHeat) / Range, 0.f, 1.f) : 1.f;
	OutVolume = Rule.bFollowHeat ? FMath::Lerp(Rule.VolumeAtMinHeat, Rule.VolumeAtMaxHeat, Alpha) : 1.f;
	OutPitch = Rule.bFollowHeat ? FMath::Lerp(Rule.PitchAtMinHeat, Rule.PitchAtMaxHeat, Alpha) : 1.f;
	if (bHasCurve && IsStateTrigger(Rule.Trigger))
	{
		OutVolume = FMath::Max(Curve->Eval(HeatFraction), 0.f);
	}
}

UAudioComponent* UCoralisWeaponAudioComponent::PlayRule(const UCoralisWeaponSoundSet& Set, int32 RuleIndex, float HeatFraction, bool bFadeIn, float* OutBaseVolume, float* OutBasePitch, float Gain)
{
	const FCoralisWeaponSoundRule& Rule = Set.Rules[RuleIndex];
	const FCoralisWeaponSoundListener& Listener = GetListener(Set);
	AActor* Owner = GetOwner();
	if (!Listener.bEnabled || !Owner || !Owner->GetRootComponent())
	{
		return nullptr;
	}

	TArray<int32, TInlineAllocator<8>> Choices;
	for (int32 i = 0; i < Rule.Sounds.Num(); ++i)
	{
		if (Rule.Sounds[i])
		{
			Choices.Add(i);
		}
	}
	FRuleState& State = RuleStates[RuleIndex];
	if (Choices.Num() > 1)
	{
		Choices.Remove(State.LastVariation);
	}
	if (Choices.Num() == 0)
	{
		return nullptr;
	}
	State.LastVariation = Choices[FMath::RandRange(0, Choices.Num() - 1)];
	USoundBase* Sound = Rule.Sounds[State.LastVariation];
	float StartTime = Rule.StartOffset;

	const float BaseVolume = FMath::FRandRange(Rule.Volume.Min, Rule.Volume.Max) * Listener.VolumeScale;
	const float BasePitch = FMath::FRandRange(Rule.Pitch.Min, Rule.Pitch.Max) * Listener.PitchScale;
	if (OutBaseVolume) { *OutBaseVolume = BaseVolume; }
	if (OutBasePitch) { *OutBasePitch = BasePitch; }
	float HeatVolume, HeatPitch;
	GetHeatScale(Rule, HeatFraction, HeatVolume, HeatPitch);

	// Comes from the muzzle of the model when there is one, and moves with it.
	USceneComponent* Parent = Owner->GetRootComponent();
	FName Socket = NAME_None;
	if (const UCoralisWeaponVisualComponent* Visual = Owner->FindComponentByClass<UCoralisWeaponVisualComponent>())
	{
		const UCoralisWeaponVisualSettings* VisualSettings = Visual->GetVisualSettings();
		UStaticMeshComponent* Model = Visual->GetWeaponMesh();
		if (VisualSettings && Model && Model->DoesSocketExist(VisualSettings->MuzzleSocket))
		{
			Parent = Model;
			Socket = VisualSettings->MuzzleSocket;
		}
	}

	UAudioComponent* Audio = NewObject<UAudioComponent>(Owner, NAME_None, RF_Transient);
	Audio->bAutoActivate = false;
	Audio->bAutoDestroy = true;
	Audio->bStopWhenOwnerDestroyed = true;

	USoundBase* Played = Sound;
	if (Rule.bPositionFollowsHeat && IsStateTrigger(Rule.Trigger))
	{
		if (UCoralisHeatScrubWave* Scrub = MakeScrubWave(Set, Rule, Sound, Audio, HeatFraction))
		{
			Played = Scrub;
			StartTime = 0.f;
		}
	}
	Audio->SetSound(Played);
	Audio->VolumeMultiplier = BaseVolume * HeatVolume * Gain;
	Audio->PitchMultiplier = BasePitch * HeatPitch;
	Audio->bAllowSpatialization = !Listener.bPlay2D;
	if (!Listener.bPlay2D)
	{
		Audio->AttenuationSettings = Rule.AttenuationOverride ? Rule.AttenuationOverride : Listener.Attenuation;
	}
	USoundConcurrency* Concurrency = Rule.ConcurrencyOverride ? Rule.ConcurrencyOverride.Get()
		: (Rule.bUseGroupConcurrency ? Listener.Concurrency.Get() : nullptr);
	if (Concurrency)
	{
		Audio->ConcurrencySet.Add(Concurrency);
	}
	Audio->SetupAttachment(Parent, Socket);
	Audio->RegisterComponent();
	if (bFadeIn && Rule.FadeInTime > 0.f)
	{
		Audio->FadeIn(Rule.FadeInTime, 1.f, StartTime);
	}
	else
	{
		Audio->Play(StartTime);
	}

	if (CVarShowAudioDebug.GetValueOnGameThread())
	{
		UE_LOG(LogCoralisAudio, Log, TEXT("[%s] %s (%s) rule '%s' plays %s volume %.2f pitch %.2f heat %.2f%s"), NetModeText(GetWorld()),
			*Owner->GetName(), &Listener == &Set.OwnWeapon ? TEXT("own") : (&Listener == &Set.Enemies ? TEXT("enemy") : TEXT("other player")),
			*Rule.Name.ToString(), *Sound->GetName(), Audio->VolumeMultiplier, Audio->PitchMultiplier, HeatFraction,
			Audio->IsPlaying() ? TEXT("") : TEXT(" (not audible)"));
	}
	return Audio;
}

UCoralisHeatScrubWave* UCoralisWeaponAudioComponent::MakeScrubWave(const UCoralisWeaponSoundSet& Set, const FCoralisWeaponSoundRule& Rule, USoundBase* Sound, UObject* Outer, float HeatFraction) const
{
	USoundWave* Wave = Cast<USoundWave>(Sound);
	const TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe> Clip = Wave ? Set.GetScrubClip(Wave) : nullptr;
	if (!Clip)
	{
		UE_LOG(LogCoralisAudio, Warning, TEXT("Rule '%s': %s can't follow the heat by position (it needs a plain wave file); playing it normally."),
			*Rule.Name.ToString(), *GetNameSafe(Sound));
		return nullptr;
	}
	UCoralisHeatScrubWave* Scrub = NewObject<UCoralisHeatScrubWave>(Outer, MakeUniqueObjectName(Outer, UCoralisHeatScrubWave::StaticClass(), Wave->GetFName()), RF_Transient);
	// Mixed like the file it plays.
	Scrub->SoundClassObject = Wave->SoundClassObject;
	Scrub->SoundSubmixObject = Wave->SoundSubmixObject;
	FCoralisScrubParams Params;
	Params.SmoothingTime = Rule.PositionSmoothingTime;
	Params.GrainTime = Rule.GrainTime;
	Params.AlignTime = Rule.GrainAlignTime;
	Params.HoldWindowTime = Rule.HoldWindowTime;
	Params.HoldRandomness = Rule.HoldRandomness;
	// The target depends on where the file ends, which is known once the wave is set up.
	Scrub->Setup(Clip.ToSharedRef(), Params, 0.f);
	Scrub->SetTargetTime(GetScrubTargetTime(Rule, *Scrub, HeatFraction), true);
	return Scrub;
}

void UCoralisWeaponAudioComponent::StopSound(TWeakObjectPtr<UAudioComponent>& Sound, float FadeOutTime)
{
	if (UAudioComponent* Audio = Sound.Get(); Audio && Audio->IsPlaying())
	{
		if (CVarShowAudioDebug.GetValueOnGameThread())
		{
			UE_LOG(LogCoralisAudio, Log, TEXT("[%s] %s cuts off %s (fade %.2f s)"), NetModeText(Audio->GetWorld()),
				*GetNameSafe(Audio->GetOwner()), *GetNameSafe(Audio->Sound), FadeOutTime);
		}
		if (FadeOutTime > 0.f)
		{
			Audio->FadeOut(FadeOutTime, 0.f);
		}
		else
		{
			Audio->Stop();
		}
	}
	Sound.Reset();
}

void UCoralisWeaponAudioComponent::StopEverything(const UCoralisWeaponSoundSet* Set, bool bFade)
{
	for (int32 Index = 0; Index < RuleStates.Num(); ++Index)
	{
		FRuleState& State = RuleStates[Index];
		if (State.Sound.IsValid())
		{
			StopSound(State.Sound, bFade && Set && Set->Rules.IsValidIndex(Index) ? Set->Rules[Index].FadeOutTime : 0.f);
		}
		State.bActive = false;
	}
	// Waiting sounds are dropped. Ones already playing are left to finish unless their rule ties them to a state.
	for (FOneShot& OneShot : OneShots)
	{
		StopSound(OneShot.Sound, bFade && Set && Set->Rules.IsValidIndex(OneShot.Rule) ? Set->Rules[OneShot.Rule].FadeOutTime : 0.f);
	}
	OneShots.Reset();
}
