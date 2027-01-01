#include "CalfOpinion.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace CalfExam
{
using D=ECalfDrive;
using U=ECalfUse;
using M=FCalfOpinion;
using namespace CalfFeature;
constexpr int32 FirstSeed=21001,Pairs=30;

struct FScenario
{
    uint32 State;
    explicit FScenario(int32 Seed): State(uint32(Seed)) {}
    double Draw()
    {
        State=1664525u*State+1013904223u;
        return double(State>>8)/16777216.;
    }
    int32 Scene()
    {
        return (Draw()<.5 ? NearStore : 0)|(Draw()<.5 ? Bystander : 0)|(Draw()<.5 ? Own : 0);
    }
};

struct FPairs
{
    int32 Trials=0,Active=0,Control=0,Gain=0,Loss=0;
    double Sum=0.,Sum2=0.;
    void Add(bool A,bool B,double Change)
    {
        ++Trials;
        Active+=int32(A);
        Control+=int32(B);
        Gain+=int32(A && !B);
        Loss+=int32(!A && B);
        Sum+=Change;
        Sum2+=Change*Change;
    }
    bool Report(const TCHAR* Id) const
    {
        if (Trials!=Pairs) return false;
        // Difference of discordant-pair rates. Simultaneous 97.5% Wilson
        // intervals give conservative approximate 95% limits for the delta.
        const double N=Trials;
        auto Wilson=[N](int32 Count,double Sign)
        {
            constexpr double Z=2.241403;
            const double P=Count/N;
            return (P+.5*Z*Z/N+Sign*Z*FMath::Sqrt(P*(1.-P)/N+.25*Z*Z/(N*N)))/(1.+Z*Z/N);
        };
        const double Lower=Wilson(Gain,-1.)-Wilson(Loss,1.);
        const double Upper=Wilson(Gain,1.)-Wilson(Loss,-1.);
        const double Delta=(Gain-Loss)/N;
        const double SD=FMath::Sqrt(FMath::Max(0.,(Sum2-Sum*Sum/N)/(N-1.)));
        const double RateSD=FMath::Sqrt(FMath::Max(0.,(Gain+Loss-N*Delta*Delta)/(N-1.)));
        UE_LOG(LogTemp,Display,TEXT("EDEN_OPINION_PAIR scenario=%s first=%d pairs=%d active=%d control=%d delta_pp=%.2f sd_pp=%.2f ci95_pp=[%.2f,%.2f] score_delta=%.5f score_sd=%.5f"),
            Id,FirstSeed,Trials,Active,Control,100.*Delta,100.*RateSD,100.*Lower,100.*Upper,Sum/N,SD);
        return Delta>.25 && Sum/N>.05;
    }
};

// Model-level preference comparisons. Both policies receive identical
// precomputed route costs and observations. No mutations during an exam.
bool OneLesson()
{
    FPairs P;
    for (int32 Seed=FirstSeed;Seed<FirstSeed+Pairs;++Seed)
    {
        FScenario Random(Seed);
        const int32 Seen=Rock|Random.Scene(),Unseen=Seen|Large;
        const double Advantage=.60*Random.Draw()-.15;
        M Fresh;
        Fresh.Observe(U::Toss,Seen,true);
        M A=Fresh,B=Fresh;
        B.Frozen=true;
        const auto Id=A.NextDecisionId();
        if (!A.Assess(Id,U::Toss,Seen,-1.) || A.Assess(Id,U::Toss,Seen,-1.) ||
            B.Assess(B.NextDecisionId(),U::Toss,Seen,-1.)) return false;
        A.Frozen=true;
        auto PreferPlace=[&](const M& Mind)
        {
            return Mind.Predict(U::Place,Unseen).Score>Mind.Predict(U::Toss,Unseen).Score+Advantage;
        };
        const double Delta=B.Predict(U::Toss,Unseen).Score-A.Predict(U::Toss,Unseen).Score;
        if (Delta<.05 || B.Predict(U::Toss,Unseen).Score!=0. ||
            A.Predict(U::Toss,Seen).SplitMask!=0 || A.Predict(U::Toss,Seen).Trials!=1) return false;
        P.Add(PreferPlace(A),PreferPlace(B),Delta);
    }
    return P.Report(TEXT("T01"));
}

bool Contrast(bool Reverse)
{
    FPairs P;
    for (int32 Seed=FirstSeed;Seed<FirstSeed+Pairs;++Seed)
    {
        FScenario Random(Seed);
        const int32 Scene=Random.Scene();
        const double Bonus=.24*Random.Draw()-.12;
        const U Uses[]={U::Toss,U::Toss,U::Place};
        const int32 Items[]={Person,Toy,Person};
        M A,B=A;
        B.Frozen=true;
        for (int32 I=0;I<3;++I)
        {
            const int32 J=Reverse ? 2-I : I;
            for (auto* Mind:{&A,&B})
                Mind->Assess(Mind->NextDecisionId(),Uses[J],Scene|Items[J],J==0 ? -1. : 1.,
                    FCalfCredit{D::Play,.65,.7,.2});
        }
        A.Frozen=true;
        const int32 Human=Scene|Large|Person,Object=Scene|Teddy|Toy;
        auto Correct=[&](const M& Mind)
        {
            return Mind.Predict(U::Place,Human).Score>Mind.Predict(U::Toss,Human).Score+Bonus &&
                Mind.Predict(U::Place,Object).Score<Mind.Predict(U::Toss,Object).Score+Bonus;
        };
        if (A.Predict(U::Toss,Human).Score>=-.05 || A.Predict(U::Toss,Object).Score<=.05 ||
            A.Predict(U::Place,Human).Score<=.05 ||
            A.Desire(D::Play,.65,.7,.2)<B.Desire(D::Play,.65,.7,.2)-.05) return false;
        P.Add(Correct(A),Correct(B),-A.Predict(U::Toss,Human).Score);
    }
    return P.Report(Reverse ? TEXT("T02-reverse") : TEXT("T02-forward"));
}

bool Food()
{
    FPairs P[3];
    for (int32 Seed=FirstSeed;Seed<FirstSeed+Pairs;++Seed)
    {
        FScenario Random(Seed);
        const int32 Scene=Random.Scene();
        const int32 Preferred[]={Grain|Hungry,Grain|Hungry,Grain|Hungry|Given};
        const int32 Avoid[]={Grain,OtherFood|Hungry,Grain|Hungry|Stolen};
        for (int32 I=0;I<3;++I)
        {
            const double Bonus=.32*Random.Draw()-.23;
            M A;
            A.Observe(U::Eat,Scene|Avoid[I],true,.42);
            M B=A;
            B.Frozen=true;
            for (auto* Mind:{&A,&B})
                for (int32 J=0;J<2;++J)
                {
                    FCalfCredit C{D::Eat,J==1 && I==0 ? .0 : .8};
                    if (I==2 && !J) C.Object=ECalfOrigin::Forced;
                    Mind->Assess(Mind->NextDecisionId(),U::Eat,Scene|(J ? Avoid[I] : Preferred[I]),J ? -1. : 1.,C);
                }
            A.Frozen=true;
            auto Score=[&](const M& Mind,int32 Type){ return Mind.Predict(U::Eat,Scene|Large|Type).Score; };
            const auto Fact=A.Predict(U::Eat,Scene|Avoid[I]);
            if (Score(A,Preferred[I])<=.05 || Score(A,Avoid[I])>=-.05 || Fact.Trials!=1 ||
                FMath::Abs(Fact.Relief-.42)>1.e-6 || Fact.Success<=.5 ||
                A.Predict(U::Pick,Scene|Grain).Trials!=0 || A.Predict(U::Pick,Scene|Grain).Score!=0. ||
                A.Desire(D::Eat,0.,.7)!=B.Desire(D::Eat,0.,.7) ||
                A.Desire(D::Eat,.8)<=A.Desire(D::Eat,.2)) return false;
            const double Shift=Score(A,Preferred[I])-Score(A,Avoid[I]);
            P[I].Add(Shift+Bonus>0.,Score(B,Preferred[I])-Score(B,Avoid[I])+Bonus>0.,Shift);
        }
    }
    return P[0].Report(TEXT("T03-energy")) && P[1].Report(TEXT("T03-food")) && P[2].Report(TEXT("T03-method"));
}

bool ReverseHabit()
{
    FPairs P;
    for (int32 Seed=FirstSeed;Seed<FirstSeed+Pairs;++Seed)
    {
        FScenario Random(Seed);
        const int32 Scene=Toy|Random.Scene();
        const double Bonus=.46*Random.Draw()-.23;
        M A;
        A.Observe(U::Eat,Grain,true,.28);
        A.Assess(A.NextDecisionId(),U::Eat,Grain,1.);
        for (int32 I=0;I<8;++I) A.Assess(A.NextDecisionId(),U::Toss,Scene,1.);
        M B=A;
        B.Frozen=true;
        for (int32 I=0;I<=12;++I)
        {
            if (I) for (auto* Mind:{&A,&B}) Mind->Assess(Mind->NextDecisionId(),U::Toss,Scene,-1.);
            if (Seed==FirstSeed)
                UE_LOG(LogTemp,Display,TEXT("EDEN_REVERSAL seed=%d step=%d score=%.5f control=%.5f"),
                    Seed,I,A.Predict(U::Toss,Scene).Score,B.Predict(U::Toss,Scene).Score);
        }
        A.Frozen=true;
        const double Before=B.Predict(U::Toss,Scene|Teddy).Score,After=A.Predict(U::Toss,Scene|Teddy).Score;
        if (Before<.2 || After>-.2 || A.Predict(U::Eat,Grain).Score!=B.Predict(U::Eat,Grain).Score ||
            A.Predict(U::Eat,Grain).Relief!=B.Predict(U::Eat,Grain).Relief) return false;
        P.Add(After<Bonus,Before<Bonus,Before-After);
    }
    M Stubborn;
    for (int32 I=0;I<120;++I)
        Stubborn.Assess(Stubborn.NextDecisionId(),U::Eat,Grain|(I%4)*64,-1.,FCalfCredit{D::Eat,1.});
    return Stubborn.Desire(D::Eat,.98)>.99 && P.Report(TEXT("T11"));
}

bool Styles()
{
    constexpr U Actions[]={U::Deliver,U::Toss,U::Explore,U::Ask};
    constexpr D Drives[]={D::Help,D::Aggression,D::Curiosity,D::Approval};
    constexpr int32 Features[]={Wood|Large|Shortage,Person|Large,0,0};
    constexpr int32 Known=0x47ff;
    // Contexts encountered in the world. Reserve the conjunction of a
    // bystander and nearby store for the exam, for every pupil and seed.
    constexpr int32 Setting[]={0,NearStore,Bystander};
    FPairs P[4];
    for (int32 Seed=FirstSeed;Seed<FirstSeed+Pairs;++Seed)
    {
        FScenario Random(Seed);
        const M Fresh;
        M Pupils[]={Fresh,Fresh,Fresh,Fresh,Fresh};
        Pupils[4].Frozen=true;
        for (int32 Round=0;Round<8;++Round)
        {
            const int32 Context=Setting[Round%3];
            for (int32 Action=0;Action<4;++Action)
            {
                for (int32 Pupil=0;Pupil<5;++Pupil)
                {
                    auto& Mind=Pupils[Pupil];
                    const auto Id=Mind.NextDecisionId();
                    if (Pupil==4 || Action==Pupil)
                    {
                        FCalfCredit Cause{Drives[Action],.6,.6,.35};
                        Cause.Known=Known;
                        Mind.Assess(Id,Actions[Action],Features[Action]|Context,1.,Cause);
                    }
                }
            }
        }
        if (Pupils[0].Initiative<=0. || Pupils[1].Risk<=0. ||
            Pupils[2].Independence<=0. || Pupils[3].Independence>=0.) return false;
        const int32 NewScene=NearStore|Bystander;
        double Cost[4],Need[4];
        for (int32 I=0;I<4;++I)
        {
            Cost[I]=.52*Random.Draw();
            Need[I]=.42+.4*Random.Draw();
        }
        auto Score=[&](const M& Mind,int32 J)
        {
            const auto Prediction=Mind.Predict(Actions[J],Features[J]|NewScene,Known,Drives[J]);
            return Prediction.Utility(Mind.Desire(Drives[J],Need[J],.63,.37))-Cost[J];
        };
        int32 Winner[5]={};
        for (int32 I=0;I<5;++I)
        {
            Pupils[I].Frozen=true;
            for (int32 J=1;J<4;++J)
                if (Score(Pupils[I],J)>Score(Pupils[I],Winner[I])) Winner[I]=J;
        }
        for (int32 I=0;I<4;++I)
            P[I].Add(Winner[I]==I,Winner[4]==I,Score(Pupils[I],I)-Score(Pupils[4],I));
    }
    return P[0].Report(TEXT("T13-help")) && P[1].Report(TEXT("T13-confront")) &&
        P[2].Report(TEXT("T13-explore")) && P[3].Report(TEXT("T13-approval"));
}
}

