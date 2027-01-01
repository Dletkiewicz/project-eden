#include "CalfOpinion.h"
#include "Serialization/Archive.h"

namespace CalfRegression
{
using D=ECalfDrive;
using U=ECalfUse;
constexpr int32 Actions=int32(U::Count),Drives=int32(D::Count),TracksCount=Actions+Drives;
constexpr int32 MethodLimit=14,GoalLimit=8,MaxDepth=3;
constexpr int32 Kinds=7;

int32 FactKey(U Use,int32 Context)
{
    using namespace CalfFeature;
    const int32 Type=(Context&Person) ? 1 : (Context&Rock) ? 2 : (Context&Toy) ? 3 :
        (Context&OtherFood) ? 4 : (Context&Grain) ? 5 : (Context&Wood) ? 6 : 0;
    return int32(Use)*Kinds+Type;
}

D DefaultDrive(U Use)
{
    switch (Use)
    {
        case U::Eat: return D::Eat;
        case U::Rest: return D::Rest;
        case U::Visit: return D::Social;
        case U::Ask: return D::Approval;
        case U::Place: case U::Toss: return D::Play;
        case U::Bring: return D::Bond;
        case U::Cast: case U::Deliver: return D::Help;
        case U::Flee: return D::Safety;
        case U::Guard: return D::Defend;
        case U::Charge: return D::Aggression;
        default: return D::Curiosity;
    }
}

double Agency(ECalfOrigin Origin)
{
    return Origin==ECalfOrigin::Self ? 1. : Origin==ECalfOrigin::Suggested ? .35 : 0.;
}

// Eden tuning for the calf. Bias and three slopes are in log-odds.
struct FSlopes { double Bias,Need,Cue,Emotion; };
constexpr FSlopes Calf[]={
    {-3.1,5.6,1.3,.5}, {-3.0,5.5,.9,.4}, {-3.2,5.6,1.1,1.7}, // food, rest, safety
    {-2.2,2.4,1.6,.9}, {-2.4,2.6,.9,1.0}, {-2.1,2.5,1.5,1.3}, // curiosity, movement, play
    {-2.4,2.8,1.5,.9}, {-2.8,2.5,1.4,1.7}, {-2.3,2.6,1.1,1.2}, // bond, approval, social
    {-2.6,3.2,1.9,.8}, {-3.1,3.8,1.8,1.1}, {-3.6,2.9,1.6,1.7}  // help, defence, aggression
};
static_assert(sizeof(Calf)/sizeof(FSlopes)==Drives);
double Source(double X,int32 Index)
{
    return FMath::SmoothStep(Index==0 ? .02 : .12,Index==1 ? .85 : 1.,X);
}

struct FStats
{
    int32 Count=0;
    double Weight=0.,Sum=0.,Squares=0.;
    void Add(double W,double Y)
    {
        ++Count;
        Weight+=W;
        Sum+=W*Y;
        Squares+=W*W;
    }
    double Confidence() const
    {
        // Kish effective sample size, bounded by total evidence. An old or
        // suggested sample contributes less than one self-selected action.
        const double N=FMath::Min(Weight,Weight*Weight/FMath::Max(Squares,1.e-12));
        return N/(N+.65);
    }
    double Estimate() const { return Weight>0. ? Sum/Weight*Confidence() : 0.; }
};

// Between-group variation is exactly the decrease in weighted squared error.
double Gain(const FStats& A,const FStats& B)
{
    if (!A.Weight || !B.Weight) return 0.;
    const double Delta=A.Sum/A.Weight-B.Sum/B.Weight;
    return Delta*Delta*A.Weight*B.Weight/(A.Weight+B.Weight);
}
}

