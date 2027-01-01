#include "TempleArt.h"
#include "CitadelModel.h"
#include "EdenIsland.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"

namespace TempleArt
{
const FColor Stone(150,137,118),Lime(195,181,160),Umber(77,65,56),Basalt(72,69,67);
const FColor Brick(122,104,86),Iron(49,44,41),Shadow(25,21,21),Slate(91,83,78);
const FColor Red(184,25,20),Ember(255,60,28),Maroon(77,14,16),Copper(146,89,55);
const FVector Up=FVector::UpVector;
constexpr double Circle=2.*UE_DOUBLE_PI;

FVector Radial(double Angle)
{
    return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0);
}

FColor Shade(FColor Paint,double Value)
{
    auto Channel=[Value](uint8 C){return uint8(FMath::Clamp(C*Value,0.,255.));};
    return FColor(Channel(Paint.R),Channel(Paint.G),Channel(Paint.B));
}

// Each stone face has its own normals. The gradients bake a little contact shading
// into the deep eaves, between courses and under the heads of the buttresses.
struct FStonework
{
    TArray<FVector> P,N;
    TArray<int32> Indices;
    TArray<FColor> Colors;

    void Quad(FVector A,FVector B,FVector C,FVector D,FColor Bottom,FColor Top)
    {
        const FVector Normal=((D-A)^(B-A)).GetSafeNormal();
        const int32 I=P.Num();
        P.Append({A,B,C,D});
        N.Append({Normal,Normal,Normal,Normal});
        Colors.Append({Bottom,Top,Top,Bottom});
        Indices.Append({I,I+1,I+2,I,I+2,I+3});
    }

    struct FCourse { double R,Z; FColor Paint; };

    void Turn(std::initializer_list<FCourse> Profile,int32 Count=36)
    {
        const FCourse* Row=Profile.begin();
        for (;Row+1<Profile.end();++Row)
        {
            const FCourse& A=Row[0];
            const FCourse& B=Row[1];
            for (int32 I=0;I<Count;++I)
            {
                const FVector U=Radial(Circle*I/Count),V=Radial(Circle*(I+1)/Count);
                const double Tint=1.+.035*FMath::Sin(I*19.7+A.Z);
                Quad(U*A.R+Up*A.Z,U*B.R+Up*B.Z,V*B.R+Up*B.Z,V*A.R+Up*A.Z,
                    Shade(A.Paint,Tint),Shade(B.Paint,Tint));
            }
        }
    }

    // Stagger the vertical joints and leave a continuous dark mortar bed behind them.
    void Blocks(double R0,double R1,double Base,double Height,int32 Count,double Phase,FColor Paint)
    {
        Turn({{R0-11,Base,Umber},{R1-11,Base+Height,Basalt}},Count*2);
        for (int32 I=0;I<Count;++I)
        {
            const double A=(I+Phase)*Circle/Count,B=A+Circle/Count;
            const FVector X=Radial(A+.003),Y=Radial(B-.003);
            const FColor Block=Shade(Paint,.96+.115*FMath::Sin(I*17.65+Base));
            const FCourse Profile[]={{R0-12,Base,Umber},{R0,Base+6,Shade(Block,.78)},
                {R1,Base+Height-6,Block},{R1-12,Base+Height,Shade(Block,1.08)}};
            for (int32 J=0;J<3;++J)
            {
                const auto& L=Profile[J];
                const auto& H=Profile[J+1];
                Quad(X*L.R+Up*L.Z,X*H.R+Up*H.Z,Y*H.R+Up*H.Z,Y*L.R+Up*L.Z,L.Paint,H.Paint);
            }
        }
    }

