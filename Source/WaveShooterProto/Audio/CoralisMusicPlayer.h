// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Info.h"
#include "CoralisMusicPlayer.generated.h"

class UAudioComponent;
class USoundBase;

/** A piece of music and how it is played. */
UCLASS(BlueprintType)
class WAVESHOOTERPROTO_API UCoralisMusicSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The track everyone has. It plays when there is no Local Track on this machine. Both empty = no music. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	TObjectPtr<USoundBase> Track;

	/**
	 * Plays instead of Track where its file exists. For music that is not in the repository, such as a licensed track:
	 * a machine without the file uses Track and reports nothing missing.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	TSoftObjectPtr<USoundBase> LocalTrack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music", meta = (ClampMin = "0"))
	float Volume = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music", meta = (ClampMin = "0.1"))
	float Pitch = 1.f;

	/** Wait after the level begins before the music starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music", meta = (ClampMin = "0", Units = "Seconds"))
	float StartDelay = 0.f;

	/** Used the first time it starts, not on each loop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music", meta = (ClampMin = "0", Units = "Seconds"))
	float FadeInTime = 2.f;

	/** Used by Stop Music. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music", meta = (ClampMin = "0", Units = "Seconds"))
	float FadeOutTime = 2.f;

	/** Starts the track again when it ends. A wave with its own Looping box ticked loops without any gap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	bool bLoop = true;

	/** Silence between the end of the track and the next time round. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music", meta = (ClampMin = "0", Units = "Seconds", EditCondition = "bLoop"))
	float GapBetweenLoops = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Music")
	bool bPlayWhilePaused = true;

	/** The Local Track where this machine has it, otherwise Track. Loads the Local Track if needed. */
	UFUNCTION(BlueprintCallable, Category = "Music")
	USoundBase* ChooseTrack() const;
};

/**
 * Put one in a level to give it music. It starts when the level begins, on each machine for itself.
 */
UCLASS(Blueprintable)
class WAVESHOOTERPROTO_API ACoralisMusicPlayer : public AInfo
{
	GENERATED_BODY()

public:
	ACoralisMusicPlayer();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|Music")
	TObjectPtr<UCoralisMusicSettings> Music;

	/** Off = nothing plays until Start Music is called. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coralis|Music")
	bool bStartOnBeginPlay = true;

	/** Starts the track from the beginning, on this machine only. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Music")
	void StartMusic();

	/** Fades the music out, on this machine only. */
	UFUNCTION(BlueprintCallable, Category = "Coralis|Music")
	void StopMusic();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void PlayTrack(bool bFadeIn);

	UFUNCTION()
	void HandleTrackFinished();

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Audio;

	FTimerHandle PlayTimer;
	bool bWantsMusic = false;

	/** The shortest wait before the next time round, so that a track which can't play is not restarted without end (s). */
	static constexpr float MinRestartWait = 0.05f;
};
