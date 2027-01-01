#include "EdenAudioBank.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Serialization/JsonSerializer.h"

const TCHAR* FEdenAudioBank::Label(EEdenCue Cue)
{
    static const TCHAR* Names[]={
        TEXT("Inland"),TEXT("Ocean"),TEXT("Shore"),TEXT("High"),TEXT("Bird"),TEXT("Wave"),
        TEXT("Surf"),TEXT("Wind"),TEXT("Rustle"),TEXT("Menu"),TEXT("Land"),TEXT("Lift"),
        TEXT("Child"),TEXT("Man"),TEXT("Woman"),TEXT("Uproot"),TEXT("Fell"),TEXT("Tap"),
        TEXT("Water"),TEXT("Gift"),TEXT("Wood"),TEXT("Food"),TEXT("Chop"),TEXT("Dig"),
        TEXT("Cast"),TEXT("Gravel"),TEXT("Grass"),TEXT("Splash"),TEXT("Fence"),TEXT("RockL"),
        TEXT("RockM"),TEXT("RockS"),TEXT("Rocks"),TEXT("Pebbles"),TEXT("Trunk"),TEXT("Branches"),TEXT("RoleWood"),TEXT("RoleFarm"),TEXT("RoleFish"),TEXT("RoleFamily"),
        TEXT("MiracleHeal"),TEXT("MiracleFood"),TEXT("MiracleSelect"),TEXT("MiracleFail"),
        TEXT("MiracleCharge"),TEXT("MiracleReady"),TEXT("MiracleFoodVoice"),TEXT("MiracleHealVoice"),
        TEXT("MiracleGesture"),TEXT("MiracleCancel")
    };
    static_assert(UE_ARRAY_COUNT(Names)==int32(EEdenCue::Count));
    return Names[int32(Cue)];
}

namespace EdenWave
{
static int32 U16(const uint8* P) { return P[0]+(P[1]<<8); }
static uint32 U32(const uint8* P) { return U16(P)+(uint32(U16(P+2))<<16); }

// Microsoft ADPCM WAVE blocks. Coefficient pairs come from the local format
// descriptor. The older seed precedes the newer seed in the decoded signal.
static bool Adpcm(FEdenClip& Clip,const uint8* F,int32 FLen,const uint8* Data,int32 Size,uint32 Frames)
{
    const int32 C=Clip.Channels;
    const int32 Block=U16(F+12);
    if (FLen<26 || U16(F+14)!=4 || Block<=7*C || Size%Block) return false;
    const int32 Count=U16(F+20);
    const int32 Per=U16(F+18);
    if (Count<1 || Count>32 || FLen<22+4*Count || Per!=2+(Block-C*7)*2/C) return false;
    if (!Frames || Frames>uint32((Size/Block)*Per) || Frames>22050*15) return false;
    Clip.Samples.Reserve(Size*2);
    static constexpr int32 Adjust[]={230,230,230,230,307,409,512,614,768,614,512,409,307,230,230,230};
    for (int32 Base=0;Base<Size;Base+=Block)
    {
        const uint8* B=Data+Base;
        int32 A[2],D[2],Prev[2],Old[2],Step[2];
        for (int32 I=0;I<C;++I)
        {
            if (B[I]>=Count) return false;
            const uint8* Coeff=F+22+4*int32(B[I]);
            A[I]=int16(U16(Coeff));
            D[I]=int16(U16(Coeff+2));
            Step[I]=U16(B+C+2*I);
            Prev[I]=int16(U16(B+3*C+2*I));
            Old[I]=int16(U16(B+5*C+2*I));
            Clip.Samples.Add(int16(Old[I]));
        }
        for (int32 I=0;I<C;++I) Clip.Samples.Add(int16(Prev[I]));
        for (int32 J=7*C;J<Block;++J)
        {
            for (int32 Half=0;Half<2;++Half)
            {
                const int32 Nibble=Half ? B[J]&15 : B[J]>>4;
                const int32 I=Half%C;
                const int32 Pred=int32((int64(Prev[I])*A[I]+int64(Old[I])*D[I])/256);
                const int32 X=FMath::Clamp(Pred+Step[I]*(Nibble<8 ? Nibble : Nibble-16),-32768,32767);
                Clip.Samples.Add(int16(X));
                Old[I]=Prev[I];
                Prev[I]=X;
                Step[I]=FMath::Clamp(Step[I]*Adjust[Nibble]/256,16,1048576);
            }
        }
    }
    Clip.Samples.SetNum(int32(Frames)*C,EAllowShrinking::No);
    return true;
}

static bool Decode(const TArray<uint8>& Raw,FEdenClip& Clip,int32* CustomRate=nullptr)
{
    const uint8* B=Raw.GetData();
    if (Raw.Num()<44 || FMemory::Memcmp(B,"RIFF",4) || FMemory::Memcmp(B+8,"WAVE",4) ||
        U32(B+4)>uint32(Raw.Num()-8)) return false;
    const int32 Limit=int32(U32(B+4))+8;
    const uint8* F=nullptr;
    const uint8* Data=nullptr;
    int32 FLen=0,Bytes=0;
    uint32 Frames=0;
    for (int32 I=12;I<=Limit-8;)
    {
        const uint32 Len=U32(B+I+4);
        if (Len>uint32(Limit-I-8)) return false;
        if (!FMemory::Memcmp(B+I,"fmt ",4)) { F=B+I+8; FLen=int32(Len); }
        if (!FMemory::Memcmp(B+I,"data",4)) { Data=B+I+8; Bytes=int32(Len); }
        if (!FMemory::Memcmp(B+I,"fact",4) && Len>=4) Frames=U32(B+I+8);
        I+=8+int32(Len+(Len&1));
    }
    if (!F || !Data || Bytes<2 || FLen<16) return false;
    const uint32 Rate=U32(F+4);
    if (CustomRate)
    {
        if (U16(F)!=1 || Rate<8000 || Rate>48000) return false;
        *CustomRate=int32(Rate);
    }
    else if (Rate!=22050) return false;
    Clip.Channels=U16(F+2);
    if (Clip.Channels<1 || Clip.Channels>2) return false;
    if (U16(F)==2) return Adpcm(Clip,F,FLen,Data,Bytes,Frames);
    if (U16(F)!=1 || U16(F+14)!=16 || Bytes%(Clip.Channels*2)) return false;
    Clip.Samples.SetNumUninitialized(Bytes/2);
    FMemory::Memcpy(Clip.Samples.GetData(),Data,Bytes);
    return true;
}
}