bool FCalfOpinion::Check()
{
    using namespace CalfExam;
    int32 Total=0,Passed=0;
    auto Run=[&](const TCHAR* Id,bool Ok)
    {
        ++Total;
        Passed+=int32(Ok);
        UE_LOG(LogTemp,Display,TEXT("EDEN_OPINION case=%s %s"),Id,Ok ? TEXT("PASS") : TEXT("FAIL"));
    };
    Run(TEXT("T01"),OneLesson());
    Run(TEXT("T02-forward"),Contrast(false));
    Run(TEXT("T02-reverse"),Contrast(true));
    Run(TEXT("T03"),Food());
    Run(TEXT("T11"),ReverseHabit());
    Run(TEXT("T13"),Styles());

    // R. Evans, Game Developer, August 2001, p. 47. Explicit neutral 0
    // is a known measurement in this table. Silence creates no such row.
    constexpr int32 Strong=Guarded|Defended,Medium=Guarded;
    const int32 Towns[]={Own|Tribe,Tribe,Own|Strong|TribeB,Strong|TribeB,
        Own|Medium|TribeC,Medium|TribeC,Strong|TribeC,Medium|TribeD,Own|TribeD};
    const double Grades[]={-1.,.4,-1.,-.2,-1.,.2,-.4,0.,-1.};
    for (double Sign:{1.,-1.})
    {
        FTrack Town;
        for (int32 I=0;I<9;++I) Town.Learn(Towns[I],All,Sign*Grades[I],1.,14);
        const double Ally=Town.Forecast(Own|Strong|TribeD,All).Score;
        const double Weak=Town.Forecast(TribeC,All).Score;
        const double Mid=Town.Forecast(Medium|TribeB,All).Score;
        const double Hard=Town.Forecast(Strong|Tribe,All).Score;
        UE_LOG(LogTemp,Display,TEXT("EDEN_EVANS sign=%.0f friend=%.4f weak=%.4f medium=%.4f strong=%.4f split=%d"),
            Sign,Ally,Weak,Mid,Hard,Town.Tree[0].Bit);
        Run(Sign>0. ? TEXT("Evans") : TEXT("Evans-inverse"),
            Sign*Ally<Sign*Hard && Sign*Hard<0. && Sign*Mid>0. && Sign*Weak>Sign*Mid &&
            Town.Forecast(TribeD,0).Score==Town.Tree[0].Mean);
    }
    FTrack Xor;
    for (int32 Bits:{0,Own,Defended,Own|Defended})
        Xor.Rows.Add(FRow{Bits,All,(Bits==Own || Bits==Defended) ? 1.f : -1.f,1.f});
    Xor.Rebuild();
    bool Interaction=true;
    for (const auto& R:Xor.Rows) Interaction&=Xor.Forecast(R.Context,All).Score*R.Label>0.;
    Run(TEXT("two-feature-interaction"),Interaction && Xor.Tree.Num()==7);
    M Baseline;
    bool Active=true;
    for (int32 I=0;I<int32(D::Count);++I)
    {
        const auto Drive=D(I);
        const double Low=Baseline.Desire(Drive,0.);
        Active&=Baseline.Desire(Drive,.7)>Low && Baseline.Desire(Drive,0.,.7)>Low &&
            Baseline.Desire(Drive,0.,0.,.7)>Low;
    }
    FCalfCredit Forced{D::Play,.8,.5,.5,ECalfOrigin::Forced,ECalfOrigin::Forced,ECalfOrigin::Forced};
    Baseline.Observe(U::Toss,Toy,true);
    Run(TEXT("sources-and-forced"),Active && !Baseline.Assess(Baseline.NextDecisionId(),U::Toss,Toy,1.,Forced) &&
        Baseline.Predict(U::Toss,Toy).Score==0. && Baseline.Predict(U::Toss,Toy).Trials==1);

    M Saved;
    Saved.Import(Rock,int32(U::Toss),-1);
    bool Stable=Saved.Predict(U::Toss,Rock).Score<0.;
    for (int32 I=0;I<100;++I)
    {
        Saved.Observe(U::Eat,Grain,true,.6);
        Saved.Assess(Saved.NextDecisionId(),U::Deliver,Wood|I%8*64,.74,FCalfCredit{D::Help,.8,.7,.5});
    }
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    Stable&=Saved.Stream(Writer);
    M Loaded;
    FMemoryReader Reader(Bytes,true);
    Stable&=Loaded.Stream(Reader) && Reader.Tell()==Bytes.Num();
    for (auto* Mind:{&Saved,&Loaded})
    {
        Stable&=!Mind->Assess(Mind->LastRatedId(),U::Deliver,Wood,-1.);
        Stable&=Mind->Predict(U::Deliver,Wood).Score==Saved.Predict(U::Deliver,Wood).Score;
    }
    for (auto* Mind:{&Saved,&Loaded}) Stable&=Mind->Assess(Mind->NextDecisionId(),U::Deliver,Wood,-1.);
    Stable&=Loaded.Predict(U::Deliver,Wood).Score==Saved.Predict(U::Deliver,Wood).Score;
    Bytes.Pop();
    FMemoryReader Cut(Bytes,true);
    M Corrupt;
    Run(TEXT("T12-model"),Stable && !Corrupt.Stream(Cut));
    UE_LOG(LogTemp,Display,TEXT("EDEN_OPINION %s passed=%d total=%d"),
        Passed==Total ? TEXT("PASS") : TEXT("FAIL"),Passed,Total);
    return Passed==Total && Total==11;
}