    // Horizontal cross sections of an individual pier, lintel, tread or curved fin.
    struct FCut { double Radius,Z,Depth,Width; FColor Paint; };
    void Carve(FVector X,std::initializer_list<FCut> Profile,double Lateral=0)
    {
        const FVector Y=Up^X;
        auto Rim=[&](const FCut& S,int32 I)
        {
            return X*(S.Radius+(I==0 || I==1 ? S.Depth : -S.Depth))+
                Y*(Lateral+(I==1 || I==2 ? S.Width : -S.Width))+Up*S.Z;
        };
        for (auto Cut=Profile.begin();Cut+1<Profile.end();++Cut)
        {
            const auto& L=Cut[0];
            const auto& H=Cut[1];
            for (int32 I=0;I<4;++I)
            {
                const int32 J=(I+1)%4;
                const double Tint=I==0 ? 1. : I==2 ? .72 : .85;
                Quad(Rim(L,I),Rim(H,I),Rim(H,J),Rim(L,J),Shade(L.Paint,Tint),Shade(H.Paint,Tint));
            }
        }
        const FCut& First=*Profile.begin();
        const FCut& Last=*(Profile.end()-1);
        Quad(Rim(First,0),Rim(First,1),Rim(First,2),Rim(First,3),First.Paint,First.Paint);
        Quad(Rim(Last,0),Rim(Last,3),Rim(Last,2),Rim(Last,1),Last.Paint,Last.Paint);
    }

    void Inlay(FVector X,double R,double Z,double Width,double Height,FColor Paint)
    {
        const FVector O=X*R+Up*Z,Y=(Up^X)*Width;
        Quad(O-Y,O+Up*Height,O+Y,O-Up*Height,Shade(Paint,.74),Paint);
    }

    UProceduralMeshComponent* Upload(AEdenIsland& Island,FVector Origin,bool CastShadow)
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(CastShadow);
        Mesh->SetWorldLocation(Origin);
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
        TArray<FVector2D> UV;
        UV.Init(FVector2D(-1.,0.),P.Num());
        Mesh->CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
        Mesh->RegisterComponent();
        return Mesh;
    }
};

// Wedge-shaped voussoirs, with individual reveals rather than painted windows.
void Arch(FStonework& G,FVector X,double R,double Z,double Bore,double Rim,double Depth,int32 Count)
{
    const FVector Origin=X*R+Up*Z,Y=Up^X;
    for (int32 I=0;I<Count;++I)
    {
        const double A=UE_DOUBLE_PI*I/Count,B=UE_DOUBLE_PI*(I+1)/Count;
        const FVector U=Y*FMath::Cos(A)+Up*FMath::Sin(A);
        const FVector V=Y*FMath::Cos(B)+Up*FMath::Sin(B);
        const bool Key=2*I==Count-1;
        const double Outer=Rim+(Key ? 14. : 0.);
        const FVector O=Origin+X*(Key ? 13. : 3.*FMath::Cos(I*6.86));
        const FColor Face=Key ? Lime : Shade(Stone,1.02+.11*FMath::Sin(I*4.3+R));
        G.Quad(O+U*Bore,O+V*Bore,O+V*Outer,O+U*Outer,Shade(Face,.83),Face);
        G.Quad(O+U*Bore,O-X*Depth+U*Bore,O-X*Depth+V*Bore,O+V*Bore,Umber,Shadow);
        G.Quad(O+U*Outer,O+V*Outer,O-X*Depth+V*Outer,O-X*Depth+U*Outer,Face,Slate);
        if (Key)
            for (const FVector& Edge:{U,V})
                G.Quad(O+Edge*Bore,O+Edge*Outer,O-X*17.+Edge*Outer,O-X*17.+Edge*Bore,Brick,Stone);
    }
}

