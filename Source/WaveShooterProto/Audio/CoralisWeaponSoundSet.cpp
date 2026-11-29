// Copyright Acolyte Games. All Rights Reserved.

#include "Audio/CoralisWeaponSoundSet.h"

#include "Audio/CoralisHeatScrubWave.h"
#include "Sound/SoundWave.h"
#include "UObject/ObjectSaveContext.h"

TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe> UCoralisWeaponSoundSet::GetScrubClip(USoundWave* Wave) const
{
	if (!Wave)
	{
		return nullptr;
	}
	FString Key = Wave->GetPathName();
#if WITH_EDITOR
	Key += Wave->CompressedDataGuid.ToString();
#endif
	if (const TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe>* Cached = ScrubClipCache.Find(Key))
	{
		return *Cached;
	}

	TArray<uint8> Pcm;
	int32 NumChannels = 0;
	int32 SampleRate = 0;
	if (const FCoralisCookedScrubClip* Cooked = CookedScrubClips.FindByPredicate([Wave](const FCoralisCookedScrubClip& Clip) { return Clip.Wave == Wave; }))
	{
		Pcm = Cooked->Pcm;
		NumChannels = Cooked->NumChannels;
		SampleRate = Cooked->SampleRate;
	}
#if WITH_EDITOR
	else
	{
		uint32 ImportedRate = 0;
		uint16 ImportedChannels = 0;
		if (Wave->GetImportedSoundWaveData(Pcm, ImportedRate, ImportedChannels))
		{
			NumChannels = ImportedChannels;
			SampleRate = static_cast<int32>(ImportedRate);
		}
	}
#endif

	if (NumChannels <= 0 || SampleRate <= 0 || Pcm.Num() < NumChannels * static_cast<int32>(sizeof(int16)))
	{
		return nullptr;
	}
	TSharedRef<FCoralisScrubClip, ESPMode::ThreadSafe> Clip = MakeShared<FCoralisScrubClip, ESPMode::ThreadSafe>();
	Clip->NumChannels = NumChannels;
	Clip->SampleRate = SampleRate;
	Clip->Samples.SetNumUninitialized(Pcm.Num() / sizeof(int16));
	FMemory::Memcpy(Clip->Samples.GetData(), Pcm.GetData(), Clip->Samples.Num() * sizeof(int16));
	ScrubClipCache.Add(Key, Clip);
	return Clip;
}

#if WITH_EDITOR
void UCoralisWeaponSoundSet::PreSave(FObjectPreSaveContext SaveContext)
{
	Super::PreSave(SaveContext);

	// Packaged games can't read the samples from a wave, so the cooked asset carries them. The asset in the project never does.
	CookedScrubClips.Reset();
	if (!SaveContext.IsCooking())
	{
		return;
	}
	for (const FCoralisWeaponSoundRule& Rule : Rules)
	{
		if (!Rule.bPositionFollowsHeat)
		{
			continue;
		}
		for (USoundBase* Sound : Rule.Sounds)
		{
			USoundWave* Wave = Cast<USoundWave>(Sound);
			if (!Wave || CookedScrubClips.ContainsByPredicate([Wave](const FCoralisCookedScrubClip& Clip) { return Clip.Wave == Wave; }))
			{
				continue;
			}
			if (const TSharedPtr<const FCoralisScrubClip, ESPMode::ThreadSafe> Source = GetScrubClip(Wave))
			{
				FCoralisCookedScrubClip& Cooked = CookedScrubClips.AddDefaulted_GetRef();
				Cooked.Wave = Wave;
				Cooked.NumChannels = Source->NumChannels;
				Cooked.SampleRate = Source->SampleRate;
				Cooked.Pcm.Append(reinterpret_cast<const uint8*>(Source->Samples.GetData()), Source->Samples.Num() * sizeof(int16));
			}
		}
	}
}
#endif
