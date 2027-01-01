#include "WorshipCourt.h"
#include "CitadelModel.h"
#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"

namespace EdenCourt
{
using WorshipGround::Direction;
constexpr double Radius=WorshipGround::Radius;
const FVector Up=FVector::UpVector;
const FColor Rock(143,130,110),Cap(179,166,135),Shadow(62,51,43),Mortar(87,78,69);
const FColor Iron(58,45,38),Brass(177,111,41),Gold(252,199,87),Red(186,19,12),Wine(91,13,9);
const FColor Ember(255,60,8),Hot(255,213,94),Ivory(254,226,168);
FColor Shade(FColor A,double S)
{
    auto Ch=[S](int32 V){return uint8(FMath::Clamp(V*S,0.,255.));};
    return FColor(Ch(A.R),Ch(A.G),Ch(A.B));
}

struct FMasonry
{
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<int32> I;
    void Face(FVector A,FVector B,FVector C,FVector D,FColor Low,FColor High)
    {
        const int32 J=P.Num();
        const FVector Z=((D-A)^(B-A)).GetSafeNormal();
        P.Append({A,B,C,D});
        N.Append({Z,Z,Z,Z});
        Colors.Append({Low,High,High,Low});
        I.Append({J,J+1,J+2,J,J+2,J+3});
    }

    // Carved voussoirs follow the curvature of the surrounding wall.
    void Block(double Start,double End,double R,double Depth,double Z,double H,FColor C)
    {
        // Keep the winding, including on the mirrored wing.
        if (End<Start) Swap(Start,End);
        const FVector A=Direction(Start),B=Direction(End);
        const FVector Lo=Z*Up,Hi=(Z+H)*Up;
        const double Outer=R+Depth,Inner=R-Depth;
        const FColor L=Shade(C,.77),Side=Shade(C,.65);
        Face(A*Outer+Lo,A*Outer+Hi,B*Outer+Hi,B*Outer+Lo,L,C);
        Face(B*Inner+Lo,B*Inner+Hi,A*Inner+Hi,A*Inner+Lo,L,C);
        Face(A*Outer+Hi,A*Inner+Hi,B*Inner+Hi,B*Outer+Hi,C,Shade(C,1.08));
        Face(A*Inner+Lo,A*Inner+Hi,A*Outer+Hi,A*Outer+Lo,Side,L);
        Face(B*Outer+Lo,B*Outer+Hi,B*Inner+Hi,B*Inner+Lo,Side,L);
    }

    void Turn(FVector O,double Z,double A,double H,double B,FColor Low,FColor High,int32 Count=20)
    {
        for (int32 J=0;J<Count;++J)
        {
            const FVector X=Direction(J*360./Count),Y=Direction((J+1)*360./Count);
            Face(O+X*A+Up*Z,O+X*B+Up*H,O+Y*B+Up*H,O+Y*A+Up*Z,Low,High);
        }
    }

    void Rod(FVector A,FVector B,double R,double End,FColor Tint,int32 Count=8)
    {
        FVector X,Y;
        (B-A).GetSafeNormal().FindBestAxisVectors(X,Y);
        auto Axis=[&](double K){const double T=K*2.*UE_DOUBLE_PI/Count;return X*FMath::Cos(T)+Y*FMath::Sin(T);};
        for (int32 J=0;J<Count;++J)
        {
            const FVector U=Axis(J),V=Axis(J+1);
            Face(A+U*R,B+U*End,B+V*End,A+V*R,Shade(Tint,.72),Tint);
        }
    }

    void Bead(FVector O,double R,FColor C)
    {
        for (int32 K=-3;K<3;++K)
        {
            const double T=K*UE_DOUBLE_PI/6.,U=(K+1)*UE_DOUBLE_PI/6.;
            Turn(O,R*FMath::Sin(T),R*FMath::Cos(T),R*FMath::Sin(U),R*FMath::Cos(U),Shade(C,.83),C,10);
        }
    }

    UProceduralMeshComponent* Upload(AEdenIsland& Island,FVector Origin,bool CastShadow=true)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(CastShadow);
        Part->SetWorldLocation(Origin);
        Part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
        TArray<FVector2D> UV;
        UV.Init(FVector2D(-1.,0.),P.Num());
        Part->CreateMeshSection(0,P,I,N,UV,Colors,{},false);
        Part->RegisterComponent();
        return Part;
    }
};

