#include "CalfMemory.h"
#include "EdenCalf.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace CalfMemoryFile
{
constexpr uint32 Magic=0x4D4C4143; // CALM
constexpr uint16 Version=2;
constexpr int32 MaxBytes=65536;

enum class ERead { Missing, Ready, Broken, Incompatible, Unreadable };

ERead Read(const FString& Path,bool Classic,TArray<uint8>& Data)
{
    auto& Files=IFileManager::Get();
    Data.Reset();
    if (!Files.FileExists(*Path)) return ERead::Missing;
    TUniquePtr<FArchive> In(Files.CreateFileReader(*Path,FILEREAD_Silent));
    if (!In || In->TotalSize()<0 || In->TotalSize()>MaxBytes) return ERead::Unreadable;
    Data.SetNumUninitialized(int32(In->TotalSize()));
    if (Data.Num()>0) In->Serialize(Data.GetData(),Data.Num());
    if (!In->Close() || In->IsError()) return ERead::Unreadable;
    if (Data.Num()<8) return ERead::Broken;
    FMemoryReader Ar(Data,true);
    uint32 Tag=0;
    uint16 Revision=0,Profile=0;
    Ar<<Tag<<Revision<<Profile;
    if (Tag!=Magic) return ERead::Broken;
    if ((Revision!=1 && Revision!=Version) || Profile!=uint16(Classic)) return ERead::Incompatible;
    if (Data.Num()<12) return ERead::Broken;
    const int32 Size=Data.Num()-4;
    uint32 Checksum=0;
    Ar.Seek(Size);
    Ar<<Checksum;
    return !Ar.IsError() && Checksum==FCrc::MemCrc32(Data.GetData(),Size) ? ERead::Ready : ERead::Broken;
}

bool Write(const FString& Path,bool Classic,const TArray<uint8>& Data)
{
    auto& Files=IFileManager::Get();
    const FString Temp=Path+TEXT(".tmp");
    TArray<uint8> Verify;
    return FFileHelper::SaveArrayToFile(Data,*Temp) &&
        Read(Temp,Classic,Verify)==ERead::Ready && Verify==Data &&
        Files.Move(*Path,*Temp,true,false,false,true);
}
}

// Decode into a detached copy. Only the fields explicitly streamed below
// belong to a profile. No animation, route, target object or timer is saved.
struct FCalfMemory::FKnowledge
{
    double Bond,Grain,Now;
    FCalfPerception Perception;
    int32 GoalTown=INDEX_NONE;
    uint8 GoalKind=0;
    double GoalSeconds=0.;
    double Bias[int32(ECalfAct::Count)];
    FCalfLessons Lessons;
    FCalfExperience Experience;

    explicit FKnowledge(const FEdenCalf& C)
        : Bond(C.Bond),Grain(C.Grain),Now(C.Time),Perception(C.Perception),
          GoalTown(C.Experiment.WantedTown),GoalKind(uint8(C.Experiment.Wanted)),
          GoalSeconds(FMath::Clamp(C.Experiment.WantedUntil-C.Time,0.,180.)),
          Lessons(C.Lessons),Experience(C.Experience)
    {
        FMemory::Memcpy(Bias,C.Mind.Bias,sizeof(Bias));
    }

