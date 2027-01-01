#include "CalfExperience.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"

int32 FCalfExperience::Family(ECalfObject Kind)
{
    if (Kind==ECalfObject::Rock) return 0;
    if (Kind==ECalfObject::Food) return 2;
    if (Kind==ECalfObject::Wood) return 3;
    return Kind==ECalfObject::Person ? 4 : 1;
}

int32 FCalfExperience::Features(ECalfObject Kind,double Radius,const FVector& Point,
    const FEdenCalf& C,const FVillageSimulation& S)
{
    int32 Result=Kind==ECalfObject::Person ? CalfFeature::Person : 1<<Family(Kind);
    if (Kind==ECalfObject::Teddy) Result|=16;
    if (Radius>=60.) Result|=32;
    for (const auto& P:C.Perception.People)
        if (P.Known() && P.Available && FVector::DistSquared2D(P.Point,Point)<1000.*1000.)
        { Result|=64; break; }
    for (const auto& Town:C.Perception.Stores)
    {
        if (!Town.Known()) continue;
        if (FVector::Dist2D(Town.Point,Point)<2350.) Result|=128;
        if ((Kind==ECalfObject::Food && Town.FoodNeed>0.) ||
            (Kind==ECalfObject::Wood && Town.WoodNeed>0.)) Result|=512;
    }
    if (C.Hunger>=C.HungerThreshold) Result|=256;
    return Result;
}

const FCalfHabit& FCalfExperience::Habit(ECalfObject Kind,ECalfUse Use) const
{
    return Habits[Family(Kind)][int32(Use)];
}

double FCalfExperience::Opinion(ECalfObject Kind,ECalfUse Use,int32 Context,const FCalfCredit& Cause) const
{
    return Model.Predict(Use,Context,Cause.Known,Cause.Drive).Score;
}

double FCalfExperience::Interest(ECalfObject Kind,ECalfUse Use,int32 Context,const FCalfCredit& Cause) const
{
    const auto& H=Habit(Kind,Use);
    const double Novelty=.47/FMath::Sqrt(1.+H.Attempts);
    const double Failure=double(H.Attempts-H.Successes)/(1.+H.Attempts);
    const double Imitation=FMath::Min(.8,.55*H.Examples/(1.+H.Attempts));
    return Novelty+Imitation-.55*Failure+1.5*Opinion(Kind,Use,Context,Cause);
}

void FCalfExperience::Demonstrate(ECalfObject Kind,ECalfUse Use)
{
    if (Model.Frozen) return;
    auto& H=Habits[Family(Kind)][int32(Use)];
    if (H.Examples<1000000) ++H.Examples;
}

void FCalfExperience::Record(ECalfObject Kind,ECalfUse Use,int32 Context,bool Success,double Now)
{
    if (!Plan.Id || Plan.Use!=Use || Plan.Kind!=Kind)
        Decide(Kind,Use,Context,INDEX_NONE,FVector::ZeroVector,Now,{},1.);
    if (Use==ECalfUse::Pick) Plan.Context=Context;
    Confirm(Now,Success);
    if (!Model.Frozen)
    {
        auto& H=Habits[Family(Kind)][int32(Use)];
        if (H.Attempts==1000000)
        {
            H.Attempts/=2; H.Successes/=2; H.Rewards/=2; H.Scolds/=2;
        }
        ++H.Attempts;
        H.Successes+=Success;
    }
    if (!Success) { Forget(); return; }
    LastObject=Outcome;
    LastAt=Now;
    LastUse=Use;
    LastKind=Kind;
    LastContext=Outcome.Context;
    RateUntil=Now+(Use==ECalfUse::Pick ? 5. : 10.);
}

void FCalfExperience::Note(const FString& Line)
{
    if (Trace.Num()>=96) Trace.RemoveAt(0,1,EAllowShrinking::No);
    Trace.Add(Line);
    if (Tracing) UE_LOG(LogTemp,Display,TEXT("EDEN_TRACE %s"),*Line);
}