void BuildCourt(FMasonry& G)
{
    for (double Sign : {-1.,1.})
    {
        // Two wings framing the stairs to the tower. The open ends face the village.
        for (int32 K=1;K<8;++K)
        {
            const double A=Sign*K*18.,B=A+Sign*18.;
            const double Z=(K==7 ? 302. : 359.);
            G.Block(A,B,Radius,47,-136,Z+136,Mortar);
            G.Block(A,B,Radius,102,-155,211,Shadow);
            for (int32 Row=0;Row<5;++Row)
            {
                const double Start=55.+Row*(Z-55.)/5.;
                for (int32 J=0;J<3;++J)
                {
                    const double L=Row%2 ? (J==0 ? 0. : 4.+7.*(J-1)) : 6.*J;
                    const double H=Row%2 ? (J==2 ? 18. : 4.+7.*J) : 6.*(J+1);
                    const FColor Tint=Shade(Rock,.93+.092*FMath::Sin(Row*4.97+J*9.1+A));
                    G.Block(A+Sign*(L+.055),A+Sign*(H-.055),Radius,83.-Row,Start,(Z-55.)/5.-2.,Tint);
                }
            }
            G.Block(A,B,Radius,94,Z-2,24,Shadow);
            G.Block(A,B,Radius,107,Z+22,28,Cap);
            const double Mid=(A+B)*.5;
            for (double Side : {-1.,1.})
            {
                const double R=Radius+Side*86.;
                G.Block(Mid-.55,Mid+.55,R,4,Z*.47,76,Iron);
                G.Block(Mid-.88,Mid+.88,R,7,Z*.47-10,10,Rock);
            }
        }
        for (int32 K=1;K<=8;++K)
        {
            const double Angle=Sign*K*18.;
            const bool Seat=K==4;
            const double H=Seat ? 455. : K==8 ? 360. : 407.;
            const FVector Point=Direction(Angle)*Radius;
            const double Size=Seat ? 119. : 79.;
            G.Block(Angle-Size/30.,Angle+Size/30.,Radius,124,-128,H+128,Rock);
            G.Block(Angle-Size/23.,Angle+Size/23.,Radius,147,-100,200,Shadow);
            G.Block(Angle-Size/26.,Angle+Size/26.,Radius,131,H-53,21,Shadow);
            G.Block(Angle-Size/23.,Angle+Size/23.,Radius,141,H-32,32,Cap);
            if (Seat)
            {
                G.Turn(Point,H,105,H+43,68,Shadow,Brass);
                G.Turn(Point,H+43,68,H+76,138,Brass,Gold);
                G.Turn(Point,H+76,138,H+86,134,Iron,Gold);
                G.Turn(Point,H+86,134,H+85,1,Red,Ember);
            }
            if (K==8)
            {
                G.Rod(Point+Up*H,Point+Up*(H+420),15,9,Iron);
                G.Bead(Point+Up*(H+415),24,Gold);
                G.Rod(Point+Up*(H+432),Point+Up*(H+502),18,1,Brass);
                G.Rod(Point+Up*(H+365)+FVector(0,20*Sign,0),Point+Up*(H+365)-FVector(0,240*Sign,0),10,10,Brass);
            }
            if (K==6 || K==2)
            {
                const FVector Base=Point+Up*H;
                G.Turn(Base,0,45,64,28,Iron,Brass,12);
                G.Turn(Base,64,28,108,66,Brass,Gold,12);
                G.Turn(Base,108,66,116,1,Wine,Red,12);
                for (int32 J=0;J<6;++J)
                    G.Rod(Base+Up*116+Direction(65.*J)*27,Base+Up*(173.+30.*FMath::Cos(1.7*J)),24,1,J%2 ? Ember : Hot);
            }
        }
    }
    const FVector O=FVector::ZeroVector;
    // Inlaid approach to the central vessel, flush with the ground.
    for (int32 K=0;K<48;++K)
    {
        const double A=K*7.5;
        // Radial paving with an inset brass-and-porphyry sunburst.
        const FColor Stone=Shade(Mortar,.93+.12*FMath::Sin(K*4.34));
        G.Block(A+.08,A+7.42,339.,125.,-10.,19.,Stone);
        G.Block(A+.08,A+7.42,681.,161.,-10.,19.,Shade(Stone,1.08));
        const double Mid=A+3.75;
        const FVector L=Direction(A+.6)*531.+Up*11.,R=Direction(A+6.9)*531.+Up*11.;
        const FVector Tip=Direction(Mid)*(K%4==0 ? 826. : 669.)+Up*11.;
        const FVector Foot=Direction(Mid)*533.+Up*11.;
        if (K%2==0)
            G.Face(L,Foot,R,Tip,K%4==0 ? Red : Brass,K%4==0 ? Wine : Iron);
        G.Block(A+.04,A+7.46,949.,82.,0.,5.,Shade(Rock,1.+.10*FMath::Sin(K*4.34)));
        G.Block(A,A+7.5,855.,10.,0.,6.,Shadow);
        G.Block(A,A+7.5,1041.,10.,0.,6.,Brass);
        G.Block(A+.09,A+7.41,492.,26.,0.,10.,K%4==0 ? Brass : Shadow);
    }
    G.Turn(O,-75,214,21,214,Shadow,Cap);
    G.Turn(O,21,214,22,157,Cap,Rock);
    G.Turn(O,22,157,49,133,Mortar,Cap);
    G.Turn(O,49,133,56,86,Shadow,Iron);
    G.Turn(O,56,86,161,67,Iron,Brass);
    G.Turn(O,161,67,196,98,Shadow,Gold);
    G.Turn(O,196,98,268,203,Iron,Brass);
    G.Turn(O,268,203,293,206,Brass,Gold);
    G.Turn(O,293,206,293,182,Cap,Gold);
    G.Turn(O,293,182,207,69,Iron,Wine);
    for (int32 K=0;K<12;++K)
        G.Rod(Direction(K*30.)*102.+Up*196,Direction(K*30.)*205.+Up*272,8,7,Gold);
}

