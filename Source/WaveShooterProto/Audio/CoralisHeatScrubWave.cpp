// Copyright Acolyte Games. All Rights Reserved.

#include "Audio/CoralisHeatScrubWave.h"

namespace
{
	/** The line-up search looks at every this many frames first, then at the frames around the best one. */
	constexpr int32 SearchStride = 4;

	// Speeds of the position, in file seconds per second.
	/** Slower than this either way, the position counts as standing still. */
	constexpr double HeldSpeed = 0.25;
	/** Going back faster than this, the sound is built from pieces at the position instead of playing on. */
	constexpr double ReverseSpeed = 0.2;
}

UCoralisHeatScrubWave::UCoralisHeatScrubWave(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Duration = INDEFINITELY_LOOPING_DURATION;
	bLooping = false;
}

void UCoralisHeatScrubWave::Setup(const TSharedRef<const FCoralisScrubClip, ESPMode::ThreadSafe>& InClip, const FCoralisScrubParams& Params, float StartTargetTime)
{
	Clip = InClip;
	NumChannels = InClip->NumChannels;
	SetSampleRate(InClip->SampleRate);

	const float Rate = static_cast<float>(InClip->SampleRate);
	const int32 NumFrames = InClip->NumFrames();
	HopFrames = FMath::Clamp(FMath::RoundToInt(Params.GrainTime * Rate * 0.5f), 1, FMath::Max(NumFrames / 4, 1));
	AlignFrames = FMath::Max(FMath::RoundToInt(Params.AlignTime * Rate), 0);

	// A grain is two hops long and has to stay inside the file.
	LastStart = FMath::Max(NumFrames - 2 * HopFrames, 0);
	HalfHoldFrames = FMath::Max(FMath::RoundToInt(Params.HoldWindowTime * Rate * 0.5f), 0);
	HoldRandomness = FMath::Clamp(Params.HoldRandomness, 0.f, 1.f);
	Random.GenerateNewSeed();
	FollowPerHop = Params.SmoothingTime > 0.f ? 1.f - FMath::Exp(-HopFrames / (Params.SmoothingTime * Rate)) : 1.f;

	// Two of these, one rising and one falling, always add up to one.
	FadeIn.SetNumUninitialized(HopFrames);
	for (int32 i = 0; i < HopFrames; ++i)
	{
		FadeIn[i] = 0.5f - 0.5f * FMath::Cos(UE_PI * i / HopFrames);
	}
	Pending.SetNumZeroed(HopFrames * NumChannels);
	PendingRead = Pending.Num();
	PreviousStart = INDEX_NONE;

	SetTargetTime(StartTargetTime);
	Position = TargetFrame();
	PlayPosition.store(static_cast<float>(Position / Rate));
}

int32 UCoralisHeatScrubWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	if (!Clip || Clip->NumFrames() < 2 * HopFrames || HopFrames <= 0)
	{
		return 0;
	}
	OutAudio.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Out = reinterpret_cast<int16*>(OutAudio.GetData());
	for (int32 Written = 0; Written < NumSamples;)
	{
		if (PendingRead >= Pending.Num())
		{
			RenderHop();
		}
		const int32 Count = FMath::Min(NumSamples - Written, Pending.Num() - PendingRead);
		FMemory::Memcpy(Out + Written, Pending.GetData() + PendingRead, Count * sizeof(int16));
		Written += Count;
		PendingRead += Count;
	}
	return NumSamples;
}

double UCoralisHeatScrubWave::TargetFrame() const
{
	return FMath::Clamp(static_cast<double>(TargetTime.load(std::memory_order_relaxed)) * Clip->SampleRate, 0.0, static_cast<double>(LastStart));
}