// Decode before starting the audio thread. Local effects share the mixer's
// mono format so spatialization and the synchronization probe see one signal.
bool FEdenAudioBank::LoadCalfWave(const FString& Path,FEdenClip& Clip)
{
    IPlatformFile& Files=FPlatformFileManager::Get().GetPlatformPhysical();
    TUniquePtr<IFileHandle> File(Files.OpenRead(*Path));
    if (!File) return false;
    const int64 Size=File->Size();
    if (Size<44 || Size>1024*1024) return false;
    TArray<uint8> Raw;
    Raw.SetNumUninitialized(int32(Size));
    FEdenClip Source;
    int32 Rate=0;
    if (!File->Read(Raw.GetData(),Size) || !EdenWave::Decode(Raw,Source,&Rate)) return false;
    const int32 Frames=Source.Frames();
    if (Frames*20<Rate || Frames>Rate*4) return false;
    auto Mono=[&](int32 Frame)
    {
        const int32 I=Frame*Source.Channels;
        return .5*(Source.Samples[I]+Source.Samples[I+Source.Channels-1]);
    };
    const double Step=Rate/22050.;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(FMath::FloorToInt(Frames/Step));
    int32 Peak=0;
    for (int32 I=0;I<Samples.Num();++I)
    {
        const double Start=I*Step;
        const int32 K=int32(Start);
        double Value=0;
        if (Step<=1.)
            Value=FMath::Lerp(Mono(K),Mono(FMath::Min(K+1,Frames-1)),Start-K);
        else
        {
            // Integrate over the output frame, including fractional edges.
            const double End=Start+Step;
            for (int32 J=K;J<Frames && J<End;++J)
                Value+=Mono(J)*(FMath::Min(End,J+1.)-FMath::Max(Start,double(J)))/Step;
        }
        Samples[I]=int16(FMath::RoundToInt(Value));
        Peak=FMath::Max(Peak,FMath::Abs(int32(Samples[I])));
    }
    if (!Peak) return false;
    if (Peak>24500)
        for (auto& S:Samples) S=int16(int32(S)*24500/Peak);
    Clip.Channels=1;
    Clip.Samples=MoveTemp(Samples);
    return true;
}