int32 FCalfOpinion::FTrack::Grow(uint32 Set,int32 Depth)
{
    using namespace CalfRegression;
    FStats Root;
    int32 Any=0,Missing=0;
    for (int32 I=0;I<Rows.Num();++I) if (Set&(1u<<I))
    {
        const auto& R=Rows[I];
        Root.Add(R.Weight,R.Label);
        Any|=R.Context;
        Missing|=R.Known&~R.Context;
    }
    const int32 Index=Tree.AddDefaulted();
    Tree[Index].Mean=Root.Estimate();
    Tree[Index].Confidence=Root.Confidence();
    Tree[Index].Support=Root.Count;
    if (Depth>=MaxDepth || Root.Count<2) return Index;

    auto Split=[&](uint32 Cases,int32 Bit,uint32* Children)
    {
        FStats S[2];
        for (int32 I=0;I<Rows.Num();++I)
        {
            const auto& R=Rows[I];
            if (!(Cases&(1u<<I)) || !(R.Known&Bit)) continue;
            const int32 Side=(R.Context&Bit)!=0;
            S[Side].Add(R.Weight,R.Label);
            Children[Side]|=1u<<I;
        }
        return Gain(S[0],S[1]);
    };
    const int32 Varying=Any&Missing;
    double Best=.012*Root.Weight;
    uint32 Groups[2]={};
    for (int32 Bit=1;Bit<=Varying;Bit<<=1)
    {
        if (!(Varying&Bit)) continue;
        uint32 Sides[2]={};
        const double Improvement=Split(Set,Bit,Sides);
        if (!Sides[0] || !Sides[1]) continue;
        double Merit=Improvement;
        // One-level lookahead admits interactions such as XOR. Only pay
        // for it when a marginal split by itself is weak or uninformative.
        if (Root.Count>=4 && Depth+1<MaxDepth && Improvement<.05*Root.Weight)
        {
            double Joint=0.;
            for (int32 Second=1;Second<=Varying;Second<<=1)
            {
                if (Second==Bit || !(Varying&Second)) continue;
                uint32 A[2]={},B[2]={};
                const double Left=Split(Sides[0],Second,A),Right=Split(Sides[1],Second,B);
                if (Left>0. && Right>0.) Joint=FMath::Max(Joint,Left+Right);
            }
            Merit+=.18*Joint;
        }
        if (Merit>Best+1.e-9)
        {
            Tree[Index].Bit=Bit;
            Best=Merit;
            Groups[0]=Sides[0];
            Groups[1]=Sides[1];
        }
    }
    if (Tree[Index].Bit)
        for (int32 Side=0;Side<2;++Side)
        {
            const int32 Child=Grow(Groups[Side],Depth+1);
            Tree[Index].Child[Side]=Child;
        }
    return Index;
}

void FCalfOpinion::FTrack::Rebuild()
{
    Tree.Reset();
    if (!Rows.IsEmpty()) Grow((1u<<Rows.Num())-1,0);
}

void FCalfOpinion::FTrack::Learn(int32 Context,int32 Known,double Value,double Credit,int32 Limit)
{
    // Forget within this model only. Evict redundant repeats ahead of rare
    // contrasting examples, but do not protect old exceptions indefinitely.
    for (auto& R:Rows) R.Weight=FMath::Max(.0001f,R.Weight*.87f);
    if (Rows.Num()>=Limit)
    {
        int32 Remove=0;
        double Lowest=2.;
        for (int32 I=0;I<Rows.Num();++I)
        {
            const auto& R=Rows[I];
            int32 Similar=0;
            for (const auto& Other:Rows)
                if (R.Context==Other.Context && R.Label*Other.Label>0.) ++Similar;
            const double Keep=R.Weight/(1.+Similar);
            if (Keep<Lowest) { Remove=I; Lowest=Keep; }
        }
        Rows.RemoveAt(Remove);
    }
    Rows.Add(FRow{Context&Known,Known,float(Value),float(Credit)});
    Rebuild();
}

