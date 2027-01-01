#include "EdenCalf.h"

const TCHAR* FEdenCalf::Name(int32 Index)
{
    static const TCHAR* Names[]={TEXT("Smycz nauki"),TEXT("Smycz współczucia"),TEXT("Smycz agresji"),TEXT("Wybór smyczy")};
    return Names[Index];
}

const TArray<FVector2D>& FEdenCalf::Symbol(int32 Index)
{
    static const TArray<FVector2D> Shapes[]={
        {{.92,.1},{.55,0},{.22,.04},{.06,.22},{.16,.41},{.56,.49},{.17,.57},{.04,.76},{.2,.95},{.56,1},{.95,.88}},
        {{.5,.23},{.34,.04},{.17,.02},{.02,.16},{.01,.36},{.12,.56},{.5,.99},{.88,.56},{.99,.36},{.98,.16},{.83,.02},{.66,.04},{.5,.23}},
        {{0,1},{.2,0},{.4,1},{.6,0},{.8,1},{1,0}},
        {{0,0},{1,0},{1,1},{0,1},{0,.24},{.74,.24},{.74,.75},{.25,.75},{.25,.5},{.52,.5}},
        []()
        {
            TArray<FVector2D> Spiral;
            for (int32 I=0;I<=48;++I)
            {
                const double T=I/48.;
                Spiral.Add(FVector2D(.5,.5)+FVector2D(-.5+.39*T,0).GetRotated(600.*T));
            }
            return Spiral;
        }(),
        {{.95,.18},{.84,.06},{.58,0},{.29,.02},{.09,.12},{.04,.26},{.15,.39},{.37,.46},
         {.65,.53},{.88,.62},{.97,.75},{.92,.88},{.72,.98},{.4,1},{.15,.94},{.03,.82}}
    };
    return Shapes[Index];
}