// Continuous shaded ambulatory, framed by an outer rhythm of paired half-columns.
void Gallery(FStonework& G,double Radius,double Floor,double Height,int32 Bays)
{
    const double Half=UE_DOUBLE_PI/Bays,Span=FMath::Sin(Half)*Radius;
    const double Front=Radius*FMath::Cos(Half)+40.;
    const double Bore=Span*.69,Spring=Floor+Height-Span;
    const double Top=Floor+Height,Inner=Radius-183.;
    G.Turn({{Inner,Floor-6,Shadow},{Inner,Spring-32,Umber},{Inner,Top,Shadow},
            {Radius+20,Top,Umber},{Radius+42,Top+19,Stone},{Radius+48,Top+41,Lime},
            {Radius+16,Top+54,Brick},{Radius+14,Top+68,Slate}},Bays*4);
    for (int32 I=0;I<Bays;++I)
    {
        const FVector X=Radial(Circle*I/Bays),Y=Up^X;
        const FVector Pier=Radial(Circle*I/Bays+Half);
        G.Carve(Pier,{{Radius,Floor-1,70,Span*.47,Umber},{Radius,Floor+31,72,Span*.46,Stone},
            {Radius,Floor+52,54,Span*.34,Lime},{Radius,Spring-47,48,Span*.29,Brick},
            {Radius,Spring-35,65,Span*.42,Stone},{Radius,Spring,68,Span*.46,Lime}});
        // A small engaged shaft catches sunlight at the leading edge of each pier.
        G.Carve(Pier,{{Radius+54,Floor+49,17,Span*.19,Brick},{Radius+50,Spring-38,17,Span*.16,Stone}});
        const FVector Recess=X*(Inner+9.);
        G.Quad(Recess-Y*45.+Up*Floor,Recess-Y*45.+Up*Spring,Recess+Y*45.+Up*Spring,
            Recess+Y*45.+Up*Floor,Iron,Shadow);
        // Spandrels close the spaces between adjacent arch extrados.
        for (int32 J=0;J<10;++J)
        {
            const double A=UE_DOUBLE_PI*J/10.,B=UE_DOUBLE_PI*(J+1)/10.;
            auto Foot=[&](double T)
            {
                return X*(Front-22.)+Y*(Span*FMath::Cos(T))+Up*(Spring+Span*.80*FMath::Sin(T));
            };
            const FVector L=Foot(A),H=Foot(B);
            G.Quad(L,H,H+Up*(Top-H.Z),L+Up*(Top-L.Z),Brick,Slate);
        }
        Arch(G,X,Front,Spring,Bore,Span*.94,116.,11);
        G.Inlay(Pier,Radius+23,Top-57,24,39,Iron);
    }
    const double Rail=Radius+27.;
    G.Blocks(Rail,Rail,Top+67,83,Bays*2,.5,Brick);
    G.Turn({{Rail,Top+150,Slate},{Rail+17,Top+158,Stone},{Rail+24,Top+174,Lime},
        {Rail+12,Top+186,Stone},{Inner-80,Top+186,Slate}},Bays*4);
}

void Portal(FStonework& G,FVector X)
{
    G.Carve(X,{{1337,100,26,220,Shadow},{1337,541,26,220,Shadow},
        {1337,703,26,150,Shadow},{1337,780,26,11,Shadow}});
    // Weathered planks follow the curved head. Iron bands and raised bosses on both leaves.
    for (int32 I=0;I<12;++I)
    {
        const double L=(I-5.5)*34.,Z=536.+FMath::Sqrt(208.*208.-L*L);
        G.Carve(X,{{1366,121,6,16,Iron},{1366,Z,6,16,Shade(Umber,.79+.13*FMath::Cos(I*2.7))}},L);
    }
    for (const double Sign:{-1.,1.})
    {
        G.Carve(X,{{1340,113,116,76,Umber},{1340,166,115,74,Stone},
            {1340,192,103,54,Lime},{1340,484,102,53,Stone},
            {1340,507,119,70,Lime},{1340,538,121,69,Brick}},Sign*260.);
        G.Carve(X,{{1376,126,6,8,Iron},{1376,735,6,8,Iron}},Sign*12.);
        for (const double H:{212.,475.})
        {
            G.Carve(X,{{1376,H,8,95,Iron},{1376,H+21,8,95,Slate}},Sign*112.);
            for (const double Side:{63.,152.})
                G.Carve(X,{{1387,H+4,6,6,Brick},{1387,H+17,6,6,Copper}},Sign*Side);
        }
    }
    Arch(G,X,1450,538,206,316,230,17);
    G.Inlay(X,1390,357,64,114,Iron);
    G.Inlay(X,1391,357,48,88,Copper);
    G.Inlay(X,1392,357,32,63,Maroon);
    G.Inlay(X,1393,357,9,38,Ember);
    for (int32 I=0;I<6;++I)
    {
        const double D=1710.-I*63.,H=21.*(I+1),W=316.-I*10.;
        G.Carve(X,{{D,-88,32,W,Umber},{D,H-5,32,W,Stone},{D,H,27,W-4,Lime}});
    }
}