void FCalfExperience::Offer(FCalfChoice Choice)
{
    int32 I=0;
    while (I<Options.Num() && Options[I].Score>=Choice.Score) ++I;
    if (I>=10) return;
    if (Options.Num()==10) Options.Pop(EAllowShrinking::No);
    Options.Insert(Choice,I);
}

FCalfCredit FCalfExperience::Causes(const FEdenCalf& C,ECalfDrive Drive,double Need,double Cue,double Emotion)
{
    FCalfCredit Credit{Drive,FMath::Clamp(Need,0.,1.),FMath::Clamp(Cue,0.,1.),FMath::Clamp(Emotion,0.,1.)};
    Credit.Known=0x47ff;
    if (C.Perception.Stores.IsEmpty()) Credit.Known&=~(128|512);
    return Credit;
}

double FCalfExperience::Drive(const FCalfCredit& Credit) const
{
    return Model.Desire(Credit.Drive,Credit.Need,Credit.Cue,Credit.Emotion);
}

void FCalfExperience::Decide(ECalfObject Kind,ECalfUse Use,int32 Context,int32 Subject,FVector Point,
    double Now,FCalfCredit Credit,double Expected)
{
    const auto P=Model.Predict(Use,Context,Credit.Known,Credit.Drive);
    Plan={Model.NextDecisionId(),Kind,Use,Context,Subject,Credit,Point,Now,Expected,P.Score};
    ++Decisions;
    Selected=Options;
    Options.Reset();
    Uncertainty=1.-P.Confidence;
    Curiosity=FMath::Max(Curiosity,Uncertainty*.7);
    Note(FString::Printf(TEXT("t=%.2f id=%llu drive=%d inputs=%.2f,%.2f,%.2f kind=%d subject=%d observed=%x use=%d expect=%.3f prior=%.5f local=%.2f alternatives=%d"),
        Now,Plan.Id,int32(Credit.Drive),Credit.Need,Credit.Cue,Credit.Emotion,int32(Kind),Subject,Context,int32(Use),Expected,P.Score,P.LocalShare,Selected.Num()));
}

void FCalfExperience::Confirm(double Now,bool Success,double Relief)
{
    if (!Plan.Id) return;
    Plan.Executed=true;
    Plan.Success=Success;
    Model.Observe(Plan.Use,Plan.Context,Success,Relief);
    if (!Success) Frustration=FMath::Min(1.,Frustration+.35);
    else Joy=FMath::Max(Joy,.18+Relief*.4);
    Note(FString::Printf(TEXT("t=%.2f id=%llu executed=1 success=%d relief=%.3f"),Now,Plan.Id,Success,Relief));
    Outcome=Plan;
    Plan={};
}

void FCalfExperience::Cancel(const TCHAR* Reason)
{
    if (!Plan.Id) return;
    Note(FString::Printf(TEXT("id=%llu executed=0 reason=%s"),Plan.Id,Reason));
    Plan={};
}

void FCalfExperience::PinObject(double Now)
{
    // An announced method supersedes the pickup. An approach is not a promise.
    Pin=Announced() ? Plan : (Ready(Now) && LastObject.Use==LastUse ? LastObject : FCalfDecision{});
    InContact=Pin.Id && Pin.Use<=ECalfUse::Deliver;
    if (!InContact) return;
    LastUse=Pin.Use;
    LastKind=Pin.Kind;
    LastContext=Pin.Context;
    Note(FString::Printf(TEXT("t=%.2f pin=%llu intent=%d"),Now,Pin.Id,!Pin.Executed));
}

bool FCalfExperience::Teach(const FCalfDecision& Choice,double SignedStrength)
{
    const auto Forecast=[&](){return Model.Predict(Choice.Use,Choice.Context,Choice.Credit.Known,Choice.Credit.Drive).Score;};
    Before=Forecast();
    if (!Model.Assess(Choice.Id,Choice.Use,Choice.Context,SignedStrength,Choice.Credit)) return false;
    After=Forecast();
    LastLesson=SignedStrength;
    Note(FString::Printf(TEXT("lesson=%llu use=%d executed=%d strength=%.4f before=%.6f after=%.6f"),
        Choice.Id,int32(Choice.Use),Choice.Executed,SignedStrength,Before,After));
    return true;
}

