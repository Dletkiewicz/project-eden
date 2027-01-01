#include "CalfMentor.h"

namespace CalfTeaching
{
constexpr int32 Limit=1000000;
using B=ECalfBenefit;
using M=ECalfMeans;

bool Healing(B Benefit) { return Benefit==B::Creature || Benefit==B::Villager; }
bool Possible(M Method,B Benefit)
{
    if (Healing(Benefit)) return Method==M::Healing;
    return Method!=M::Healing && (Benefit!=B::StoredWood || Method==M::Carry);
}
}

bool FCalfMentor::Watch(uint64 Id,ECalfTeacher Who,ECalfMeans Method,const FCalfWitness& Before,
    const FCalfWitness& After,bool Attentive)
{
    using namespace CalfTeaching;
    if (Who>=ECalfTeacher::Count || Method>=M::Count || !Id || Id<=LastEvent[int32(Who)]) return false;
    LastEvent[int32(Who)]=Id;
    if (Frozen) return false;
    auto& Skill=Methods[int32(Method)];
    Skill.Recognized=FMath::Min(Limit,Skill.Recognized+1);
    // A single cast can affect both the observer and a bystander. Divide
    // evidence among visible changes, never infer an invisible recipient.
    int32 Matches=0;
    auto Changed=[&](int32 I)
    {
        const auto& A=Before.Facts[I];
        const auto& Z=After.Facts[I];
        return Possible(Method,B(I)) && A.Subject==Z.Subject && A.Value>=0. && Z.Value>A.Value+1.e-6;
    };
    for (int32 I=0;I<int32(B::Count);++I) if (Changed(I)) ++Matches;
    if (!Matches) return true; // Recognized the motion, not its purpose.
    const double Weight=(Attentive ? 1. : .45)/Matches;
    for (int32 I=0;I<int32(B::Count);++I)
    {
        if (!Changed(I)) continue;
        auto& V=Views[I];
        if (Who==ECalfTeacher::Worker)
        {
            if (Method==M::Carry) V.Workers=FMath::Min(4.,V.Workers+Weight);
            continue;
        }
        // "Help someone in need" versus "show or play with this ability".
        // Need is the deficit visible BEFORE the change. A full store gives
        // no evidence for helping, even if the player performed the same move.
        const double Help=FMath::Sqrt(Before.Facts[I].Need);
        V.Help=.84*V.Help+Weight*Help;
        V.Display=.84*V.Display+Weight*(1.-Help);
        auto& Observed=Method==M::Carry ? V.Carried : V.Cast;
        Observed=FMath::Min(8.,Observed+Weight);
    }
    return true;
}

void FCalfMentor::Practice(ECalfMeans Method,bool Success)
{
    if (Frozen || Method>=ECalfMeans::Count) return;
    auto& S=Methods[int32(Method)];
    if (S.Attempts==CalfTeaching::Limit) { S.Attempts/=2; S.Effective/=2; }
    ++S.Attempts;
    if (Success) ++S.Effective;
}

void FCalfMentor::Rate(ECalfBenefit Benefit,bool Reward,double Strength)
{
    if (Frozen || Benefit>=ECalfBenefit::Count) return;
    auto& V=Views[int32(Benefit)];
    // Approval is not evidence that the spell worked or that a carry was seen.
    V.Approval=FMath::Lerp(V.Approval,Reward ? 1. : -1.,FMath::Clamp(Strength,0.,1.)*.45);
}

void FCalfMentor::RateDelivery(bool Food,bool Reward,double Strength)
{
    Rate(Food ? ECalfBenefit::StoredFood : ECalfBenefit::StoredWood,Reward,Strength);
}

double FCalfMentor::DeliveryBias(bool Food,double Need) const
{
    using namespace CalfTeaching;
    const auto& V=Views[int32(Food ? B::StoredFood : B::StoredWood)];
    // Transfer the inferred goal across methods. Seeing a cast does not
    // teach carrying. Any visible worker may supply that smaller cue.
    const double Imitate=.13*FMath::Min(1.,V.Carried)+.08*FMath::Min(1.,V.Workers);
    const double Help=FMath::Max(0.,V.Purpose()+V.Approval*.4);
    return FMath::Sqrt(FMath::Clamp(Need,0.,1.))*FMath::Min(1.4,1.35*Help+Imitate);
}

double FCalfMentor::CastPriority(ECalfBenefit Benefit,double Need,double Affinity,bool Imitate) const
{
    using namespace CalfTeaching;
    const auto& V=Views[int32(Benefit)];
    const double Deficit=FMath::Clamp(Need,0.,1.);
    if (Healing(Benefit) && Deficit>=.88) return 4.+Deficit;
    if (Deficit<=0. && !Imitate) return 0.;
    const double Method=Methods[int32(Healing(Benefit) ? M::Healing : M::Cornucopia)].Efficacy();
    const double Context=V.Cast/(V.Cast+.7);
    const double Interest=.46+.64*Context+.30*V.Purpose()+.38*V.Approval+.15*FMath::Clamp(Affinity,-1.,1.);
    return (Imitate ? .54 : 0.)+Deficit*FMath::Max(.04,Interest)*(.7+.3*Method);
}

FString FCalfMentor::Describe() const
{
    static const TCHAR* Names[]={TEXT("grain"),TEXT("wood"),TEXT("court"),TEXT("ground"),TEXT("villager"),TEXT("self")};
    int32 Best=INDEX_NONE;
    double Evidence=0.;
    for (int32 I=0;I<int32(ECalfBenefit::Count);++I)
    {
        const auto& V=Views[I];
        const double Value=V.Help+V.Display+FMath::Abs(V.Approval);
        if (Value>Evidence) { Evidence=Value; Best=I; }
    }
    if (Best<0) return TEXT("teacher=unknown");
    const auto& V=Views[Best];
    return FString::Printf(TEXT("teacher=%s help=%.2f display=%.2f approval=%+.2f carry=%.2f cast=%.2f workers=%.2f"),
        Names[Best],V.Help,V.Display,V.Approval,V.Carried,V.Cast,V.Workers);
}

bool FCalfMentor::Stream(FArchive& Ar)
{
    for (auto& V:Views)
    {
        Ar<<V.Help<<V.Display<<V.Approval<<V.Carried<<V.Cast<<V.Workers;
        for (double Value:{V.Help,V.Display,V.Carried,V.Cast,V.Workers})
            if (!FMath::IsFinite(Value) || Value<0. || Value>8.) return false;
        if (!FMath::IsFinite(V.Approval) || FMath::Abs(V.Approval)>1. || V.Workers>4.) return false;
    }
    for (auto& S:Methods)
    {
        Ar<<S.Recognized<<S.Attempts<<S.Effective;
        if (S.Recognized<0 || S.Recognized>CalfTeaching::Limit || S.Attempts<0 ||
            S.Attempts>CalfTeaching::Limit || S.Effective<0 || S.Effective>S.Attempts) return false;
    }
    return !Ar.IsError();
}