// The cloth is pleated across its width, with a woven border and a pointed cut.
void Standard(FStonework& G,FVector X)
{
    G.Carve(X,{{1361,915,33,122,Iron},{1361,936,34,122,Copper}});
    auto Cloth=[&](int32 U,int32 V)
    {
        const double S=(U-6.)/6.,T=V/6.;
        return X*(1384.+16.*FMath::Sin(U*1.6+T*.6)+T*44.)+
            (Up^X)*(S*105.+7.*T*T)+Up*(920.-T*(513.-FMath::Abs(S)*99.));
    };
    for (int32 I=0;I<12;++I)
    for (int32 J=0;J<6;++J)
    {
        const double Light=.86+.19*FMath::Sin(I*1.6+J*.1);
        const FColor Dye=Shade(I==0 || I==11 ? Maroon : Red,Light);
        G.Quad(Cloth(I,J+1),Cloth(I,J),Cloth(I+1,J),Cloth(I+1,J+1),Dye,Shade(Dye,J==0 ? .56 : 1.));
    }
}

void BuildSanctuary(FStonework& G)
{
    G.Turn({{1560,-660,Shadow},{1540,-22,Umber},{1520,13,Stone},{1490,24,Slate},
        {1450,24,Umber},{1426,70,Brick},{1412,83,Lime},{1370,88,Stone},
        {1360,125,Slate},{1300,125,Umber}},72);
    for (int32 I=0;I<10;++I)
        G.Blocks(1320-I*12,1308-I*12,125+I*79,79,42,.5*(I%2),I<2 ? Brick : Stone);
    G.Turn({{1200,915,Umber},{1237,926,Iron},{1250,945,Brick},{1320,971,Stone},
        {1360,985,Slate},{1364,1027,Lime},{1330,1040,Stone},{1040,1040,Slate}},72);
    for (int32 I=0;I<10;++I)
    {
        const FVector X=Radial(Circle*(I+.5)/10.);
        G.Carve(X,{{1430,-214,199,147,Umber},{1430,105,192,145,Brick},
            {1430,124,201,156,Stone},{1430,155,203,158,Lime},
            {1425,181,173,124,Brick},{1367,427,147,98,Stone},
            {1275,768,122,89,Brick},{1263,786,130,101,Stone},
            {1263,816,131,101,Lime},{1239,837,112,86,Slate},
            {1220,915,101,73,Stone},{1205,975,92,68,Brick}});
        G.Carve(X,{{1592,180,17,51,Slate},{1504,414,16,45,Brick},{1392,766,13,31,Lime}});
        G.Inlay(X,1418,748,36,51,Iron);
        G.Inlay(X,1420,748,19,30,Red);
        if (I!=0 && I!=5) Standard(G,Radial(Circle*I/10.));
    }
    Portal(G,FVector(-1,0,0));
    Portal(G,FVector(1,0,0));
    Gallery(G,1260,1040,449,22);
    G.Blocks(1214,1059,1675,153,36,0.,Slate);
    G.Turn({{1059,1828,Umber},{1086,1836,Stone},{1089,1850,Lime},{781,1850,Slate}},72);
    Gallery(G,998,1850,389,18);
    G.Blocks(947,778,2425,110,30,0.,Slate);
    G.Turn({{778,2535,Umber},{808,2540,Stone},{805,2550,Lime},{521,2550,Slate}},60);
    Gallery(G,730,2550,333,14);
    // Staggered courses of warm, weathered roof tile converge at the brazier.
    for (int32 I=0;I<7;++I)
        G.Blocks(723-I*80,643-I*80,3069+I*66,66,42-I*4,.5*(I%2),I%2 ? Slate : Basalt);
    for (int32 I=0;I<14;++I)
    {
        const FVector Ray=Radial(Circle*(I+.5)/14.);
        G.Carve(Ray,{{724,3067,21,24,Iron},{726,3090,22,22,Brick},{159,3557,14,9,Stone}});
    }
    G.Turn({{155,3528,Iron},{188,3548,Brick},{190,3574,Lime},{137,3587,Umber},
        {141,3636,Slate},{184,3651,Brick},{183,3683,Stone},{149,3696,Maroon},
        {118,3687,Red},{69,3711,Ember},{0,3711,FColor(255,176,98)}},28);
}
}