namespace
{
// Resample by arc length so recognition is independent of frame rate and speed.
constexpr int32 Samples=48;
struct FTraceShape
{
    FVector2D P[Samples];
    double Length=0;
    explicit FTraceShape(const TArray<FVector2D>& Path)
    {
        const FBox2D Bounds(Path);
        const FVector2D Size=Bounds.GetSize().ComponentMax(FVector2D(1.e-6,1.e-6));
        auto Unit=[&](FVector2D V){return (V-Bounds.Min)/Size;};
        for (int32 I=1;I<Path.Num();++I) Length+=(Unit(Path[I])-Unit(Path[I-1])).Size();
        int32 J=1;
        double Start=0;
        for (int32 I=0;I<Samples;++I)
        {
            const double Target=Length*I/(Samples-1.);
            while (J<Path.Num()-1)
            {
                const double Next=Start+(Unit(Path[J])-Unit(Path[J-1])).Size();
                if (Next>=Target) break;
                Start=Next;
                ++J;
            }
            const auto A=Unit(Path[J-1]),B=Unit(Path[J]);
            P[I]=FMath::Lerp(A,B,FMath::Clamp((Target-Start)/FMath::Max(1.e-6,(B-A).Size()),0.,1.));
        }
    }
};

double ShapeError(const FTraceShape& A,const FTraceShape& B,int32 Index)
{
    double Best=1.;
    for (int32 Shift=0;Shift<(Index==1 ? Samples : 1);Shift+=2)
    for (int32 Direction:{1,-1})
    for (int32 Angle=0;Angle<(Index==3 ? 4 : 1);++Angle)
    {
        double Distance=0;
        for (int32 I=0;I<Samples;++I)
        {
            FVector2D V=B.P[I];
            for (int32 R=0;R<Angle;++R) V=FVector2D(1.-V.Y,V.X);
            Distance+=(A.P[(Shift+(Direction==1 ? I : Samples-1-I))%Samples]-V).SizeSquared();
        }
        Best=FMath::Min(Best,Distance/Samples);
    }
    return Best;
}

// An open C and an ordinary loop are both close to the templates in mean
// distance. Require the small but intentional turn inside each symbol.
bool HasMiddleBar(const FTraceShape& A)
{
    const auto& Start=A.P[0];
    const auto& End=A.P[Samples-1];
    if (FMath::Min(Start.X,End.X)<.25 || FMath::Abs(Start.Y-End.Y)<.42) return false;
    double Left=1.,Tip=0.;
    for (const auto& V:A.P)
    {
        Left=FMath::Min(Left,V.X);
        if (V.Y>.15 && V.Y<.85 && V.X-Left>.13) Tip=FMath::Max(Tip,V.X);
        if (Tip-V.X>.13) return true;
    }
    return false;
}

bool LooksLikeHeart(const FTraceShape& A,const TArray<FVector2D>& Points)
{
    const double Gap=(A.P[0]-A.P[Samples-1]).Size();
    if (Gap>.85 || A.Length<2.15 || A.Length+Gap>5.) return false;
    // Either a shallow indentation between the lobes or a distinct bottom
    // point is enough. An artificial closing segment must not create one.
    const int32 Margin=Gap>.16 ? 3 : 0;
    for (int32 I=Margin;I<Samples-1-Margin;++I)
    {
        const auto& V=A.P[I];
        if (V.X<.16 || V.X>.84) continue;
        const auto& L=A.P[(I+Samples-4)%(Samples-1)];
        const auto& R=A.P[(I+3)%(Samples-1)];
        const double Depth=V.Y-(L.Y+R.Y)*.5;
        if ((V.Y<.58 && Depth>.027) || (V.Y>.80 && Depth>.095 && FMath::Abs(L.X-R.X)>.18))
        {
            TArray<FVector2D> Closed=Points;
            Closed.Add(Points[0]);
            static const FTraceShape Heart(FEdenCalf::Symbol(1));
            return ShapeError(FTraceShape(Closed),Heart,1)<.060;
        }
    }
    return false;
}

bool LooksLikeS(FTraceShape A)
{
    const auto& S=FEdenCalf::Symbol(5);
    static const FTraceShape Forms[]={
        FTraceShape(S),
        FTraceShape({{.65,0},{.38,.01},{.12,.09},{.03,.24},{.2,.36},
                     {.8,.57},{.97,.72},{.91,.9},{.67,.99},{.13,1}}),
        FTraceShape(TArray<FVector2D>(S.GetData(),S.Num()-3)),
        FTraceShape(TArray<FVector2D>(S.GetData()+3,S.Num()-3))
    };
    const bool Down=A.P[0].Y<A.P[Samples-1].Y;
    const auto& Top=A.P[Down ? 0 : Samples-1];
    const auto& Bottom=A.P[Down ? Samples-1 : 0];
    if (Bottom.Y-Top.Y<.08 || A.Length>4.75) return false;
    for (int32 Side=0;Side<2;++Side)
    {
        // Even a short or slanted S must turn back at both ends, unlike E or C.
        double Left=1.,Right=0.;
        for (int32 I=0;I<Samples/2-2;++I)
        {
            Left=FMath::Min(Left,A.P[Down ? I : Samples-1-I].X);
            Right=FMath::Max(Right,A.P[Down ? Samples-1-I : I].X);
        }
        if (Top.X-Left>.07 && Right-Bottom.X>.07 && Right-Left>.23)
            for (const auto& Form:Forms)
                if (ShapeError(A,Form,5)<.070) return true;
        for (auto& V:A.P) V.X=1.-V.X;
    }
    return false;
}

// A tilted square still has long straight sides. Compare the chord to the
// distance travelled over a sliding window, ignoring isolated straight runs.
bool HasLongSides(const FTraceShape& A)
{
    if (A.Length<4.) return false;
    const int32 Span=FMath::CeilToInt(.64*(Samples-1)/A.Length);
    const double Travel=A.Length*Span/(Samples-1);
    int32 Straight=0;
    for (int32 I=Span;I<Samples;++I)
        if ((A.P[I]-A.P[I-Span]).Size()>.986*Travel && ++Straight>=3) return true;
    return false;
}

// Screen Y grows downwards, so positive winding is clockwise.
double Winding(const FTraceShape& A)
{
    const FVector2D Center(.5,.5);
    double Radians=0.;
    for (int32 I=1;I<Samples;++I)
    {
        const auto U=A.P[I-1]-Center,V=A.P[I]-Center;
        // The last few pixels near the centre give unstable angles.
        if (FMath::Min(U.SizeSquared(),V.SizeSquared())>.0064)
            Radians+=FMath::Atan2(U.X*V.Y-U.Y*V.X,U|V);
    }
    return Radians/(2.*UE_DOUBLE_PI);
}
}