    bool Stream(FArchive& Ar,uint16 Revision)
    {
        auto Within=[](double X,double Limit){ return FMath::IsFinite(X) && FMath::Abs(X)<=Limit; };
        Ar<<Bond<<Grain;
        if (!Within(Bond,1.) || !Within(Grain,1.)) return false;
        for (double& Value:Bias)
        {
            Ar<<Value;
            if (!Within(Value,.6)) return false;
        }
        for (FCalfLesson* L:{&Lessons.Food,&Lessons.Heal})
        {
            Ar<<L->Points<<L->Preference;
            // A training lesson awards three points and can overshoot by two.
            if (L->Points<0 || L->Points>FMath::CeilToInt(L->Required)+2 || !Within(L->Preference,.6)) return false;
        }
        using Recipient=FCalfLessons::ERecipient;
        uint8 Food=uint8(Lessons.FoodUse),Heal=uint8(Lessons.HealUse);
        auto& Site=Lessons.FoodSite;
        Ar<<Food<<Heal<<Lessons.FoodStore<<Site.X<<Site.Y<<Site.Z;
        if (Food>uint8(Recipient::Ground) ||
            (Heal!=uint8(Recipient::None) && Heal!=uint8(Recipient::Self) && Heal!=uint8(Recipient::Person)) ||
            Lessons.FoodStore<INDEX_NONE || Lessons.FoodStore>255 ||
            (Food==uint8(Recipient::Store))!=(Lessons.FoodStore>=0) ||
            !Within(Site.X,1.e6) || !Within(Site.Y,1.e6) || !Within(Site.Z,1.e6)) return false;
        Lessons.FoodUse=Recipient(Food);
        Lessons.HealUse=Recipient(Heal);
        for (int32 I=0;I<(Revision==1 ? 4 : 5);++I)
        for (auto& H:Experience.Habits[I])
        {
            Ar<<H.Attempts<<H.Successes<<H.Rewards<<H.Scolds<<H.Examples;
            for (int32 N:{H.Attempts,H.Successes,H.Rewards,H.Scolds,H.Examples})
                if (N<0 || N>1000000) return false;
            if (H.Successes>H.Attempts || (Revision==1 && H.Rewards+H.Scolds>H.Attempts)) return false;
        }
        int32 Count=Experience.Samples.Num();
        Ar<<Count;
        if (Ar.IsError() || Count<0 || Count>FCalfExperience::Capacity) return false;
        if (Ar.IsLoading()) Experience.Samples.SetNum(Count);
        for (auto& S:Experience.Samples)
        {
            Ar<<S.Features<<S.Action<<S.Value;
            if (S.Features<0 || S.Features>(Revision==1 ? 1023 : CalfFeature::All) || S.Action<0 || S.Action>=5 ||
                (S.Value!=-1 && S.Value!=1)) return false;
        }
        if (Revision==1)
        {
            for (const auto& Row:Experience.Samples) Experience.Model.Import(Row.Features,Row.Action,Row.Value);
        }
        else
        {
            Ar<<Experience.Temper<<GoalTown<<GoalKind<<GoalSeconds;
            if (!Within(Experience.Temper,1.) || GoalTown<INDEX_NONE || GoalTown>=256 ||
                (GoalKind!=0 && GoalKind!=uint8(ECalfObject::Wood) && GoalKind!=uint8(ECalfObject::Food)) ||
                !Within(GoalSeconds,180.) || GoalSeconds<0.) return false;
            if (!Experience.Model.Stream(Ar) || !Perception.Stream(Ar,Now) || !Lessons.StreamExtra(Ar,Now)) return false;
        }
        return !Ar.IsError();
    }

    bool Encode(TArray<uint8>& Data)
    {
        Data.Reset();
        FMemoryWriter Ar(Data,true);
        uint32 Tag=CalfMemoryFile::Magic;
        uint16 Revision=CalfMemoryFile::Version,Profile=uint16(Lessons.Classic);
        Ar<<Tag<<Revision<<Profile;
        if (!Stream(Ar,Revision)) return false;
        uint32 Checksum=FCrc::MemCrc32(Data.GetData(),Data.Num());
        Ar<<Checksum;
        return !Ar.IsError() && Data.Num()<=CalfMemoryFile::MaxBytes;
    }

    bool Restore(FEdenCalf& C,const TArray<uint8>& Data)
    {
        FMemoryReader Ar(Data,true);
        Ar.Seek(4);
        uint16 Revision=0,Profile=0;
        Ar<<Revision<<Profile;
        if (!Stream(Ar,Revision) || Ar.Tell()!=Data.Num()-4) return false;
        C.Bond=Bond;
        C.Grain=Grain;
        FMemory::Memcpy(C.Mind.Bias,Bias,sizeof(Bias));
        C.Lessons=Lessons;
        C.Perception=MoveTemp(Perception);
        // Only a goal survives. Fresh perception and a fresh path are required.
        C.Experiment.Wanted=ECalfObject(GoalKind);
        C.Experiment.WantedTown=GoalTown;
        C.Experiment.WantedUntil=C.Time+GoalSeconds;
        if (Revision==1) UE_LOG(LogTemp,Display,TEXT("EDEN_MIGRATION read=1 write=2 observations=%d"),Experience.Samples.Num());
        C.Experience=MoveTemp(Experience);
        return true;
    }
};