void FTempleArt::Clear()
{
    if (!bImported && Shrine.IsValid()) Shrine->DestroyComponent();
    if (Light.IsValid()) Light->DestroyComponent();
    Shrine.Reset();
    Radiance.Reset();
    Light.Reset();
    LastIntensity=-1;
}

void FTempleArt::Draw(AEdenIsland& Island,FVector Center,double PowerFraction,double Seconds,int32 Worshippers)
{
    if (!Shrine.IsValid() || !Light.IsValid() || Shrine->GetOwner()!=&Island)
    {
        Clear();
        bImported=Island.Citadel.IsValid();
        if (bImported)
        {
            Shrine=Island.Citadel->Parts[FCitadelModel::Tower];
            BeaconZ=Shrine->Bounds.GetBox().Max.Z-Center.Z;
        }
        else
        {
            TempleArt::FStonework Building;
            TempleArt::BuildSanctuary(Building);
            Shrine=Building.Upload(Island,Center,true);
            BeaconZ=3710.;
        }
        auto* Glow=NewObject<UPointLightComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetCastShadows(false);
        Glow->SetUseInverseSquaredFalloff(false);
        Glow->SetLightFalloffExponent(3.f);
        Glow->SetLightColor(FLinearColor(1.f,.025f,.008f));
        Glow->SetAttenuationRadius(1150.f);
        Glow->SetWorldLocation(Center+FVector(0,0,BeaconZ+110.));
        Glow->RegisterComponent();
        Light=Glow;
    }
    if (!Shrine->GetComponentLocation().Equals(Center))
    {
        Shrine->SetWorldLocation(Center);
        Light->SetWorldLocation(Center+FVector(0,0,BeaconZ+110.));
    }
    const double Fill=FMath::Clamp(PowerFraction,0.,1.);
    const double Pulse=.5+.5*FMath::Sin(Seconds*2.7);
    Brightness=.52+.28*Fill+.04*Pulse+(Worshippers>0 ? .08+.08*Pulse : 0.);
    const bool Column=Island.Citadel && Island.Citadel->HasSpells();
    const float Intensity=Column ? float(.45+Brightness) : float(2.+12.*Brightness);
    if (FMath::Abs(LastIntensity-Intensity)>.04f)
    {
        Light->SetIntensity(Intensity);
        LastIntensity=Intensity;
    }
}