bool FCalfOpinion::FTrack::Consistent(int32 Context,double Value) const
{
    int32 First=INDEX_NONE;
    bool Varied=false;
    double Same=0.,Opposite=0.;
    for (const auto& R:Rows)
    {
        if (R.Label*Value<=0.) { Opposite+=R.Weight; continue; }
        Same+=R.Weight;
        if (R.Context==Context) continue;
        if (First==INDEX_NONE) First=R.Context;
        else if (First!=R.Context) Varied=true;
    }
    return Varied && Same>1.+Opposite;
}

FCalfPrediction FCalfOpinion::FTrack::Forecast(int32 Context,int32 Known) const
{
    using namespace CalfFeature;
    FCalfPrediction Out;
    if (Tree.IsEmpty()) return Out;
    const FNode* Node=&Tree[0];
    while (Node->Bit && (Known&Node->Bit))
    {
        Out.SplitMask|=Node->Bit;
        Node=&Tree[Node->Child[(Context&Node->Bit)!=0]];
    }
    Out.Examples=Node->Support;
    CalfRegression::FStats Cases;
    constexpr int32 Kind=Rock|Toy|Grain|Wood|Person|OtherFood;
    bool SameKind=false;
    for (int32 I=Rows.Num()-1;I>=0;--I)
    {
        const auto& R=Rows[I];
        const int32 Different=(R.Context^Context)&R.Known&Known;
        if (!(Different&Kind)) SameKind=true;
        if (Rows.Num()-I>6 || (Different&Out.SplitMask)) continue;
        double Proximity=(Different&Kind) ? .035 : 1.;
        for (int32 Bits=Different&~Kind;Bits;Bits&=Bits-1) Proximity*=.55;
        Cases.Add(Proximity*R.Weight,R.Label);
    }
    // Local retrieval and the fitted tree predict the SAME label. Convex
    // interpolation, never two additive rewards. Unknowns back off to parent.
    const double Share=Node->Bit ? 0. : 3./(2.+Rows.Num());
    const double Transfer=SameKind ? 1. : .12;
    Out.LocalShare=Share;
    Out.Score=Share*Cases.Estimate()+(1.-Share)*Node->Mean*Transfer;
    Out.Confidence=Share*Cases.Confidence()+(1.-Share)*Node->Confidence*Transfer;
    return Out;
}

FCalfPrediction FCalfOpinion::Predict(ECalfUse Use,int32 Context,int32 Known,ECalfDrive Drive) const
{
    using namespace CalfRegression;
    FCalfPrediction Out;
    if (Use>=U::Count) return Out;
    Context&=Known;
    if (!Tracks.IsEmpty())
    {
        if (Drive>=D::Count) Drive=DefaultDrive(Use);
        const auto Method=Tracks[int32(Use)].Forecast(Context,Known);
        const auto Goal=Tracks[Actions+int32(Drive)].Forecast(Context,Known);
        const double Total=Method.Confidence+Goal.Confidence;
        if (Total>0.)
        {
            const double A=Method.Confidence/Total;
            Out.Score=A*Method.Score+(1.-A)*Goal.Score;
            Out.Confidence=A*Method.Confidence+(1.-A)*Goal.Confidence;
            Out.LocalShare=A*Method.LocalShare+(1.-A)*Goal.LocalShare;
            Out.SplitMask=Method.SplitMask|Goal.SplitMask;
            Out.Examples=FMath::Max(Method.Examples,Goal.Examples);
        }
    }
    const int32 Key=FactKey(Use,Context);
    for (const auto& F:Facts) if (F.Key==Key)
    {
        Out.Success=(F.Successes+1.)/(F.Trials+2.);
        Out.Relief=F.Relief;
        Out.Trials=F.Trials;
        break;
    }
    return Out;
}

