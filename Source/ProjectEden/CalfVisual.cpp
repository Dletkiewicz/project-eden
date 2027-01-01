#include "CalfVisual.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace CalfArt
{
// Painted sRGB bytes, sampled through the negative-U branch of M_Grove.
static const FColor Milk(243,229,199),Butter(210,172,121),Honey(173,117,69);
static const FColor Cocoa(74,49,39),Coffee(43,32,30),Ink(21,19,23);
static const FColor Horn(247,218,162),Hoof(85,67,52),Heel(41,32,30);
static const FColor Blush(195,123,105),Rose(135,76,71),Mouth(60,32,36);

static FColor Mix(FColor A,FColor B,double Amount)
{
    return FColor(FMath::Lerp(double(A.R),double(B.R),Amount),
                  FMath::Lerp(double(A.G),double(B.G),Amount),
                  FMath::Lerp(double(A.B),double(B.B),Amount));
}

struct FCalfRing
{
    double Z,Rx,Ry;
    FColor Paint;
    double X=0,Y=0;
};

struct FCalfFrame
{
    FVector At;
    FQuat Q=FQuat::Identity;

    FVector Point(FVector Local) const { return At+Q.RotateVector(Local); }
    FCalfFrame Child(FVector Local,FQuat Rotation=FQuat::Identity) const
    {
        return {Point(Local),Q*Rotation};
    }
};

enum class ECoat { Plain, Body, Face };

// Evaluate the coat once in the resting surface's coordinates. The patches
// then stay on the same vertices as the belly expands and the head turns.
static FColor Paint(ECoat Coat,FColor Base,FVector P)
{
    if (Coat==ECoat::Plain) return Base;
    // The skull is lofted from the poll towards the muzzle.
    if (Coat==ECoat::Face) P=FVector(P.Z,P.Y,-P.X);
    const double Edge=.20*FMath::Sin(.061*P.Y+.073*P.Z)+.16*FMath::Cos(.09*P.X-.032*P.Z)
        +.11*FMath::Cos(.123*P.Y-.094*P.X)+.08*FMath::Sin(.21*P.X-.17*P.Z+.18*P.Y);
    auto Spot=[&](FVector Center,FVector Radius)
    {
        return 1.+Edge-((P-Center)/Radius).SizeSquared();
    };
    const double FaceMask=FMath::Max3(Spot({32,64,18},{92,49,74}),
        Spot({18,-66,24},{96,50,59}),Spot({-54,-31,30},{74,96,79}));
    const double Mantle=FMath::Max3(Spot({-58,15,289},{111,158,96}),
        Spot({37,110,273},{88,72,80}),Spot({46,-112,282},{78,67,64}));
    const double Flank=FMath::Max3(Spot({30,-85,173},{100,73,53}),
        Spot({77,37,223},{45,32,38}),Spot({-19,61,163},{81,54,46}));
    const double Border=Coat==ECoat::Face ? FaceMask : FMath::Max(Mantle,Flank);
    const double Weight=FMath::SmoothStep(-.25,.25,Border);
    const double Fibres=.5+.3*FMath::Sin(2.2*P.X+P.Y*3.1+P.Z*.11)
        +.2*FMath::Cos(1.7*P.Y-P.X*1.6+P.Z*.41);
    const FColor Dark=Mix(Coffee,Cocoa,.44+.22*FMath::Sin(P.Z*.074+P.Y*.04)+.24*Fibres);
    const FColor BaseCoat=Mix(Base,Dark,Weight);
    return Mix(BaseCoat,Weight>.5 ? Honey : Butter,.17*Fibres+.05*(1.+Edge));
}

static FQuat Along(FVector Axis)
{
    return FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal());
}

static FVector2D Circle(int32 Sides,int32 I)
{
    struct FTable
    {
        FVector2D Values[97][96];
        FTable()
        {
            for (int32 N=3;N<=96;++N)
                for (int32 J=0;J<N;++J)
                    Values[N][J]={FMath::Cos(2.*PI*J/N),FMath::Sin(2.*PI*J/N)};
        }
    };
    static const FTable Table;
    return Table.Values[Sides][I];
}
}

