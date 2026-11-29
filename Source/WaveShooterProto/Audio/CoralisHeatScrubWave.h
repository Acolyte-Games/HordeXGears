// Copyright Acolyte Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include <atomic>
#include "CoralisHeatScrubWave.generated.h"

/** The decoded audio of one wave file, shared by everything that scrubs it. */
struct FCoralisScrubClip
{
	/** Interleaved 16 bit samples. */
	TArray<int16> Samples;
	int32 NumChannels = 1;
	int32 SampleRate = 48000;

	int32 NumFrames() const { return NumChannels > 0 ? Samples.Num() / NumChannels : 0; }
};

/** How one scrubbed sound moves through its file. Times are in seconds. */
struct FCoralisScrubParams
{
	float SmoothingTime = 0.f;
	float GrainTime = 0.08f;
	float AlignTime = 0.012f;
	/** How much of the file around the position keeps playing on while the position stands still. 0 = repeat one spot. */
	float HoldWindowTime = 0.f;
	/** 0 = the held stretch repeats evenly, 1 = each repeat starts at a random point of it. */
	float HoldRandomness = 0.f;
};

/**
 * Plays a wave file at a position set from outside, like a throttle: moving the position forward plays the file forward,
 * moving it back plays it backwards, and holding it keeps the sound going around that spot. The output is built from
 * short overlapping pieces, each lined up with the one before it, so the pitch stays that of the file and does not depend
 * on how fast the position moves. While the position moves forward slowly or stands still, the file simply plays on for
 * as long as it stays inside the hold window, and then jumps back with a crossfade.
 */
UCLASS(Transient)
class WAVESHOOTERPROTO_API UCoralisHeatScrubWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	UCoralisHeatScrubWave(const FObjectInitializer& ObjectInitializer);

	/** Must be called once, before the sound is played. */
	void Setup(const TSharedRef<const FCoralisScrubClip, ESPMode::ThreadSafe>& InClip, const FCoralisScrubParams& Params, float StartTargetTime);

	/** Where in the file to head for (s). May be called every frame. With bSnap it jumps there instead of travelling. */
	void SetTargetTime(float Seconds, bool bSnap = false)
	{
		TargetTime.store(Seconds, std::memory_order_relaxed);
		if (bSnap)
		{
			bSnapRequested.store(true, std::memory_order_relaxed);
		}
	}

	/** The last place in the file the position can reach (s). */
	float GetEndTime() const { return Clip ? static_cast<float>(LastStart) / Clip->SampleRate : 0.f; }

	/** Where in the file the sound being made now comes from (s). */
	float GetPlayPosition() const { return PlayPosition.load(std::memory_order_relaxed); }

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	/** Produces the next half grain into Pending. */
	void RenderHop();
	double TargetFrame() const;
	/** The start frame near Ideal that carries on most smoothly from the previous grain. */
	int32 FindAlignedStart(int32 Ideal, int32 Natural) const;
	float MonoAt(int32 Frame) const;

	TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe> Clip;
	std::atomic<float> TargetTime{ 0.f };
	std::atomic<float> PlayPosition{ 0.f };
	std::atomic<bool> bSnapRequested{ false };

	// Set up before playing; afterwards only the thread that generates audio uses these.
	TArray<float> FadeIn;
	TArray<int16> Pending;
	int32 PendingRead = 0;
	int32 HopFrames = 0;
	int32 AlignFrames = 0;
	int32 LastStart = 0;
	int32 HalfHoldFrames = 0;
	float HoldRandomness = 0.f;
	FRandomStream Random;
	int32 PreviousStart = INDEX_NONE;
	double Position = 0.0;
	float FollowPerHop = 1.f;
};