// The heart and the laden horn are solid, pickable silhouettes above the stone seats.
void MakeSign(FMasonry& G,bool Food)
{
    if (!Food)
    {
        auto Border=[](double A)
        {
            return FVector(0.,97.6*FMath::Cube(FMath::Sin(A)),
                6.*(13.*FMath::Cos(A)-5.*FMath::Cos(2*A)-2.*FMath::Cos(3*A)-FMath::Cos(4*A))+15.);
        };
        for (int32 J=0;J<40;++J)
        {
            const FVector A=Border(J*UE_DOUBLE_PI/20.),B=Border((J+1)*UE_DOUBLE_PI/20.);
            const FVector X(-48.,0,12.);
            G.Face(A,X+A*.68,X+B*.68,B,Wine,FColor(255,43,59));
            G.Face(X+A*.68,FVector(-64,0,9)+A*.01,FVector(-64,0,9)+B*.01,X+B*.68,FColor(254,39,42),FColor(255,142,107));
        }
        G.Bead(FVector(-53,-42,49),13,Ivory);
        return;
    }
    const int32 First=G.Colors.Num();
    const FVector Path[]={{0,103,10},{0,84,-36},{0,44,-62},{0,-7,-60},{0,-43,-27},{0,-58,22},{0,-51,38}};
    const double Sizes[]={3,15,28,40,52,68,76};
    for (int32 J=0;J<6;++J)
    {
        G.Rod(Path[J],Path[J+1],Sizes[J],Sizes[J+1],J%2 ? Gold : Brass,14);
        G.Bead(Path[J],Sizes[J],Gold);
    }
    G.Turn(Path[6],-8,80,11,80,Brass,Ivory);
    G.Turn(Path[6],11,80,11,0,Gold,Wine);
    G.Bead(FVector(-15,-80,64),30,Red);
    G.Bead(FVector(-13,-23,76),30,FColor(250,148,19));
    G.Bead(FVector(8,-53,93),24,FColor(169,207,47));
    G.Rod(FVector(-19,-34,78),FVector(-24,17,121),17,1,FColor(86,158,43));
    for (int32 I=First;I<G.Colors.Num();++I) G.Colors[I]=Shade(G.Colors[I],.74);
}