bool FCalfMemory::Fail(const TCHAR* Reason)
{
    bFailed=true;
    UE_LOG(LogTemp,Warning,TEXT("EDEN_MEMORY disabled reason=%s"),Reason);
    return false;
}

bool FCalfMemory::Open(FEdenCalf& C,bool Test)
{
    using namespace CalfMemoryFile;
    *this=FCalfMemory();
    const bool Classic=C.Lessons.Classic;
    FString Root=FPaths::ProjectSavedDir()/(Test ? TEXT("MemoryQA") : TEXT("SaveGames"));
#if !UE_BUILD_SHIPPING
    if (Test && FParse::Param(FCommandLine::Get(),TEXT("EdenMigrate"))) Root/=TEXT("Migration");
    FString Slot;
    if (!Test && FParse::Value(FCommandLine::Get(),TEXT("EdenMindSlot="),Slot))
    {
        if (Slot.IsEmpty() || Slot.Len()>32) return Fail(TEXT("invalid-slot"));
        for (TCHAR Letter:Slot)
            if (!FChar::IsAlnum(Letter) && Letter!='_' && Letter!='-') return Fail(TEXT("invalid-slot"));
        Root=FPaths::ProjectSavedDir()/TEXT("MindLab")/Slot;
    }
#endif
    Path=FPaths::ConvertRelativePathToFull(Root/(Classic ? TEXT("CalfClassic.mind") : TEXT("Calf.mind")));
    const ERead State=Read(Path,Classic,Original);
    if (State==ERead::Incompatible || State==ERead::Unreadable) return Fail(TEXT("unsupported-or-inaccessible"));
    if (State==ERead::Ready && FKnowledge(C).Restore(C,Original))
    {
        Last=Original;
    }
    else
    {
        const ERead Copy=Read(Path+TEXT(".bak"),Classic,Last);
        if (Copy==ERead::Missing && State==ERead::Missing)
        {
            if (!FKnowledge(C).Encode(Last)) return Fail(TEXT("invalid-defaults"));
            UE_LOG(LogTemp,Display,TEXT("EDEN_MEMORY new test=%d classic=%d"),Test,Classic);
            return true;
        }
        if (Copy!=ERead::Ready || !FKnowledge(C).Restore(C,Last)) return Fail(TEXT("no-valid-copy"));
        bRecovered=bRepair=true;
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_MEMORY loaded test=%d classic=%d backup=%d food=%d heal=%d samples=%d"),
        Test,Classic,bRecovered,C.Lessons.Food.Points,C.Lessons.Heal.Points,C.Experience.Samples.Num());
    return true;
}

bool FCalfMemory::Save(const FEdenCalf& C)
{
    using namespace CalfMemoryFile;
    if (!Enabled()) return !bFailed;
    TArray<uint8> Next;
    if (!FKnowledge(C).Encode(Next)) return Fail(TEXT("invalid-knowledge"));
    if (!bRepair && Next==Last) return true;

    const bool Classic=C.Lessons.Classic;
    if (!IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true)) return Fail(TEXT("directory"));
    // A previous or concurrent instance may have changed the profile since
    // Open. Do not silently downgrade an unknown revision or replace its backup.
    TArray<uint8> Existing;
    const ERead State=Read(Path,Classic,Existing);
    if (State==ERead::Incompatible || State==ERead::Unreadable || Existing!=Original) return Fail(TEXT("changed-profile"));
    const FString Backup=Path+TEXT(".bak");
    const ERead Copy=Read(Backup,Classic,Existing);
    if (Copy==ERead::Incompatible || Copy==ERead::Unreadable) return Fail(TEXT("protected-backup"));
    // Never rotate an invalid primary over the copy that recovered the profile.
    // Seed a brand new profile with two good copies on its first real change.
    const auto& Previous=Original.IsEmpty() && !bRepair ? Next : Last;
    if (bRepair && Existing!=Last) return Fail(TEXT("changed-backup"));
    if (Existing!=Previous && !Write(Backup,Classic,Previous)) return Fail(TEXT("write-backup"));
    if (!Write(Path,Classic,Next)) return Fail(TEXT("write-profile"));
    Last=MoveTemp(Next);
    Original=Last;
    bRepair=false;
    UE_LOG(LogTemp,Display,TEXT("EDEN_MEMORY saved classic=%d bytes=%d samples=%d"),
        Classic,Last.Num(),C.Experience.Samples.Num());
    return true;
}