bool FEdenAudioBank::Load()
{
    IPlatformFile& Files=FPlatformFileManager::Get().GetPlatformPhysical();
    const FString Local=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("ArchiveAudio"));
    if (Files.DirectoryExists(*Local)) ArchiveRoot=Local;
    FString Text;
    TSharedPtr<FJsonObject> Root;
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    FString Directory,VoiceCache;
    int32 Version=0;
    if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Local/AudioEvents.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root ||
        !Root->TryGetNumberField(TEXT("version"),Version) || Version!=1 ||
        !Root->TryGetStringField(TEXT("audioRoot"),Directory) ||
        !Root->TryGetArrayField(TEXT("groups"),Rows)) return false;
    Root->TryGetStringField(TEXT("voiceCacheRoot"),VoiceCache);
    if (!ArchiveRoot.IsEmpty())
    {
        Directory=ArchiveRoot;
        VoiceCache=ArchiveRoot/TEXT("RoleVoice");
        UE_LOG(LogTemp,Display,TEXT("EDEN_AUDIO_SOURCE archive=1"));
    }
    else FParse::Value(FCommandLine::Get(),TEXT("EdenAudioRoot="),Directory);
    if (Directory.IsEmpty() || FPaths::IsRelative(Directory) || Directory.StartsWith(TEXT("\\\\")) ||
        Directory.StartsWith(TEXT("//"))) return false;
    TSet<FString> Warned;
    const TSet<FString> Allowed={TEXT("SFX/Game/InGame.sad"),TEXT("SFX/Game/editor.sad"),TEXT("SFX/Game/spells.sad"),
        TEXT("SFX/Atmos/ocean.sad"),TEXT("SFX/Atmos/shore.sad"),TEXT("SFX/Atmos/country.sad"),TEXT("SFX/Atmos/high.sad"),
        TEXT("Dialogue/Guidance.sad"),TEXT("Dialogue/SpellDialogue.sad")};
    int32 Requested=0;
    for (const auto& Row:*Rows)
    {
        const TSharedPtr<FJsonObject>* Object=nullptr;
        const TArray<TSharedPtr<FJsonValue>>* Entries=nullptr;
        FString Event,Bank;
        int32 Total=0;
        if (!Row->TryGetObject(Object) || !(*Object)->TryGetStringField(TEXT("event"),Event) ||
            !(*Object)->TryGetStringField(TEXT("bank"),Bank) || !Allowed.Contains(Bank) ||
            !(*Object)->TryGetNumberField(TEXT("bytes"),Total) ||
            !(*Object)->TryGetArrayField(TEXT("clips"),Entries)) continue;
        int32 K=0;
        while (K<int32(EEdenCue::Count) && !Event.Equals(Label(EEdenCue(K)),ESearchCase::CaseSensitive)) ++K;
        if (K>=int32(EEdenCue::Count) || Groups[K].Num()) continue;
        if (K>=int32(EEdenCue::MiracleHeal) && ArchiveRoot.IsEmpty()) continue;
        Requested+=Entries->Num();
        const FString File=Directory/Bank;
        TUniquePtr<IFileHandle> Reader(Files.OpenRead(*File));
        if (!Reader || Reader->Size()!=Total)
        {
            if (!Warned.Contains(Bank))
                UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO_BANK missing or different revision: %s"),*Bank);
            Warned.Add(Bank);
            continue;
        }
        for (const auto& Entry:*Entries)
        {
            const TSharedPtr<FJsonObject>* Info=nullptr;
            int32 Offset=0,Size=0;
            uint32 Expected=0;
            FEdenClip Sample;
            if (!Entry->TryGetObject(Info) || !(*Info)->TryGetNumberField(TEXT("id"),Sample.Row) ||
                !(*Info)->TryGetNumberField(TEXT("offset"),Offset) || !(*Info)->TryGetNumberField(TEXT("length"),Size) ||
                !(*Info)->TryGetNumberField(TEXT("crc"),Expected) || Size<44 || Size>2000000 ||
                Offset<0 || Offset>Total-Size || Bytes>32*1024*1024 || !Reader->Seek(Offset)) continue;
            TArray<uint8> Raw;
            Raw.SetNumUninitialized(Size);
            bool Valid=Reader->Read(Raw.GetData(),Size) && FCrc::MemCrc32(Raw.GetData(),Size)==Expected;
            if (Valid && Bank==TEXT("Dialogue/Guidance.sad"))
            {
                FString Name;
                uint32 DecodedCRC=0;
                Valid=K>=int32(EEdenCue::RoleWood) && K<=int32(EEdenCue::RoleFamily) && !FPaths::IsRelative(VoiceCache) &&
                    (*Info)->TryGetStringField(TEXT("decoded"),Name) && Name==FString(Label(EEdenCue(K)))+TEXT(".wav") &&
                    (*Info)->TryGetNumberField(TEXT("decodedCrc"),DecodedCRC);
                if (Valid)
                {
                    TUniquePtr<IFileHandle> Cached(Files.OpenRead(*(VoiceCache/Name)));
                    Valid=Cached && Cached->Size()>44 && Cached->Size()<500000;
                    if (Valid)
                    {
                        Raw.SetNumUninitialized(Cached->Size());
                        Valid=Cached->Read(Raw.GetData(),Raw.Num()) && FCrc::MemCrc32(Raw.GetData(),Raw.Num())==DecodedCRC;
                    }
                }
            }
            if (!Valid || !EdenWave::Decode(Raw,Sample) || Sample.Frames()<16)
            {
                UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO_BANK invalid event=%s row=%d"),*Event,Sample.Row);
                continue;
            }
            Bytes+=Sample.Samples.GetAllocatedSize();
            ++Loaded;
            Groups[K].Add(MoveTemp(Sample));
        }
    }
    for (int32 I=0;I<int32(EEdenCue::RoleWood);++I) Missing+=Groups[I].IsEmpty();
    if (Loaded!=Requested)
        UE_LOG(LogTemp,Warning,TEXT("EDEN_AUDIO_BANK skipped=%d of %d"),Requested-Loaded,Requested);
    UE_LOG(LogTemp,Display,TEXT("EDEN_AUDIO_BANK loaded=%d missingGroups=%d memoryMiB=%.2f"),Loaded,Missing,Bytes/1048576.);
    bIncomplete=Loaded!=Requested;
    return Loaded>0;
}