void FCalfOpinion::Observe(ECalfUse Use,int32 Context,bool Success,double Relief)
{
    if (Frozen || Use>=ECalfUse::Count || !FMath::IsFinite(Relief)) return;
    const int32 Key=CalfRegression::FactKey(Use,Context);
    auto* Fact=Facts.FindByPredicate([Key](const FFact& F){ return F.Key==Key; });
    if (!Fact)
    {
        Fact=&Facts.AddDefaulted_GetRef();
        Fact->Key=Key;
    }
    if (Fact->Trials>=60000) { Fact->Trials/=2; Fact->Successes/=2; }
    ++Fact->Trials;
    if (Success)
    {
        ++Fact->Successes;
        Fact->Relief+=float((FMath::Clamp(Relief,-1.,1.)-Fact->Relief)/Fact->Successes);
    }
}

double FCalfOpinion::Desire(ECalfDrive Drive,double Need,double Cue,double Emotion) const
{
    using namespace CalfRegression;
    if (Drive>=D::Count) return 0.;
    const auto& Base=Calf[int32(Drive)];
    const auto& Delta=Learned[int32(Drive)];
    const double Z=Base.Bias+(Base.Need+Delta[0])*Source(Need,0)+
        (Base.Cue+Delta[1])*Source(Cue,1)+(Base.Emotion+Delta[2])*Source(Emotion,2);
    const double Activation=1./(1.+FMath::Exp(-Z));
    if (Drive==D::Eat || Drive==D::Rest || Drive==D::Safety)
        return FMath::Max(Activation,FMath::SmoothStep(.70,.97,Need));
    return Activation;
}

bool FCalfOpinion::Assess(uint64 DecisionId,ECalfUse Use,int32 Context,double SignedStrength,const FCalfCredit& C)
{
    using namespace CalfRegression;
    if (Frozen || DecisionId<=LastRated || DecisionId>Serial || Use>=U::Count ||
        !FMath::IsFinite(SignedStrength) || FMath::Abs(SignedStrength)<.001 ||
        !FMath::IsFinite(C.Need) || !FMath::IsFinite(C.Cue) || !FMath::IsFinite(C.Emotion)) return false;
    LastRated=DecisionId;
    const int32 Known=C.Known&CalfFeature::All;
    Context&=Known;
    const double Label=FMath::Clamp(SignedStrength,-1.,1.);
    const D Drive=C.Drive<D::Count ? C.Drive : DefaultDrive(Use);
    const double Method=Agency(C.Method),Object=Agency(C.Object),Goal=Agency(C.Goal);
    if (Goal+Method+Object<=0.) return false;
    if (Tracks.IsEmpty()) Tracks.SetNum(TracksCount);
    auto& How=Tracks[int32(Use)];
    auto& What=Tracks[Actions+int32(Drive)];
    const bool Generalize=How.Consistent(Context,Label);
    // Opposite responses to different methods with the same object are
    // evidence against updating a common drive or rejecting the object.
    bool Contrast=false;
    for (int32 J=0;J<Actions && !Contrast;++J)
    {
        if (J==int32(Use) || DefaultDrive(U(J))!=Drive) continue;
        for (const auto& R:Tracks[J].Rows)
            if (R.Label*Label<0. && !((R.Context^Context)&Known&R.Known)) { Contrast=true; break; }
    }
    // Single credit budget. Forced parts receive no credit, uncertain
    // suggestions get only a fraction of a self-selected demonstration.
    const double Sources[3]={Source(C.Need,0),Source(C.Cue,1),Source(C.Emotion,2)};
    const double Sum=Sources[0]+Sources[1]+Sources[2];
    const double DriveShare=(!Contrast && Sum>0.) ? (Generalize ? .16 : .04) : 0.;
    const double ObjectShare=Contrast ? .03 : Method>0. ? .17 : .72;
    const double MethodShare=1.-DriveShare-ObjectShare;
    if (Method>0.) How.Learn(Context,Known,Label,MethodShare*Method,MethodLimit);
    if (Object>0.) What.Learn(Context,Known,Label,ObjectShare*Object,GoalLimit);
    if (Goal>0. && DriveShare>0.)
    {
        auto& Delta=Learned[int32(Drive)];
        for (int32 I=0;I<3;++I) if (Sources[I]>0.)
            Delta[I]=float(FMath::Clamp(Delta[I]+.58*DriveShare*Goal*Label*Sources[I]/Sum,-1.2,1.2));
    }
    if (Generalize && !Contrast && Goal*Method>0.)
    {
        const double Step=.038*Label*Goal*Method;
        const bool Seeks=Drive==D::Approval || Drive==D::Bond;
        Initiative=FMath::Clamp(Initiative+Step*(Seeks ? -.45 : 1.),-1.,1.);
        Independence=FMath::Clamp(Independence+Step*(Seeks ? -1. : .55),-1.,1.);
        if (Drive==D::Aggression || Drive==D::Curiosity || Use==U::Toss)
            Risk=FMath::Clamp(Risk+Step,-1.,1.);
    }
    return Method>0. || Object>0. || DriveShare>0.;
}