// One movable component. Topology, UVs and vertex paint are immutable.
struct FCalfSurface
{
    FVector CastHand=FVector::ZeroVector;
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> P,N;
    TArray<int32> Triangles;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    bool bBuild=false;
    int32 EndTorso=0,StartHead=0;
    // Keep a compact range for each shape for ray rejection before testing
    // individual triangles. Bounds are refreshed together with the pose.
    struct FPart { FBox Box; int32 First,Last; };
    TArray<FPart> Parts;
    FVector Planted[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool Locked[2]={false,false};
    double LastTime=-1.,LastYaw=0.,Turn=0.;
    double NeckYaw=0.,NeckPitch=0.,Attention=0.,Drowsy=0.,Browse=0.;
    CalfArt::FCalfFrame Chest;

    void Animate(const FEdenCalf& C)
    {
        const double Dt=C.Time-LastTime;
        const bool Reset=bBuild || LastTime<0. || Dt<0. || Dt>.35;
        auto Follow=[&](double& Value,double To,double Speed)
        {
            Value=Reset ? To : FMath::Lerp(Value,To,1.-FMath::Exp(-Speed*Dt));
        };
        // The pupils already have the new aim. The neck catches up later
        // and the inner ear turns towards the sound before the other one.
        const bool Hands=C.Close || C.Input==FEdenCalf::EInput::Feed;
        const bool Focus=C.Lessons.Focusing(C.Time);
        const bool Idle=!Hands && !Focus && !C.Grasp.Active() && !C.Path.IsValidIndex(C.Waypoint);
        const bool Eating=Idle && C.Time<C.Mind.EatingUntil;
        const bool Resting=Idle && !Eating && (C.Resting || C.Time<C.Mind.RestUntil);
        const double Interest=C.Grasp.Active() ? .6+.4*C.Grasp.Inspect :
            Focus ? 1. : C.Hovered ? .8 : C.Mind.Attending(C.Time) ? .65+.35*C.Mind.Excitement : 0.;
        Follow(NeckYaw,C.Look,Hands ? 16. : 8.);
        Follow(NeckPitch,C.LookPitch,Hands ? 16. : 7.);
        Follow(Attention,Hands || Resting || Eating ? 0. : Interest,10.);
        Follow(Drowsy,Resting ? 1. : 0.,Resting ? 3. : 11.);
        Chest={C.ChestPose.GetTranslation(),C.ChestPose.GetRotation()};
        Browse=C.Grasp.Active() ? 0. : FMath::SmoothStep(7.,58.,-C.ChestPose.Rotator().Pitch);
        if (Reset)
        {
            Locked[0]=Locked[1]=false;
            Turn=0.;
        }
        else if (Dt>0.)
            Follow(Turn,FMath::Clamp(FMath::FindDeltaAngleDegrees(LastYaw,C.Yaw)/(Dt*160.),-1.,1.),18.);
        LastTime=C.Time;
        LastYaw=C.Yaw;
    }

    void Tri(int32 A,int32 B,int32 C)
    {
        Triangles.Add(A);
        Triangles.Add(B);
        Triangles.Add(C);
    }

    void Loft(const CalfArt::FCalfFrame& Frame,const CalfArt::FCalfRing* Rings,int32 Rows,int32 Sides,
              CalfArt::ECoat Coat=CalfArt::ECoat::Plain)
    {
        using namespace CalfArt;
        const int32 First=P.AddUninitialized(Rows*Sides);
        const int32 StartIndex=Parts.IsEmpty() ? 0 : Parts.Last().Last;
        N.AddUninitialized(Rows*Sides);
        const FVector X=Frame.Q.GetAxisX(),Y=Frame.Q.GetAxisY(),Z=Frame.Q.GetAxisZ();
        for (int32 Row=0;Row<Rows;++Row)
        {
            const FCalfRing& A=Rings[FMath::Max(0,Row-1)];
            const FCalfRing& B=Rings[FMath::Min(Rows-1,Row+1)];
            const FCalfRing& R=Rings[Row];
            const int32 Start=First+Row*Sides;
            const FVector Pivot=Frame.Point({R.X,R.Y,R.Z});
            const double Inv=1./(B.Z-A.Z);
            for (int32 I=0;I<Sides;++I)
            {
                const FVector2D V=Circle(Sides,I);
                const double U=V.X*R.Rx,W=V.Y*R.Ry;
                P[Start+I]=Pivot+X*U+Y*W;
                // Orthogonal to both the ring tangent and the longitudinal
                // derivative, including the displacement of adjacent centres.
                const double Nx=V.X*R.Ry,Ny=V.Y*R.Rx;
                const double Nz=-Inv*(Nx*(V.X*(B.Rx-A.Rx)+B.X-A.X)+Ny*(V.Y*(B.Ry-A.Ry)+B.Y-A.Y));
                N[Start+I]=(X*Nx+Y*Ny+Z*Nz).GetSafeNormal();
                if (!bBuild) continue;
                Colors.Add(Paint(Coat,R.Paint,{U+R.X,W+R.Y,R.Z}));
                if (Row>0)
                {
                    const int32 L=Start+I,M=Start+(I+1)%Sides;
                    Tri(L-Sides,L,M-Sides);
                    Tri(M-Sides,L,M);
                }
            }
        }
        if (bBuild)
        {
            const int32 Last=First+(Rows-1)*Sides;
            for (int32 I=1;I<Sides-1;++I)
            {
                Tri(First,First+I,First+I+1);
                Tri(Last,Last+I+1,Last+I);
            }
        }
        Parts.Add({FBox(P.GetData()+First,Rows*Sides),StartIndex,
            StartIndex+6*(Sides*(Rows-1)+Sides-2)});
    }

    void Shape(CalfArt::FCalfFrame Frame,std::initializer_list<CalfArt::FCalfRing> Rings,int32 Sides=16,
               CalfArt::ECoat Coat=CalfArt::ECoat::Plain)
    {
        if (Coat==CalfArt::ECoat::Plain)
        {
            Loft(Frame,Rings.begin(),int32(Rings.size()),Sides,Coat);
            return;
        }
        // Sample only the painted surfaces more densely to soften the coat outlines.
        TArray<CalfArt::FCalfRing,TInlineAllocator<72>> Fine;
        for (auto It=Rings.begin();It!=Rings.end();++It)
        {
            if (It!=Rings.begin())
            {
                const auto& A=It[-1];
                const auto& Prev=It==Rings.begin()+1 ? A : It[-2];
                const auto& Next=It+1==Rings.end() ? *It : It[1];
                for (double T:{1./3.,2./3.})
                {
                    // Tangents account for uneven section spacing at the neck and jaw.
                    auto Curve=[&](double CalfArt::FCalfRing::*Field)
                    {
                        const double Span=It->Z-A.Z;
                        return FMath::CubicInterp(A.*Field,(It->*Field-Prev.*Field)*Span/(It->Z-Prev.Z),
                            It->*Field,(Next.*Field-A.*Field)*Span/(Next.Z-A.Z),T);
                    };
                    Fine.Add(CalfArt::FCalfRing{FMath::Lerp(A.Z,It->Z,T),Curve(&CalfArt::FCalfRing::Rx),
                        Curve(&CalfArt::FCalfRing::Ry),CalfArt::Mix(A.Paint,It->Paint,T),
                        Curve(&CalfArt::FCalfRing::X),Curve(&CalfArt::FCalfRing::Y)});
                }
            }
            Fine.Add(*It);
        }
        Loft(Frame,Fine.GetData(),Fine.Num(),2*Sides,Coat);
    }

    void Oval(CalfArt::FCalfFrame Frame,FVector Size,FColor Color,int32 Sides=14)
    {
        using namespace CalfArt;
        const double X=Size.X,Y=Size.Y,Z=Size.Z;
        Shape(Frame,{{-Z,.06*X,.06*Y,Color},{-.92*Z,.39*X,.39*Y,Color},
            {-.71*Z,.71*X,.71*Y,Color},{-.38*Z,.924*X,.924*Y,Color},{0,X,Y,Color},
            {.38*Z,.924*X,.924*Y,Color},{.71*Z,.71*X,.71*Y,Color},
            {.92*Z,.39*X,.39*Y,Color},{Z,.06*X,.06*Y,Color}},Sides);
    }

    void Limb(FVector A,FVector Bend,FVector B,bool Arm,FColor Top,FColor Bottom);
    void Body(const FIslandGrid& Grid,FQuat Rotation,const FEdenCalf& C);
    void Face(CalfArt::FCalfFrame Head,const FEdenCalf& C,double Voice);
};

// One continuous sleeve. Transport its cross sections along the bent limb,
// smoothing the joint instead of intersecting two separate rounded capsules.
void FCalfSurface::Limb(FVector A,FVector Bend,FVector B,bool Arm,FColor Top,FColor Bottom)
{
    using namespace CalfArt;
    constexpr int32 Rows=15,Sides=24;
    const FVector Upper=(Bend-A).GetSafeNormal(),Lower=(B-Bend).GetSafeNormal();
    const FVector Centres[Rows]={A-Upper*43.,A-Upper*39.,A-Upper*29.,A-Upper*16.,A,
        FMath::Lerp(A,Bend,.31),FMath::Lerp(A,Bend,.64),Bend-(Upper-Lower)*7.,
        FMath::Lerp(Bend,B,.28),FMath::Lerp(Bend,B,.52),FMath::Lerp(Bend,B,.77),B,
        B+Lower*8.,B+Lower*15.,B+Lower*20.};
    constexpr double ArmR[Rows]={2,22,39,49,52,47,37,30,39,37,28,21,21,16,3};
    constexpr double LegR[Rows]={2,18,35,46,51,48,40,35,36,30,23,26,25,19,3};
    const auto* Radii=Arm ? ArmR : LegR;
    FCalfRing Profile[Rows];
    for (int32 J=0;J<Rows;++J)
    {
        const double R=Radii[J];
        Profile[J]={double(J),R,R,Mix(Top,Bottom,FMath::SmoothStep(6.,10.,double(J)))};
    }
    const int32 First=P.Num();
    Loft({FVector::ZeroVector},Profile,Rows,Sides);
    FVector Y=FVector::RightVector;
    for (int32 J=0;J<Rows;++J)
    {
        const int32 Prev=FMath::Max(0,J-1),Next=FMath::Min(Rows-1,J+1);
        const FVector Axis=Centres[Next]-Centres[Prev];
        const FVector Z=Axis.GetSafeNormal(),X=(Y^Z).GetSafeNormal();
        Y=Z^X;
        const double Taper=(Radii[Next]-Radii[Prev])/FMath::Max(1.,Axis.Size());
        for (int32 I=0;I<Sides;++I)
        {
            const FVector2D V=Circle(Sides,I);
            const int32 K=First+J*Sides+I;
            const double Width=Arm ? .91 : .95;
            const double Depth=J<7 ? 1.12 : 1.04;
            P[K]=Centres[J]+(X*(V.X*Depth)+Y*(V.Y*Width))*Radii[J];
            N[K]=(X*(V.X/Depth)+Y*(V.Y/Width)-Z*Taper).GetSafeNormal();
            if (bBuild)
            {
                const double Sock=FMath::SmoothStep(7.7,9.5,J+.9*V.X+.67*V.Y+.3*FMath::Sin(4.*V.Y));
                const double Fur=.09+.07*FMath::Sin(J*19.+I*8.);
                Colors[K]=Mix(Mix(Top,Bottom,Sock),Honey,Fur);
            }
        }
    }
    Parts.Last().Box=FBox(P.GetData()+First,Rows*Sides);
}

// Solve both elbows against the very same object centre. The pole faces
// outwards so the forearms wrap around the belly as the knees bend.
static void GraspArm(const FEdenCalf& C,FQuat Rotation,double Side,FVector& Shoulder,
                     FVector& Elbow,CalfArt::FCalfFrame& Hand)
{
    const auto& G=C.Grasp;
    const FVector Centre=Rotation.UnrotateVector(G.Center-C.Feet)/C.Scale;
    const double R=FMath::Clamp(G.Radius/C.Scale,12.,81.);
    const double Ground=FMath::SmoothStep(.4,.99,G.Crouch);
    const double Opening=G.Phase==ECalfGrip::Recover ? FMath::SmoothStep(0.,.39,G.Alpha) :
        G.Phase==ECalfGrip::Reach ? 1.-FMath::SmoothStep(.46,.97,G.Alpha) : 0.;
    const double Cup=1.-Ground;
    const double Roll=G.Inspect*Centre.Y*.32;
    const double Spread=R+15.+26.*Opening;
    // Cradle a small stone on top of the palms. Enclosing it from the
    // sides would hide it entirely between the two much larger hooves.
    const double Small=1.-FMath::SmoothStep(26.,55.,R);
    const double Under=FMath::Lerp(19.,-3.-R*.31-22.*Small,Cup);
    const FVector Grip=Centre+FVector(-19.,Spread*Side,Under+Roll*Side);
    // At ground level fingers point forward. On the way up they curl
    // around the underside and the wrist rotates to support the load.
    const FVector Fingers=FVector(1.,-Side*(.21+.18*Cup),.27*Cup-.1*Ground).GetSafeNormal();
    const FQuat Palm=FQuat::FindBetweenNormals(-FVector::UpVector,Fingers);
    Hand.At=FMath::Lerp(Hand.At,Grip,G.Weight);
    Hand.Q=FQuat::Slerp(Hand.Q,Palm,G.Weight);
    // Let the shoulder blade translate a little on the ribs near full reach.
    const FVector Span=Hand.At-Shoulder;
    Shoulder+=Span.GetSafeNormal()*(G.Weight*FMath::Clamp(Span.Size()-166.,0.,32.));
    const FVector Delta=Hand.At-Shoulder;
    const double Distance=FMath::Max(1.,Delta.Size());
    const FVector Line=Delta/Distance;
    const FVector Pole(-.48,Side*(.94+.5*Ground),-.84+.62*Ground);
    const FVector Bend=(Pole-Line*(Line|Pole)).GetSafeNormal();
    constexpr double Upper=84.,Lower=91.;
    const double AlongArm=.5*(Distance+(Upper*Upper-Lower*Lower)/Distance);
    const double Outside=FMath::Sqrt(FMath::Max(36.,Upper*Upper-AlongArm*AlongArm));
    const FVector Joint=Shoulder+Line*AlongArm+Bend*Outside;
    Elbow=FMath::Lerp(Elbow,Joint,G.Weight);
}

void FCalfSurface::Body(const FIslandGrid& Grid,FQuat Rotation,const FEdenCalf& C)
{
    using namespace CalfArt;
    const double Time=C.Time,Phase=C.Phase,Walk=C.Walk,Mood=C.Mood,Touch=C.Touch;
    const FVector Feet=C.Feet;
    const double Breath=FMath::Sin(2.42*Time);
    const double Lean=Walk*FMath::Sin(Phase);
    // Extension peaks between footfalls. Compression happens while one
    // hoof is carrying the weight, rather than at its landing point.
    const double Bob=Walk*((4.+6.*C.Effort)*FMath::Cos(2.*Phase-.25)-3.);
    const double Rise=FMath::Max(Bob-8.,2.2*Breath+.65*Bob-5.*FMath::Max(0.,Touch)-6.*C.Tension);
    const double Belly=1.6*Breath;
    const double Anger=FMath::Max(0.,-Mood);
    const double Cower=FMath::Max(0.,-Touch);
    const double Balance=(1.-Walk)*(1.-Browse)*(1.-Drowsy)*(.67*FMath::Sin(Time*1.33)+.33*FMath::Sin(Time*2.15));
    const double Sway=-11.*Lean+7.*Balance+6.*C.Effort*Turn-C.Recoil*Cower*10.;
    const double Shift=C.Lean*15.-9.*Cower+3.*Attention;
    // Contours run from the pelvis, through the rounded belly, to a stable
    // collar seat centred at (6,0,350) with radii 57 and 64.
    Shape(Chest,{
        {126+Bob,31,43,Butter,-10,Sway},{132+Bob,52,73,Butter,-10,Sway},
        {145+Bob,69,91,Milk,-9,Sway},{159+Bob,78,97,Milk,-8,Sway},
        {173+Bob,85,96,Milk,-6,Sway},{192+Bob,89+Belly,92,Milk,-2,Sway},
        {213+Bob,87+Belly,91,Milk,1,Sway},{235+Bob,85+Belly,96,Milk,0,.92*Sway},
        {249+Bob,90+Belly,104,Milk,.3*Shift,.85*Sway},{268+Bob,98+Belly,117,Milk,.5*Shift,.72*Sway},
        {281+Rise,102,126,Milk,2+.75*Shift,.6*Sway},{292+Rise,101,129,Milk,3+Shift,.48*Sway},
        {303+Rise,94,124,Milk,3+.9*Shift,.2*Sway},{313+Rise,85,112,Milk,2+.65*Shift},
        {322+Rise,74,92,Milk,3+.4*Shift},{333,62,73,Butter,6},{342,57,64,Butter,6},{361,57,64,Butter,6},
        {375,65,73,Butter,9},{392,65,72,Milk,13},{408,45,51,Milk,18}},40,ECoat::Body);
    EndTorso=P.Num();

    for (double S:{-1.,1.})
    {
        // A half-cycle advances exactly one footfall. During support an
        // absolute world contact keeps the hoof still through small turns.
        const int32 Index=S>0 ? 1 : 0;
        const double Cycle=FMath::Fmod(Phase/UE_DOUBLE_PI+Index,2.);
        const bool Support=Cycle<1.;
        const double U=Support ? Cycle : Cycle-1.;
        const double Swing=Support ? .5-U : -.5-U+U*U*(6.-4.*U);
        // In a pivot the inside hoof moves back as the outside one
        // advances. Blend into a forward stride as speed builds up.
        const double Pivot=Turn*(1.-C.Effort);
        const double Direction=1.-FMath::Abs(Pivot)-S*Pivot;
        const double Step=-S*Walk*FMath::Cos(Phase-.31)*Direction;
        const double Settle=C.Speed>0. ? 1. : FMath::SmoothStep(.005,.15,Walk);
        const double Air=Support ? .28*FMath::Sin(UE_DOUBLE_PI*Settle) :
            Walk*FMath::Square(FMath::Sin(UE_DOUBLE_PI*U));
        const FVector Hip=Chest.Point({-10.+9.*Step,56.*S+Sway,156.+Bob});
        const FVector Rest(-9.,66.*S,0.);
        const FVector Reach=FVector::ForwardVector*(C.HalfStride*Swing*Direction/C.Scale);
        FVector Base=Rest+Reach*Walk;
        if (Support && Walk>.005)
        {
            const FVector Local=Rotation.UnrotateVector(Planted[Index]-Feet)/C.Scale;
            if (Locked[Index] && FVector::DistSquared2D(Local,Rest+Reach)<FMath::Square(48.))
                Base=FMath::Lerp(Rest,Local,Settle);
            else Planted[Index]=Feet+Rotation.RotateVector(Base*C.Scale);
            Locked[Index]=true;
        }
        else Locked[Index]=false;
        auto GroundAt=[&](FVector Point)
        {
            const FVector2D XY=Grid.SourceXY(Feet+Rotation.RotateVector(Point*C.Scale));
            return (100.*Grid.Ground(XY.X,XY.Y)-Feet.Z)/C.Scale;
        };
        Base.Z=GroundAt(Base);
        const double SlopeX=(GroundAt(Base+FVector(24,0,0))-GroundAt(Base-FVector(24,0,0)))/48.;
        const double SlopeY=(GroundAt(Base+FVector(0,24,0))-GroundAt(Base-FVector(0,24,0)))/48.;
        const double Push=FMath::SmoothStep(.82,1.,C.Effort)*FMath::Max(0.,FMath::Cos(2.*Phase));
        const double ToePitch=Support ? 0. : Air*Direction*(58.*U-38.);
        const FQuat Sole=Along({-SlopeX,-SlopeY,1.})*FRotator(ToePitch,6.*S,0).Quaternion();
        const FVector Ankle=Base+Sole.GetAxisZ()*36.+FVector::UpVector*(Air*(27.+22.*C.Effort)+7.*Push);
        const FVector Leg=Ankle-Hip;
        const FVector Axis=Leg.GetSafeNormal();
        const FVector Out(1.,S*.15,0.);
        const FVector Bend=(Out-Axis*(Axis|Out)).GetSafeNormal();
        const FVector Knee=.5*(Hip+Ankle)+Bend*FMath::Sqrt(FMath::Max(64.,73.*73.-Leg.SizeSquared()*.25));
        Limb(Hip,Knee,Ankle,false,S<0 ? Coffee : Cocoa,Milk);
        const FCalfFrame Foot={Ankle,Sole};
        // Single sloping hoof wall over a broad heel. Only the toe tips
        // separate, and the soft coronet laps over the horn at the top.
        Shape(Foot,{{-36,42,38,Heel,5},{-32,45,41,Heel,5},
            {-26,45,42,Hoof,5},{-21,44,41,Hoof,5},{-17,44,40,Cocoa,4},
            {-15,44,40,Hoof,3},{-7,41,37,Hoof,0},{-4,38,36,Cocoa,-1},
            {-1,37,35,Butter,-2},{5,33,32,Milk,-3},{12,26,27,Butter,-4}},28);
        for (double Toe:{-1.,1.})
            Shape(Foot.Child({32,Toe*15.,0},FRotator(0,Toe*4.,0).Quaternion()),
                  {{-36,28,16,Heel},{-33,32,18,Heel},{-29,32,19,Hoof},
                   {-22,28,19,Hoof,-2},{-18,24,18,Cocoa,-4},{-15,23,17,Hoof,-5},
                   {-8,19,16,Hoof,-11},{-4,15,12,Cocoa,-14}},20);

        const double Lift=10.*Anger+13.*Cower+15.*C.Effort+4.*Attention;
        const double Grip=C.Grasp.Active() ? C.Grasp.Weight : 0.;
        const double ArmSwing=S*Walk*FMath::Cos(Phase-.46)*(1.-.86*Grip);
        const FVector Shoulder(Shift+17.*ArmSwing,112.*S,280.+Rise+5.*ArmSwing-Lift*.21-5.*Drowsy);
        FVector Elbow=Shoulder+FVector(-27.+41.*ArmSwing,S*(23.+Lift),-74.+12.*ArmSwing*ArmSwing);
        FVector Wrist=Elbow+FVector(62.+32.*ArmSwing+Lift,-10.*S,
            -65.+19.*ArmSwing+Lift*1.6+3.*FMath::Sin(2.14*Time+S));
        // Rotate both bones at their joints, keeping the normal arm lengths.
        const auto& L=C.Lessons;
        const double Raise=L.Casting!=EMiracle::None ? FMath::SmoothStep(0.,.78,C.Time-L.CastStart) :
            1.-FMath::SmoothStep(.04,.65,C.Time-L.CastAt);
        const double CastReach=Raise*(S>0 ? 1. : .62);
        const FVector Forearm=Wrist-Elbow;
        // Raise the forearms as the chest folds to keep fingers above ground.
        Elbow=Shoulder+FRotator(81.*CastReach+72.*Browse,0.,0.).RotateVector(Elbow-Shoulder);
        Wrist=Elbow+FRotator(100.*CastReach+123.*Browse,0.,0.).RotateVector(Forearm);
        if (S>0) CastHand=Feet+Rotation.RotateVector(Chest.Point(Wrist+FVector(22.,0.,14.))*C.Scale);
        FVector Root=Chest.Point(Shoulder),Joint=Chest.Point(Elbow);
        FCalfFrame Hand=Chest.Child(Wrist,FRotator(16.+17.*ArmSwing+Lift*1.7+CastReach*107.+104.*Browse,-8.*S,4.*S).Quaternion());
        if (Grip>0.) GraspArm(C,Rotation,S,Root,Joint,Hand);
        Limb(Root,Joint,Hand.At,true,S>0 ? Cocoa : Coffee,S>0 ? Butter : Milk);
        Oval(Hand.Child({3,0,-10}),{31,28,27},Butter);
        for (double Toe:{-1.,1.})
            Shape(Hand.Child({3,Toe*13.,-16},FRotator(0,0,-Toe*6.).Quaternion()),
                {{-36,15,9,Heel,-4},{-32,24,13,Heel,-2},{-22,27,14,Hoof},
                 {-8,26,14,Hoof,3},{2,23,13,Honey,3},{10,19,11,Cocoa}},16);
        Oval(Hand.Child({19,-16.*S,-9},FRotator(21,0,0).Quaternion()),{12,11,17},Hoof,10);
    }

    // Flexible switch. The tip follows the rump with a phase lag.
    const FCalfFrame Tail=Chest.Child({-76,Sway,205.+Bob});
    const double Swing=(46.-34.*Drowsy+12.*Attention)*FMath::Sin(1.84*Time-.6)+27.*Lean;
    Shape(Tail,{{-103,5,5,Honey,-62,Swing},{-78,6,6,Butter,-64,Swing*.81},
        {-48,7,7,Milk,-63,Swing*.5},{-24,8,8,Milk,-52,Swing*.27},
        {-9,10,10,Milk,-31,Swing*.1},{1,13,12,Butter,-2}},12);
    Shape(Tail.Child({-62,Swing,-100},FRotator(-14,0,-Swing*.4).Quaternion()),
        {{-61,1,1,Coffee,3},{-46,10,11,Coffee,-3},{-29,16,15,Cocoa,-5},
         {-16,14,12,Cocoa,-2},{0,7,7,Coffee},{7,4,4,Coffee}},12);
}

void FCalfSurface::Face(CalfArt::FCalfFrame Head,const FEdenCalf& C,double Voice)
{
    using namespace CalfArt;
    const double Time=C.Time,Look=C.Look,Mood=C.Mood,Touch=C.Touch;
    // A continuous bridge from the poll to the nostrils, with flared cheeks,
    // a narrower nasal bone and a gentle downward break in the profile.
    const FCalfFrame Skull=Head.Child({0,0,0},Along({1,0,0}));
    Shape(Skull,{{-83,7,9,Butter,-6},{-78,28,34,Butter,-6},{-65,52,61,Butter,-5},
        {-49,65,75,Milk,-4},{-26,74,82,Milk,-3},{-5,76,85,Milk,-2},
        {15,75,84,Milk,-1},{33,70,80,Milk},{47,65,72,Milk,1},
        {59,58,65,Milk,3},{68,51,58,Milk,7},{80,43,51,Milk,12},
        {96,33,45,Milk,19},{108,27,45,Butter,26},{121,24,47,Butter,31},
        {132,17,40,Butter,33},{136,8,24,Honey,34}},44,ECoat::Face);

    const double BlinkTime=FMath::Fmod(Time,5.87);
    const double Shut=1.-FMath::SmoothStep(.012,.105,FMath::Min(FMath::Abs(BlinkTime-1.13),FMath::Abs(BlinkTime-4.48)));
    const double Exam=C.Grasp.Active() ? C.Grasp.Inspect : 0.;
    const double Mad=FMath::Max(0.,-Mood);
    const double Happy=FMath::Max(0.,Touch);
    const double Flinch=FMath::Max(0.,-Touch);
    const double Open=FMath::Max(.028,(1.-Shut)*(1.-Drowsy)*(.93+.07*Attention-.16*Mad-.76*Happy-1.45*Flinch-.13*Browse));
    for (double S:{-1.,1.})
    {
        // Broad ears with a rolled edge and a separate soft inner surface.
        const double Flick=FMath::Pow(FMath::Max(0.,FMath::Sin(2.61*Time+S+.55*FMath::Sin(.89*Time))),16.);
        const double Perk=Attention*(.57+.43*S*Look)+Exam*(.25+.35*S);
        const double Angle=.03*FMath::Sin(3.*Time+S)+.28*Flick*(1.-Drowsy)+.12*Mood+.18*Happy-.42*Flinch
            +.24*Perk-.32*Drowsy+.09*C.Effort*FMath::Sin(2.*C.Phase-.73+S*.35);
        const FCalfFrame Ear=Head.Child({-9,S*70.,21.},Along({-.18-.35*Flinch+.32*Perk-.21*C.Effort,S,Angle+.06}));
        Shape(Ear,{{0,12,16,Cocoa},{21,15,23,Cocoa,2},{41,17,25,Cocoa,4,4*S},
            {62,15,22,Coffee,6,9*S},{78,10,14,Coffee,9,13*S},{90,2,2,Coffee,12,15*S}});
        Shape(Ear,{{15,3,7,Rose,15},{29,5,14,Rose,17,2*S},{49,5,18,Blush,19,6*S},
            {64,4,14,Blush,20,10*S},{81,1,2,Honey,19,14*S}},12);
        // Layered horn sheaths lighten through the bend and darken at the tip.
        Shape(Head.Child({-22,53.*S,38}),{{0,23,22,Coffee},{7,24,24,Cocoa,-2,7*S},
            {12,23,24,Honey,-4,15*S},{14,24,23,Butter,-5,18*S},{16,22,22,Honey,-6,21*S},
            {21,21,22,Butter,-9,29*S},{24,20,20,Honey,-10,33*S},{27,20,20,Horn,-11,37*S},
            {35,17,17,Horn,-12,46*S},{43,14,13,Milk,-12,52*S},
            {54,10,9,Butter,-9,57*S},{65,7,6,Honey,-2,59*S},
            {76,4,3,Cocoa,7,58*S},{85,.7,.8,Coffee,18,55*S}},28);

        // Dark, wide-set eyes set in the cheek. The lid follows the orbital
        // rim and the horizontal pupil tracks the hand under the lid.
        const FCalfFrame Eye=Head.Child({70,44.*S,14.},FRotator(14,32.*S,6.*S).Quaternion());
        Oval(Eye.Child({-5,0,0}),{12,25,19},Cocoa,26);
        Oval(Eye,{10.5,21,14.5*Open+1.6},Ink,24);
        Oval(Eye.Child({2,0,0}),{10,19,14*Open},{196,154,107},24);
        const double Focus=FMath::Clamp(27.*Look-13.*NeckYaw,-26.,26.)-S*(14.+Exam*5.)+1.2*FMath::Sin(Time*2.7);
        const double Pitch=FMath::Clamp(20.*C.LookPitch-8.*NeckPitch-7.*Exam,-17.,17.);
        const FCalfFrame Iris=Eye.Child({2,0,0},FRotator(Pitch*Open,Focus,0).Quaternion());
        Oval(Iris.Child({7.,0,0}),{5,16,14*Open},Ink,20);
        Oval(Iris.Child({8.,0,-.7*Open}),{5.2,14.5,12.7*Open},{166,99,39},20);
        Oval(Iris.Child({10.,0,.4*Open}),{4.3,11.5,8.2*Open},Ink,20);
        Oval(Iris.Child({13.,-4.,5.1*Open}),{1.7,2.9*Open,2.8*Open},FColor::White,12);
        Oval(Iris.Child({13.,3.,-4.1*Open}),{1.1,1.3*Open,1.2*Open},Milk,10);
        const double Arch=12.*Open+3.+Exam*(1.8-S*1.6);
        const double Inner=6.*Mad-5.*Flinch-2.*Happy;
        const FCalfFrame Lid=Eye.Child({0,0,0},Along({0,S,0}));
        Shape(Lid,{{-24,2,2,Cocoa,-5,2*S},{-17,5,4,Coffee,3,(-Arch*.55+Inner)*S},
            {-7,6,6,Coffee,5,(-Arch*.94+Inner*.5)*S},{3,6,6,Coffee,5,-Arch*S},
            {14,5,5,Coffee,3,(-Arch*.7-2.*Mad)*S},{24,1,1,Cocoa,-5,-2*S}},14);
        Shape(Lid,{{-22,1,1,Cocoa,-4,2*S},{-12,4,4,Coffee,4,Arch*.79*S},
            {1,4,4,Coffee,5,Arch*S},{11,3,4,Coffee,3,Arch*.85*S},
            {21,1,2,Cocoa,-3,1*S}},12);
    }

    // The lower jaw pivots below the cheek. Keep the lip centred at the
    // feeding target while letting the chin and tongue drop independently.
    const double Chew=1.-FMath::SmoothStep(1.,1.6,Time-C.MealTime);
    const double Gap=FMath::Max(Voice*16.,FMath::Max(Browse,Chew)*(6.+5.5*FMath::Sin(14.*Time)));
    Shape(Skull,{{23,22,40,Butter,42},{57,20,52,Milk,48+Gap*.25},
        {83,17,45,Milk,49+Gap*.49},{108,14,42,Butter,54+Gap*.72},
        {128,12,39,Butter,57+Gap*.85},{140,8,30,Rose,58+Gap*.92},
        {146,3,14,Mouth,57+Gap}},28);
    Oval(Head.Child({115,0,-52.-Gap*.43}),{34,45,8.+Gap*.56},Mouth,30);
    Oval(Head.Child({124,0,-57.-Gap*.78}),{18,30,4.},Rose,20);
    Shape(Head.Child({114,0,-34}),{{-22,18,30,Mouth},{-19,28,44,Mouth},
        {-15,35,51,Rose},{-8,39,55,{152,94,83}},{1,41,55,Blush},
        {10,39,53,{204,144,122}},{18,32,49,Blush},{23,25,40,Butter},{26,10,25,Butter}},44);
    for (double S:{-1.,1.})
    {
        const FCalfFrame Nose=Head.Child({148,28.*S,-31.},FRotator(9.,23.*S,31.*S).Quaternion());
        const double Flare=1.+.055*FMath::Sin(2.42*Time)+.14*Voice;
        Oval(Nose,{4.2,14.*Flare,10.5*Flare},Rose,20);
        Oval(Nose.Child({2.,0,0}),{3.5,12.*Flare,8.*Flare},Mouth,18);
        Oval(Nose.Child({3.4,0,1.}),{2.6,10.*Flare,6.*Flare},Ink,16);
        Oval(Nose.Child({3.2,-2.*S,8.6}),{1.,4.7,1.1},{232,182,154},12);
        for (int32 J=0;J<6;++J)
        {
            const double T=J*2.4+S;
            const double Y=S*(10.+6.*FMath::Sin(T)),Z=8.*FMath::Cos(T);
            const double X=154.-.007*Y*Y-.021*Z*Z;
            Oval(Head.Child({X,Y,-33.+Z}),{1.2,1.3,1.1},J%3 ? Blush : Butter,8);
        }
    }

    // A layered forelock with a common sweep. Unequal lengths, curled
    // ends and staggered roots break up the outline across the forehead.
    for (int32 I=0;I<27;++I)
    {
        const double T=FMath::Sin(2.4*I+.24),D=T*T;
        const double Gather=FMath::Sin(1.11*I+.35);
        const double Curl=FMath::Sin(4.09*I)+.08*FMath::Sin(2.42*Time+I);
        const double Tip=92.-22.*D+9.*Gather;
        const double Width=3.5+1.8*Curl;
        const double Side=30.*T;
        const double Rise=8.*D+3.*Gather;
        const FColor Strand=Mix(Milk,Butter,.37+.32*Curl);
        Shape(Skull.Child({-70.+Rise,Side-9.,-21.}),{
            {-12,4,Width,Butter},{8,10,Width*1.6,Strand,-3,1},
            {25,9,Width*1.8,Strand,-3,6.+4.*Curl},{43,8,Width*1.5,Strand,2,18.+5.*Curl},
            {Tip-17.,5,Width,Strand,14.+6.*Gather,23.+7.*Curl},
            {Tip-7.,3,Width*.62,Strand,24.+9.*Gather,20.+9.*Curl},
            {Tip,.5,.5,Butter,34.+12.*Gather,16.+12.*Curl}},10);
    }
}

FVector FCalfVisual::Draw(AEdenIsland& Island,const FEdenCalf& C,double Voice)
{
    if (!Surface) Surface=MakeShared<FCalfSurface>();
    FCalfSurface& G=*Surface;
    G.bBuild=!G.Mesh.IsValid();
    if (G.bBuild)
    {
        G.Triangles.Reset();
        G.Colors.Reset();
        G.Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        G.Mesh->SetMobility(EComponentMobility::Movable);
        G.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        G.Mesh->SetCanEverAffectNavigation(false);
        G.Mesh->SetCastShadow(true);
        G.Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
    }
    G.P.Reset();
    G.N.Reset();
    G.Parts.Reset();
    const FQuat Rotation=FRotator(0,C.Yaw,0).Quaternion();
    G.Animate(C);
    G.Body(Island.Grid,Rotation,C);
    G.StartHead=G.P.Num();
    const double Bob=C.Walk*4.2*FMath::Cos(2.*C.Phase-.8);
    const double Nod=1.6*FMath::Sin(2.42*C.Time)+Bob*.56+G.Browse*2.2*FMath::Sin(8.*C.Time);
    const double Flinch=FMath::Square(FMath::Min(0.,C.Touch));
    const double Happy=FMath::Max(0.,C.Touch);
    const double Recoil=-C.Recoil*Flinch;
    const double Exam=C.Grasp.Active() ? C.Grasp.Inspect : 0.;
    const double Tilt=G.NeckPitch*(C.Close ? 7. : 13.)-10.*G.Drowsy-3.*G.Browse
        +(C.Grasp.Active() ? 6.*C.Grasp.Crouch+3.*C.Grasp.Release-22.*Exam : 0.);
    const FRotator Pose(1.+Nod+3.*C.Mood+10.*Happy-8.*Flinch+Voice*5.+Tilt-4.*C.Effort,
                        G.NeckYaw*(14.+6.*G.Attention)+3.*C.Walk*FMath::Sin(C.Phase)+23.*Recoil,
                        1.8*FMath::Sin(1.38*C.Time)+G.NeckYaw*(4.+5.*G.Attention)-Happy*10.+Recoil*13.+5.*G.Drowsy+Exam*8.);
    G.Face(G.Chest.Child({32.+12.*Happy-24.*Flinch+C.Lean*8.,-3.*C.Walk*FMath::Cos(C.Phase)+Recoil*18.+C.Look*Happy*9.,
             440.+Bob+Nod-6.*Flinch-3.*C.Tension},Pose.Quaternion()),C,Voice);
    G.Mesh->SetWorldTransform(FTransform(Rotation,C.Feet,FVector(C.Scale)));
    if (G.bBuild)
    {
        G.UV.Init(FVector2D(-1.,0.),G.P.Num());
        G.Mesh->CreateMeshSection(0,G.P,G.Triangles,G.N,G.UV,G.Colors,{},false);
        G.Mesh->RegisterComponent();
    }
    else G.Mesh->UpdateMeshSection(0,G.P,G.N,G.UV,G.Colors,{});
    return G.CastHand;
}

bool FCalfVisual::Hit(FVector Eye,FVector Ray,double& Depth,bool& Pettable) const
{
    Pettable=false;
    if (!Surface || !Surface->Mesh.IsValid() || Depth<=0.) return false;
    const auto& G=*Surface;
    const auto& World=G.Mesh->GetComponentTransform();
    const FVector Origin=World.InverseTransformPosition(Eye);
    // Keep the inverse scale in the direction so t stays in world units.
    const FVector Dir=World.InverseTransformVector(Ray);
    bool HitAny=false;
    for (const auto& Part:G.Parts)
    {
        const FVector Segment=Dir*Depth;
        if (!FMath::LineBoxIntersection(Part.Box,Origin,Origin+Segment,Segment)) continue;
        for (int32 I=Part.First;I<Part.Last;I+=3)
        {
            const int32 Index=G.Triangles[I];
            const FVector A=G.P[Index];
            const FVector E1=G.P[G.Triangles[I+1]]-A,E2=G.P[G.Triangles[I+2]]-A;
            const FVector Cross=Dir^E2;
            const double Det=E1|Cross;
            if (FMath::Abs(Det)<1.e-9) continue;
            const FVector Offset=Origin-A;
            const double U=(Offset|Cross)/Det;
            if (U<0. || U>1.) continue;
            const FVector Other=Offset^E1;
            const double V=(Dir|Other)/Det;
            if (V<0. || U+V>1.) continue;
            const double T=(E2|Other)/Det;
            if (T<=0. || T>=Depth) continue;
            Depth=T;
            HitAny=true;
            const double Z=Origin.Z+Dir.Z*T;
            Pettable=Index>=G.StartHead || (Index<G.EndTorso && Z>145. && Z<320.);
        }
    }
    return HitAny;
}

void FCalfVisual::Clear()
{
    if (Surface && Surface->Mesh.IsValid()) Surface->Mesh->DestroyComponent();
    Surface.Reset();
}