void MakePennant(FMasonry& G,double Side)
{
    auto Point=[&](double X,double Y){return FVector(-17.*FMath::Sin(X*.029+Y*.006),-X*Side,-Y);};
    for (int32 I=0;I<12;++I)
    {
        const double X=16+I*18.,Y=X+18.;
        const FColor Cloth=I==0 || I==11 ? Brass : Red;
        G.Face(Point(X,0),Point(X,242.-FMath::Abs(I-6)*11.),Point(Y,242.-FMath::Abs(I-5)*11.),Point(Y,0),Cloth,Shade(Cloth,.56));
    }
    const FVector O(-30.,-Side*124.,-97.);
    if (Side<0)
    {
        G.Rod(O-Up*61,O+Up*54,4,4,Gold);
        for (int32 J=0;J<3;++J)
            for (double D : {-1.,1.})
                G.Rod(O+Up*(J*28.-31.),O+Up*(J*28.+9.)+FVector(0,39.*D,0),11,3,Ivory);
    }
    else
    {
        for (int32 I=0;I<18;++I)
        {
            auto Crescent=[&](int32 J,double R)
            {
                const double T=J*UE_DOUBLE_PI/18.;
                return O+FVector(0.,32.-R*FMath::Sin(T),60.*FMath::Cos(T));
            };
            G.Face(Crescent(I,82),Crescent(I,26),Crescent(I+1,26),Crescent(I+1,82),Gold,Ivory);
        }
    }
}

void MakeTotem(FMasonry& G)
{
    const FVector O=FVector::ZeroVector;
    G.Turn(O,-1000,54,24,44,Shadow,FColor(130,65,21),12);
    for (int32 K=0;K<8;++K)
    {
        const double Z=-K*108.;
        G.Turn(O,Z-21,54,Z,55,Iron,Brass,12);
        G.Turn(O,Z,55,Z+7,49,Brass,Gold,12);
    }
    G.Turn(O,-100,72,48,93,Wine,Red,10);
    G.Turn(O,48,93,76,108,Brass,Gold,10);
    G.Turn(O,76,108,131,18,Wine,Red,10);
    G.Bead(Up*149,36,Gold);
    for (double D : {-1.,1.})
    {
        for (int32 I=0;I<4;++I)
        {
            FVector A(0,62*D,31-I*23),B(0,(246-I*29)*D,142-I*48);
            G.Rod(A,B,27,6,I%2 ? Red : Brass);
            G.Bead(B,9,Gold);
        }
        G.Bead(FVector(-83,D*39.,5.),19,Gold);
        G.Bead(FVector(-99,D*39.,4.),9,Iron);
    }
    G.Rod(FVector(-83,0,24),FVector(-149,0,-74),34,4,Gold);
}
}