int32 FEdenCalf::Recognize(const TArray<FVector2D>& Points,double Height,bool Spells)
{
    if (Points.Num()<5) return -1;
    const FVector2D Size=FBox2D(Points).GetSize();
    const double Short=FMath::Min(Size.X,Size.Y);
    if (Short<Height*(Spells ? .020 : .028) || FMath::Max(Size.X,Size.Y)>Short*(Spells ? 6. : 5.)) return -1;
    const FTraceShape A(Points);
    if (A.Length<1.85 || A.Length>14.) return -1;
    if (Spells) return LooksLikeS(A) ? 5 : LooksLikeHeart(A,Points) ? 1 : -1;
    if (HasLongSides(A))
    {
        static const FTraceShape Square(Symbol(3)),ShortSquare(TArray<FVector2D>(Symbol(3).GetData(),8));
        if (ShapeError(A,Square,3)<.068 || ShapeError(A,ShortSquare,3)<.068) return 3;
    }
    const double Turns=Winding(A);
    const FVector2D Center(.5,.5);
    const double Start=(A.P[0]-Center).Size(),End=(A.P[Samples-1]-Center).Size();
    if (Turns>.875 && A.Length>2.76 && Start>.35 && End<.415 && Start-End>.08)
    {
        // Compare whole arcs so a shaky circle is not a short spiral.
        double Shrink=0.;
        for (int32 I=0;I<Samples/4;++I)
            Shrink+=(A.P[I]-Center).Size()-(A.P[Samples-1-I]-Center).Size();
        if (Shrink>.065*(Samples/4)) return 4;
    }
    if (FMath::Abs(Turns)>1.16 || (Start>.36 && End<.17)) return -1;
    if (HasMiddleBar(A))
    {
        static const FTraceShape RoundedE(Symbol(0));
        static const FTraceShape BlockE({{1,0},{0,0},{0,.5},{.76,.5},{0,.5},{0,1},{1,1}});
        if (ShapeError(A,RoundedE,0)<.068 || ShapeError(A,BlockE,0)<.068) return 0;
    }
    if (LooksLikeHeart(A,Points)) return 1;
    // The sawtooth can start at either end and have a variable tooth count.
    int32 Count=0,Sign=0;
    double Peak=A.P[0].Y;
    for (const FVector2D& V:A.P)
    {
        if ((V.Y-Peak)*Sign>0) Peak=V.Y;
        else if (FMath::Abs(V.Y-Peak)>.32)
        {
            ++Count;
            Sign=V.Y>Peak ? 1 : -1;
            Peak=V.Y;
        }
    }
    return Count>=4 && FMath::Abs(A.P[0].X-A.P[Samples-1].X)>.32 ? 2 : -1;
}

void FEdenCalf::ClearGesture(bool ResetShake)
{
    Stroke.Reset();
    StrokeTimes.Reset();
    Drawing=StrokePending=false;
    Length=DrawRate=0.;
    if (ResetShake) Reversals=ShakeDirection=0;
}

void FEdenCalf::Cancel()
{
    Input=EInput::Idle;
    ClearGesture();
    ReelSpeed=0.;
    Selecting=0;
    SpellUntil=0.;
}

bool FEdenCalf::Shake(FVector2D Pixel,double Height)
{
    // The top and middle bars of a small handwritten E also reverse X.
    if (Time-ShakeStart>.62 || ShakeDirection==0 || FMath::Abs(Pixel.Y-ShakeY)>Height*.028)
    {
        ShakeStart=Time;
        ShakeX=Pixel.X;
        ShakeY=Pixel.Y;
        ShakeDirection=1;
        Reversals=0;
    }
    if ((Pixel.X-ShakeX)*ShakeDirection>0) ShakeX=Pixel.X;
    else if (FMath::Abs(ShakeX-Pixel.X)>Height*.074)
    {
        ShakeDirection*=-1;
        ShakeX=Pixel.X;
        ++Reversals;
    }
    return Reversals>=3;
}
