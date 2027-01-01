#include "EdenAudioCapture.h"
#include "EdenAudioBank.h"

#include "Audio.h"
#include "AudioDevice.h"
#include "AudioMixerDevice.h"
#include "AudioMixerPlatformNonRealtime.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "ISubmixBufferListener.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Sound/SoundSubmix.h"

// Keep file I/O, metering and sample conversion off the render thread.
// The offline mixer is stereo. Reject a layout change instead of silently
// mislabelling a multichannel mix or joining buffers at different rates.
struct FEdenAudioCapture::FTap final : ISubmixBufferListener
{
    FCriticalSection Mutex;
    TArray<float> Samples;
    int32 Rate=0;
    bool bClosed=false,bInvalid=false,bTruncated=false;

    virtual bool IsRenderingAudio() const override { return true; }
    virtual const FString& GetListenerName() const override
    {
        static const FString Name(TEXT("EdenAudioQA"));
        return Name;
    }

    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 Count,int32 Channels,
        int32 SampleRate,double) override
    {
        FScopeLock Guard(&Mutex);
        if (bClosed || bInvalid || bTruncated) return;
        if (!Data || Channels!=2 || SampleRate!=Rate || Count<=0 || Count%2)
        {
            bInvalid=true;
            return;
        }
        const int32 Copy=FMath::Min(Count,Rate*2*120-Samples.Num());
        Samples.Append(Data,Copy);
        bTruncated=Copy<Count;
    }
};

FEdenAudioCapture::~FEdenAudioCapture()
{
    Detach();
}

bool FEdenAudioCapture::Start(UWorld* World)
{
    Detach();
    bSignal=false;
    if (!World || UE_BUILD_SHIPPING) return false;
    Device=World->GetAudioDevice();
    if (!Device)
    {
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO_CAPTURE unavailable reason=no_device"));
        Device.Reset();
        return false;
    }
    const int32 Rate=FMath::RoundToInt(Device->GetSampleRate());
    Main=&Device->GetMainSubmixObject();
    if (Rate<8000 || Rate>192000 || !Main.IsValid())
    {
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO_CAPTURE unavailable reason=invalid_mixer rate=%d"),Rate);
        Device.Reset();
        return false;
    }
    // The UE 5.9 offline platform otherwise uses its initialization delta,
    // independent of -FPS. Drive it explicitly once per simulation frame.
    if (Device->GetRenderMode()==Audio::EDeviceRenderMode::Deterministic)
    {
        auto* Mixer=static_cast<Audio::FMixerDevice*>(Device.GetAudioDevice());
        auto* Platform=Mixer->GetAudioMixerPlatform();
        if (Platform && Platform->GetPlatformApi()==TEXT("NonRealtime"))
        {
            Offline=static_cast<Audio::FMixerPlatformNonRealtime*>(Platform);
            Offline->SetRenderOnRequestOnly(true);
        }
    }
    Tap=MakeShared<FTap,ESPMode::ThreadSafe>();
    Tap->Rate=Rate;
    Tap->Samples.Reserve(Rate*2*120);
    Device->RegisterSubmixBufferListener(Tap.ToSharedRef(),*Main.Get());
    UE_LOG(LogTemp,Display,TEXT("EDEN_AUDIO_MIXER mode=%s rate=%d"),
        Audio::DeviceRenderModeToString(Device->GetRenderMode()),Rate);
    return true;
}

void FEdenAudioCapture::Advance(double Seconds)
{
    if (Offline && Device) Offline->RenderAudio(Seconds);
}

void FEdenAudioCapture::Detach()
{
    if (!Tap) return;
    // Unregister queues an audio command. A late callback still owns a
    // shared reference and must leave the completed buffer untouched.
    {
        FScopeLock Guard(&Tap->Mutex);
        Tap->bClosed=true;
    }
    if (Device && Main.IsValid())
        Device->UnregisterSubmixBufferListener(Tap.ToSharedRef(),*Main.Get());
    if (Offline && Device) Offline->SetRenderOnRequestOnly(false);
    Offline=nullptr;
    Tap.Reset();
    Main.Reset();
    Device.Reset();
}