bool FCalfExperience::Assess(bool Reward,double Strength)
{
    if (!InContact || LastUse==ECalfUse::Count) return false;
    const FCalfDecision Choice=Pin.Id ? Pin : Outcome;
    if (!Teach(Choice,Reward ? Strength : -Strength)) return false;
    auto& H=Habits[Family(LastKind)][int32(LastUse)];
    int32& N=Reward ? H.Rewards : H.Scolds;
    N=FMath::Min(N+1,1000000);
    if (Samples.Num()>=Capacity) Samples.RemoveAt(0);
    Samples.Add(FCalfExample{LastContext,int32(LastUse),Reward ? 1 : -1});
    Forget();
    return true;
}

void FCalfExperience::React(double SignedStrength,bool Durable)
{
    if (SignedStrength>0.) { Joy=SignedStrength; Attachment=1.; Fear*=.45; }
    else { Fear=-SignedStrength; Joy*=.2; Frustration=FMath::Max(Frustration,Fear*.55); }
    if (Durable && !Model.Frozen) Temper=FMath::Clamp(Temper*.94+.06*SignedStrength,-1.,1.);
}

void FCalfExperience::TickEmotion(double Dt)
{
    Joy*=FMath::Exp(-Dt/5.);
    Attachment*=FMath::Exp(-Dt/16.);
    Fear*=FMath::Exp(-Dt/6.);
    Frustration*=FMath::Exp(-Dt/9.);
    Curiosity*=FMath::Exp(-Dt/3.);
    Uncertainty*=FMath::Exp(-Dt/3.);
    if (!Model.Frozen) Temper*=FMath::Exp(-Dt/480.);
}

FString FCalfExperience::Describe() const
{
    const auto& D=Pin.Id ? Pin : Plan.Id ? Plan : Outcome;
    const auto P=Model.Predict(D.Use,D.Context,D.Credit.Known,D.Credit.Drive);
    return FString::Printf(TEXT("id=%llu d=%d (%.2f %.2f %.2f) use=%d ctx=%x own=%d/%d/%d result=%d/%d | tree=%x n=%d local=%.2f p=%.3f | last %.3f -> %.3f"),
        D.Id,int32(D.Credit.Drive),D.Credit.Need,D.Credit.Cue,D.Credit.Emotion,int32(D.Use),D.Context,
        int32(D.Credit.Goal),int32(D.Credit.Object),int32(D.Credit.Method),D.Executed,D.Success,P.SplitMask,P.Examples,P.LocalShare,P.Score,Before,After);
}

int32 FCalfExperience::Total() const
{
    int32 Count=0;
    for (const auto& Group:Habits)
        for (const auto& H:Group) Count+=H.Rewards+H.Scolds;
    return Count;
}

FString FCalfExperience::Label() const
{
    const bool Pending=!InContact && Announced();
    const auto Use=Pending ? Plan.Use : LastUse;
    const auto Kind=Pending ? Plan.Kind : LastKind;
    const TCHAR* Verb=Use==ECalfUse::Pick ? TEXT("Podniesienie") : Use==ECalfUse::Place ? TEXT("Odłożenie") :
        Use==ECalfUse::Toss ? TEXT("Rzut") : Use==ECalfUse::Bring ? TEXT("Przyniesienie") : TEXT("Dostawa");
    const TCHAR* Item=Kind==ECalfObject::Person ? TEXT("mieszkańca") : Kind==ECalfObject::Food ? TEXT("zboża") : Kind==ECalfObject::Wood ? TEXT("drewna") :
        Kind==ECalfObject::Rock ? TEXT("kamienia") : Kind==ECalfObject::Die ? TEXT("kostki") : TEXT("misia");
    return FString::Printf(TEXT("%s%s %s"),Pending || (InContact && Pin.Id && !Pin.Executed) ? TEXT("Zamiar · ") : TEXT(""),Verb,Item);
}