void FWorshipCourt::Draw(AEdenIsland& Island,const FVillageSimulation& Sim,FVector Eye,double Now)
{
    using namespace EdenCourt;
    const auto& M=Sim.Magic;
    const FVector Center=Sim.WorshipCenter;
    const bool Imported=Island.Citadel && Island.Citadel->HasSpells();
    if (!Wall.IsValid())
    {
        if (Island.Citadel) Wall=Island.Citadel->Parts[FCitadelModel::Worship];
        else
        {
            FMasonry G;
            BuildCourt(G);
            for (auto& V:G.P)
            {
                if (V.SizeSquared2D()>FMath::Square(1500.)) continue;
                const FVector2D XY=Island.Grid.SourceXY(Center+V);
                V.Z+=Island.Grid.Ground(XY.X,XY.Y)*100.-Center.Z;
            }
            Wall=G.Upload(Island,Center);
        }
        FMasonry Pole,Fluid;
        MakeTotem(Pole);
        Totem=Pole.Upload(Island,M.PoleBase);
        if (!Imported)
        {
            Fluid.Turn(FVector::ZeroVector,0,178,4,1,Wine,Ember,36);
            for (int32 I=0;I<3;++I)
            {
                const double R=161.-I*44.;
                Fluid.Turn(FVector::ZeroVector,5,R,6,R-6.,Red,Hot,40);
            }
            for (int32 I=0;I<25;++I)
            {
                const double H=I*9.;
                const FVector O=Direction(I*137.)*(65.+48.*FMath::Sin(I*4.9))+Up*H;
                Fluid.Rod(O,O+Up*(32.-I*.6),9.-I*.24,1.,I%3 ? Ember : Gold,5);
            }
            Bowl=Fluid.Upload(Island,Center,false);
        }
        for (int32 I=0;I<4;++I)
        {
            if (Imported)
            {
                Signs[I]=Island.Citadel->Signs[I];
                continue;
            }
            FMasonry Glyph;
            MakeSign(Glyph,(I%2)==1);
            Signs[I]=Glyph.Upload(Island,M.Symbols[I],false);
        }
        for (int32 I=0;I<2;++I)
        {
            if (Island.Citadel)
            {
                Pennants[I]=Island.Citadel->Parts[FCitadelModel::Hunger+I];
                continue;
            }
            FMasonry Cloth;
            MakePennant(Cloth,I ? 1. : -1.);
            Pennants[I]=Cloth.Upload(Island,Center+Direction(I ? 144. : -144.)*Radius+Up*720.,false);
        }
        auto* Glow=NewObject<UPointLightComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetCastShadows(false);
        Glow->SetUseInverseSquaredFalloff(false);
        Glow->SetAttenuationRadius(1590.f);
        Glow->SetLightFalloffExponent(2.f);
        Glow->SetLightColor(Imported ? Island.Citadel->DanceColor : FLinearColor(1.f,.04f,.009f));
        Glow->SetWorldLocation(Center+Up*(M.BowlHeight+151.));
        Glow->RegisterComponent();
        Fire=Glow;
    }
    const double Power=FMath::Min(1.,M.Mana/M.Capacity(Sim.Praying));
    const double Pulse=FMath::Sin(Now*4.25);
    if (Imported)
    {
        Fire->SetIntensity(float(.28+1.6*Power+(Sim.Praying ? 3.2+.22*Pulse : 0.)));
        Island.Citadel->DrawLights(Sim,Eye,Now);
    }
    else
    {
        Fire->SetIntensity(float(1.7+Power*6.+(Sim.Praying ? 4.+Pulse : .48*Pulse)));
        const double Fill=Island.Citadel ? 124.+43.*Power : 259.+27.*Power;
        const double Width=(Island.Citadel ? 1.15 : .90)+.10*Power;
        Bowl->SetWorldTransform(FTransform(FQuat(Up,Now*.93),Center+Up*(Fill+3.*Pulse),
            FVector(Width,Width,.16+Power*.6+(Sim.Praying ? .53 : .0))));
    }
    Totem->SetWorldLocation(M.TotemHead(Sim.WorshipPercent));
    for (int32 K=0;K<2;++K)
    {
        const bool Need=K==0 ? Sim.WorshipHungry()>0 : Sim.WorshipResting()>0;
        if (Island.Citadel)
        {
            // Let the flag slide down its pole without detaching the cloth.
            Pennants[K]->SetWorldLocation(Island.Citadel->Mounts[K]+Up*(Need ? 463. : 210.));
            Pennants[K]->SetWorldRotation(FRotator(0.,6.*FMath::Sin(Now*2.35+K),0.));
            continue;
        }
        const double S=Need ? 1. : .38;
        Pennants[K]->SetWorldScale3D(FVector(1.,S,S));
        Pennants[K]->SetWorldRotation(FRotator(0.,7.*FMath::Sin(Now*2.35+K),0.));
    }
    for (int32 I=0;I<4;++I)
    {
        const FVector Point=M.Symbols[I]+Up*(16.*FMath::Sin(Now*2.+I));
        if (Imported)
        {
            FRotator Facing=(Point-Eye).Rotation();
            Facing.Yaw+=24.*FMath::Sin(Now*1.5+I);
            Facing.Pitch*=.65;
            Signs[I]->SetWorldTransform(FTransform(Facing,Point,FVector(M.Hot==I ? 1.12 : 1.)));
            continue;
        }
        const double Scale=(I<2 ? 1.45 : 1.15)*(M.Hot==I ? 1.21 : 1.);
        Signs[I]->SetWorldTransform(FTransform((Point-Eye).Rotation(),Point,FVector(Scale)));
    }
}