// Project the beacon from the brazier. Its footprint follows camera zoom and the
// shaft foreshortens to a faint glow when viewed from above.
void FTempleArt::DrawBeacon(AHUD& Hud,APlayerController& PC)
{
    if (!Shrine.IsValid()) return;
    const FVector Origin=Shrine->GetComponentLocation()+FVector(0,0,BeaconZ);
    FVector Eye;
    FRotator Rotation;
    PC.GetPlayerViewPoint(Eye,Rotation);
    const FVector To=Origin-Eye;
    const double Depth=To|Rotation.Vector();
    if (Depth<1200. || Depth>128000.) return;
    FVector2D Start,End;
    if (!PC.ProjectWorldLocationToScreen(Origin,Start,true) ||
        !PC.ProjectWorldLocationToScreen(Origin+FVector(0,0,5050),End,true)) return;
    int32 W,H;
    PC.GetViewportSize(W,H);
    if (H<2 || Start.X<-H*.3 || Start.X>W+H*.3 || Start.Y<-H*.3 || End.Y>H*1.3) return;
    const auto* Island=Cast<AEdenIsland>(Shrine->GetOwner());
    if (!Island) return;
    // Keep ridgelines between the camera and the temple opaque.
    for (double U=180./Depth;U<.995;U+=FMath::Max(.0125,240./Depth))
    {
        const FVector At=Eye+To*U;
        const FVector2D XY=Island->Grid.SourceXY(At);
        if (At.Z<Island->Grid.Ground(XY.X,XY.Y)*100.) return;
    }
    Aura();
    const FVector2D Delta=End-Start;
    const double Scale=FMath::Min(H/5200.,1.27*H/Depth);
    const float Power=float((bImported ? .68 : 1.)*Brightness*(1.-FMath::SmoothStep(85000.,128000.,Depth)));
    const float Diameter=(bImported ? 930. : 1400.)*Scale;
    const float Length=Delta.Size();
    const float Width=(bImported ? 285. : 490.)*Scale;
    if (Length>Diameter*.6)
    {
        const float Angle=FMath::RadiansToDegrees(FMath::Atan2(Delta.X,-Delta.Y));
        const float Fade=Power*FMath::SmoothStep(.6f,1.8f,Length/Diameter);
        Hud.DrawTexture(Radiance.Get(),Start.X-Width*.5,Start.Y-Length,Width,Length,0,0,.5,1,
            FLinearColor(Fade*.75f,Fade*.022f,Fade*.011f),BLEND_Additive,1.f,false,Angle,FVector2D(.5,1));
    }
    Hud.DrawTexture(Radiance.Get(),Start.X-Diameter*.5,Start.Y-Diameter*.5,Diameter,Diameter,.5,0,.5,1,
        FLinearColor(Power*1.6f,Power*.043f,Power*.011f),BLEND_Additive);
}

UTexture2D* FTempleArt::Aura()
{
    if (!Radiance.IsValid())
    {
        // The left half is a gradual shaft, the right half a round corona.
        constexpr int32 Size=128;
        TArray64<uint8> Pixels;
        Pixels.SetNumZeroed(Size*Size*8);
        for (int32 J=0;J<Size;++J)
        for (int32 I=0;I<2*Size;++I)
        {
            const double X=(I%Size+.5)*2./Size-1.,T=(J+.5)/Size,Y=2.*T-1.;
            const double U=FMath::Max(0.,1.-X*X-Y*Y);
            const double Glow=I<Size ?
                (.41*FMath::Exp(-X*X*5.)+.59*FMath::Exp(-X*X*94.))*T*T*FMath::SmoothStep(0.,.04,1.-T) :
                U*U*(.16+.84*FMath::Exp(-8.*(1.-U)));
            const int32 Index=(J*Size*2+I)*4;
            Pixels[Index]=Pixels[Index+1]=Pixels[Index+2]=uint8(255.*Glow);
            Pixels[Index+3]=255;
        }
        Radiance.Reset(UTexture2D::CreateTransient(2*Size,Size,PF_B8G8R8A8,NAME_None,Pixels));
        Radiance->SRGB=false;
        Radiance->UpdateResource();
    }
    return Radiance.Get();
}
