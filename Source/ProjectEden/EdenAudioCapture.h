#pragma once

#include "CoreMinimal.h"
#include "AudioDeviceHandle.h"

namespace Audio { class FMixerPlatformNonRealtime; }
class USoundSubmix;
class UWorld;

// Game-thread owner for an opt-in QA tap on this world's main submix.
class FEdenAudioCapture
{
public:
    FEdenAudioCapture()=default;
    FEdenAudioCapture(const FEdenAudioCapture&)=delete;
    FEdenAudioCapture& operator=(const FEdenAudioCapture&)=delete;
    ~FEdenAudioCapture();

    bool Start(UWorld* World);
    void Advance(double Seconds);
    void Finish(const FString& AbsoluteWavFileName,const struct FEdenAudio* CalfAudio=nullptr);
    bool bSignal=false,bHoofSynced=false;

private:
    struct FTap;
    void Detach();
    FAudioDeviceHandle Device;
    Audio::FMixerPlatformNonRealtime* Offline=nullptr;
    TWeakObjectPtr<USoundSubmix> Main;
    TSharedPtr<FTap,ESPMode::ThreadSafe> Tap;
};
