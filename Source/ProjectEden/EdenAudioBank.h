#pragma once
#include "EdenAudio.h"

struct FEdenClip
{
    TArray<int16> Samples;
    int32 Channels=0,Row=-1;
    int32 Frames() const { return Samples.Num()/Channels; }
};
struct FEdenAudioBank
{
    TArray<FEdenClip> Groups[int32(EEdenCue::Count)];
    int32 Loaded=0,Missing=0;
    bool bIncomplete=false;
    FString ArchiveRoot;
    int64 Bytes=0;
    bool Load();
    static bool LoadCalfWave(const FString& Path,FEdenClip& Clip);
    static const TCHAR* Label(EEdenCue Cue);
};