// Match the first generated variant to the stereo submix, not just to the
// command queue. Compare at the device rate after detaching the tap.
static bool CheckCalfSync(const FEdenAudio& Sound,const TArray<float>& Samples,int32 Rate,int32 Event)
{
    double When=0;
    const auto* Clip=Sound.CalfReference(Event,When);
    if (!Clip) return false;
    constexpr int32 Hop=6;
    TArray<float> Ref;
    double Power=0;
    for (int32 J=0;J<Rate*.09;J+=Hop)
    {
        const double P=J*22050./Rate;
        const int32 K=int32(P);
        if (K+1>=Clip->Frames()) break;
        const float V=FMath::Lerp(float(Clip->Samples[K]),float(Clip->Samples[K+1]),float(P-K));
        Ref.Add(V);
        Power+=double(V)*V;
    }
    double Best=0,Delay=0;
    const int32 Start=FMath::Max(0,FMath::RoundToInt((When-.08)*Rate));
    const int32 Stop=FMath::Min(Samples.Num()/2-Ref.Num()*Hop,FMath::RoundToInt((When+.12)*Rate));
    for (int32 Frame=Start;Frame<=Stop;++Frame)
    {
        double Dot=0,Energy=0;
        for (int32 J=0;J<Ref.Num();++J)
        {
            const int32 K=2*(Frame+J*Hop);
            const double V=Samples[K]+Samples[K+1];
            Energy+=V*V;
            Dot+=Ref[J]*V;
        }
        const double Score=Dot/FMath::Sqrt(Energy*Power+1.e-16);
        if (Score>Best) { Best=Score; Delay=double(Frame)/Rate-When; }
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_SYNC event=%d t=%.4f correlation=%.4f offsetMs=%.2f"),
        Event,When,Best,Delay*1000.);
    return Best>=.23 && FMath::Abs(Delay)<.085;
}

void FEdenAudioCapture::Finish(const FString& AbsoluteWavFileName,const FEdenAudio* CalfAudio)
{
    bSignal=false;
    const auto Result=Tap;
    Detach();
    if (!Result || !Result->Samples.Num() || Result->bInvalid)
    {
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO_CAPTURE unavailable reason=missing_or_nonstereo_output"));
        return;
    }

    const int32 Count=Result->Samples.Num();
    const int32 Rate=Result->Rate;
    if (CalfAudio)
    {
        bHoofSynced=CheckCalfSync(*CalfAudio,Result->Samples,Rate,3);
        for (int32 Event:{1,2,4,FEdenAudio::CalfPoint,7,8,9,FEdenAudio::CalfChew,FEdenAudio::CalfRefuse}) CheckCalfSync(*CalfAudio,Result->Samples,Rate,Event);
    }
    TArray<int16> PCM;
    PCM.SetNumUninitialized(Count);
    double Energy=0.;
    float Peak=0.f;
    int32 Silent=0,Clipped=0,Invalid=0;
    for (int32 I=0;I<Count;++I)
    {
        float V=Result->Samples[I];
        if (!FMath::IsFinite(V)) { ++Invalid; V=0.f; }
        Peak=FMath::Max(Peak,FMath::Abs(V));
        Energy+=double(V)*V;
        if (FMath::Abs(V)>=1.f) ++Clipped;
        if (FMath::Abs(V)<.0001f) ++Silent;
        PCM[I]=int16(FMath::RoundToInt(FMath::Clamp(V,-1.f,1.f)*32767.f));
    }
    const double RMS=FMath::Sqrt(Energy/Count);
    const double Duration=double(Count)/(2*Rate);
    TArray<uint8> Wave;
    SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(PCM.GetData()),Count*sizeof(int16),2,Rate);
    const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AudioQA"));
    const bool Saved=FPaths::IsUnderDirectory(AbsoluteWavFileName,Root) &&
        IFileManager::Get().MakeDirectory(*Root,true) &&
        FFileHelper::SaveArrayToFile(Wave,*AbsoluteWavFileName);
    bSignal=Saved && !Result->bTruncated && !Clipped && !Invalid && Duration>=.1 &&
        Count-Silent>=Rate/50 && Peak>.001f && RMS>.00001;
    UE_LOG(LogTemp,Display,TEXT("EDEN_AUDIO_CAPTURE signal=%d format=PCM16 channels=2 rate=%d seconds=%.4f peak=%.6f rms=%.7f silentPct=%.3f clipped=%d invalid=%d truncated=%d saved=%d"),
        bSignal,Rate,Duration,Peak,RMS,100.*Silent/Count,Clipped,Invalid,Result->bTruncated,Saved);
}