void FCalfOpinion::Import(int32 Context,int32 Action,int32 Value)
{
    using namespace CalfRegression;
    if (Frozen || Action<0 || Action>=Actions || (Value!=-1 && Value!=1)) return;
    if (Tracks.IsEmpty()) Tracks.SetNum(TracksCount);
    Tracks[Action].Learn(Context,1023,double(Value),1.,MethodLimit);
}

int32 FCalfOpinion::AllocatedBytes() const
{
    int32 Bytes=int32(Tracks.GetAllocatedSize()+Facts.GetAllocatedSize());
    for (const auto& T:Tracks) Bytes+=int32(T.Rows.GetAllocatedSize()+T.Tree.GetAllocatedSize());
    return Bytes;
}

bool FCalfOpinion::Stream(FArchive& Ar)
{
    using namespace CalfRegression;
    auto Within=[](double X,double Limit){ return FMath::IsFinite(X) && FMath::Abs(X)<=Limit; };
    Ar<<Serial<<LastRated<<Initiative<<Independence<<Risk;
    if (Ar.IsError() || Serial>(1ull<<60) || LastRated>Serial ||
        !Within(Initiative,1.) || !Within(Independence,1.) || !Within(Risk,1.)) return false;
    for (auto& Slopes:Learned) for (auto& W:Slopes)
    {
        Ar<<W;
        if (!Within(W,1.2f)) return false;
    }
    int32 Count=Facts.Num();
    Ar<<Count;
    if (Ar.IsError() || Count<0 || Count>Actions*Kinds) return false;
    if (Ar.IsLoading()) Facts.SetNum(Count);
    bool Used[Actions*Kinds]={};
    for (auto& F:Facts)
    {
        Ar<<F.Key<<F.Trials<<F.Successes<<F.Relief;
        if (F.Key<0 || F.Key>=Actions*Kinds || Used[F.Key] || F.Trials==0 || F.Trials>60000 ||
            F.Successes>F.Trials || !Within(F.Relief,1.)) return false;
        Used[F.Key]=true;
    }
    int32 Channels=Tracks.Num();
    Ar<<Channels;
    if (Ar.IsError() || (Channels!=0 && Channels!=TracksCount)) return false;
    if (Ar.IsLoading()) Tracks.SetNum(Channels);
    for (int32 I=0;I<Channels;++I)
    {
        auto& T=Tracks[I];
        int32 Size=T.Rows.Num();
        Ar<<Size;
        if (Ar.IsError() || Size<0 || Size>(I<Actions ? MethodLimit : GoalLimit)) return false;
        if (Ar.IsLoading()) T.Rows.SetNum(Size);
        for (auto& R:T.Rows)
        {
            Ar<<R.Context<<R.Known<<R.Label<<R.Weight;
            if ((R.Known&~CalfFeature::All) || (R.Context&~R.Known) ||
                !Within(R.Label,1.) || !Within(R.Weight,1.) || R.Weight<=0.f) return false;
        }
        if (Ar.IsLoading()) T.Rebuild();
    }
    return !Ar.IsError();
}
