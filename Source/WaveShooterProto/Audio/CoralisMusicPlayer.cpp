// Copyright Acolyte Games. All Rights Reserved.

#include "Audio/CoralisMusicPlayer.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCoralisMusic, Log, All);

USoundBase* UCoralisMusicSettings::ChooseTrack() const
{
	// Asking for a file that is not there would log an error, so look for it first.
	if (!LocalTrack.IsNull() && FPackageName::DoesPackageExist(LocalTrack.GetLongPackageName()))
	{
		if (USoundBase* Local = LocalTrack.LoadSynchronous())
		{
			return Local;
		}
	}
	return Track;
}

ACoralisMusicPlayer::ACoralisMusicPlayer()
{
	// Every machine has its own from the level; nothing is sent.
	bReplicates = false;
}

void ACoralisMusicPlayer::BeginPlay()
{
	Super::BeginPlay();
	if (bStartOnBeginPlay)
	{
		StartMusic();
	}
}

void ACoralisMusicPlayer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bWantsMusic = false;
	GetWorldTimerManager().ClearTimer(PlayTimer);
	if (Audio)
	{
		Audio->Stop();
	}
	Super::EndPlay(EndPlayReason);
}

void ACoralisMusicPlayer::StartMusic()
{
	if (GetNetMode() == NM_DedicatedServer || !Music || !Music->ChooseTrack())
	{
		return;
	}
	bWantsMusic = false;
	GetWorldTimerManager().ClearTimer(PlayTimer);
	if (Audio)
	{
		Audio->Stop();
	}
	bWantsMusic = true;
	if (Music->StartDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(PlayTimer, FTimerDelegate::CreateUObject(this, &ThisClass::PlayTrack, true), Music->StartDelay, false);
	}
	else
	{
		PlayTrack(true);
	}
}

void ACoralisMusicPlayer::StopMusic()
{
	bWantsMusic = false;
	GetWorldTimerManager().ClearTimer(PlayTimer);
	if (Audio && Audio->IsPlaying())
	{
		if (Music && Music->FadeOutTime > 0.f)
		{
			Audio->FadeOut(Music->FadeOutTime, 0.f);
		}
		else
		{
			Audio->Stop();
		}
	}
}

void ACoralisMusicPlayer::PlayTrack(bool bFadeIn)
{
	USoundBase* Track = bWantsMusic && Music ? Music->ChooseTrack() : nullptr;
	if (!Track)
	{
		return;
	}
	if (!Audio)
	{
		Audio = NewObject<UAudioComponent>(this, NAME_None, RF_Transient);
		Audio->bAutoActivate = false;
		Audio->bAutoDestroy = false;
		Audio->bAllowSpatialization = false;
		Audio->bIsMusic = true;
		Audio->OnAudioFinished.AddDynamic(this, &ThisClass::HandleTrackFinished);
		Audio->RegisterComponent();
	}
	Audio->SetSound(Track);
	Audio->bIsUISound = Music->bPlayWhilePaused;
	Audio->VolumeMultiplier = Music->Volume;
	Audio->PitchMultiplier = Music->Pitch;
	if (bFadeIn && Music->FadeInTime > 0.f)
	{
		Audio->FadeIn(Music->FadeInTime, 1.f);
	}
	else
	{
		Audio->Play();
	}
	UE_LOG(LogCoralisMusic, Log, TEXT("%s plays %s (%.1f s, volume %.2f)"), *GetWorld()->GetName(), *Track->GetName(),
		Track->GetDuration(), Music->Volume);
}

void ACoralisMusicPlayer::HandleTrackFinished()
{
	if (bWantsMusic && Music && Music->bLoop && !GetWorld()->bIsTearingDown)
	{
		GetWorldTimerManager().SetTimer(PlayTimer, FTimerDelegate::CreateUObject(this, &ThisClass::PlayTrack, false),
			FMath::Max(Music->GapBetweenLoops, MinRestartWait), false);
	}
}