void UCoralisHeatScrubWave::RenderHop()
{
	const double Previous = Position;
	const double Target = TargetFrame();
	const bool bSnap = bSnapRequested.exchange(false, std::memory_order_relaxed);
	Position = bSnap ? Target : Position + (Target - Position) * FollowPerHop;
	const double Speed = bSnap ? 0.0 : (Position - Previous) / HopFrames;

	// What the previous grain would play next; its second half is still to come.
	const int32 Natural = PreviousStart == INDEX_NONE ? INDEX_NONE : PreviousStart + HopFrames;
	const bool bMayPlayOn = HalfHoldFrames > 0 && Speed > -ReverseSpeed;
	int32 Start;
	if (Natural == INDEX_NONE)
	{
		Start = FMath::RoundToInt32(Position);
	}
	else if (bMayPlayOn && Natural <= LastStart && FMath::Abs(Natural - Position) <= HalfHoldFrames)
	{
		// Plays on untouched.
		Start = Natural;
	}
	else
	{
		double Ideal = Position;
		if (bMayPlayOn && Speed < HeldSpeed)
		{
			// Goes back to the early part of the window, so there is a stretch to play on through.
			Ideal -= HalfHoldFrames * (1.0 - HoldRandomness * Random.FRand());
		}
		Start = FindAlignedStart(FMath::Clamp(FMath::RoundToInt32(Ideal), 0, LastStart), Natural);
	}
	PlayPosition.store(static_cast<float>(static_cast<double>(Start) / Clip->SampleRate), std::memory_order_relaxed);

	const int32 Channels = Clip->NumChannels;
	const int16* Source = Clip->Samples.GetData();
	for (int32 Frame = 0; Frame < HopFrames; ++Frame)
	{
		const float In = FadeIn[Frame];
		for (int32 Channel = 0; Channel < Channels; ++Channel)
		{
			float Value = Source[(Start + Frame) * Channels + Channel] * In;
			if (Natural != INDEX_NONE)
			{
				Value += Source[(Natural + Frame) * Channels + Channel] * (1.f - In);
			}
			Pending[Frame * Channels + Channel] = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(Value), MIN_int16, MAX_int16));
		}
	}
	PreviousStart = Start;
	PendingRead = 0;
}

int32 UCoralisHeatScrubWave::FindAlignedStart(int32 Ideal, int32 Natural) const
{
	const int32 First = FMath::Clamp(Ideal - AlignFrames, 0, LastStart);
	const int32 Last = FMath::Clamp(Ideal + AlignFrames, 0, LastStart);

	// How alike the candidate and the natural continuation are, regardless of how loud the candidate is.
	auto Score = [this, Natural](int32 Candidate)
	{
		float Product = 0.f;
		float Energy = 1.f;
		for (int32 Frame = 0; Frame < HopFrames; Frame += SearchStride)
		{
			const float Value = MonoAt(Candidate + Frame);
			Product += Value * MonoAt(Natural + Frame);
			Energy += Value * Value;
		}
		return Product / FMath::Sqrt(Energy);
	};

	int32 Best = FMath::Clamp(Ideal, 0, LastStart);
	float BestScore = Score(Best);
	auto Try = [&Score, &Best, &BestScore](int32 Candidate)
	{
		const float CandidateScore = Score(Candidate);
		if (CandidateScore > BestScore)
		{
			BestScore = CandidateScore;
			Best = Candidate;
		}
	};
	for (int32 Candidate = First; Candidate <= Last; Candidate += SearchStride)
	{
		Try(Candidate);
	}
	const int32 Coarse = Best;
	for (int32 Candidate = FMath::Max(First, Coarse - SearchStride + 1); Candidate <= FMath::Min(Last, Coarse + SearchStride - 1); ++Candidate)
	{
		Try(Candidate);
	}
	return Best;
}

float UCoralisHeatScrubWave::MonoAt(int32 Frame) const
{
	const int32 Channels = Clip->NumChannels;
	const int16* Sample = Clip->Samples.GetData() + Frame * Channels;
	float Sum = 0.f;
	for (int32 Channel = 0; Channel < Channels; ++Channel)
	{
		Sum += Sample[Channel];
	}
	return Sum / Channels;
}
