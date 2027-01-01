#include "HandGoods.h"
#include "CitadelModel.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "IslandGrid.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void FHandGoods::Quad(FVector A,FVector B,FVector C,FVector D,FColor Color)
{
    const FVector Normal=((B-A)^(D-A)).GetSafeNormal();
    const int32 K=P.Num();
    P.Append({A,B,C,D});
    for (int32 I=0;I<4;++I)
    {
        N.Add(Normal);
        Colors.Add(Color);
    }
    Indices.Append({K,K+2,K+1,K,K+3,K+2});
}

void FHandGoods::Plank(FVector Center,FVector X,FVector Y,double Scale,int32 Index)
{
    const FVector Z=X^Y;
    auto At=[&](double U,double V,double W) {return Center+(X*U+Y*V+Z*W)*Scale;};
    const double L=1.04-.027*(Index%4),W=.254,H=.107,B=.024;
    const FColor Cut(240,185,111),Edge(236,167,90),Grain(150,83,39);
    const FColor Wood[]={{190,112,54},{217,144,71},{198,122,55},{211,132,63}};
    const FColor Face=Wood[Index%4];
    // Two bevels catch the light; a darker underside separates adjacent layers.
    Quad(At(-L,-W+B,H),At(L,-W+B,H),At(L,W-B,H),At(-L,W-B,H),Face);
    Quad(At(-L,W,-H),At(L,W,-H),At(L,-W,-H),At(-L,-W,-H),Grain);
    for (double S:{-1.,1.})
    {
        Quad(At(S*L,S*W,-H),At(-S*L,S*W,-H),At(-S*L,S*W,H-B),At(S*L,S*W,H-B),Face);
        Quad(At(S*L,S*W,H-B),At(-S*L,S*W,H-B),At(-S*L,S*(W-B),H),At(S*L,S*(W-B),H),Edge);
        Quad(At(S*L,-S*W,-H),At(S*L,S*W,-H),At(S*L,S*W,H-B),At(S*L,-S*W,H-B),Cut);
        Quad(At(S*L,-S*W,H-B),At(S*L,S*W,H-B),At(S*L,S*(W-B),H),At(S*L,-S*(W-B),H),Cut);
        const double V=S*(.082+.017*(Index%5));
        Quad(At(-.82,V,H+.003),At(.68,V-.013,H+.003),At(.57,V+.011,H+.003),At(-.75,V+.005,H+.003),Grain);
    }
}

void FHandGoods::Kernel(FVector Center,FVector X,FVector Y,double Scale,FColor Tint)
{
    const FVector Z=X^Y;
    const int32 K=P.Num();
    for (const FVector& D:{X,Y,-X,-Y,Z,-Z})
    {
        N.Add(D);
        Colors.Add(Tint);
    }
    P.Append({Center+X*Scale*1.72,Center+Y*Scale,Center-X*Scale*1.72,
        Center-Y*Scale,Center+Z*Scale*.91,Center-Z*Scale*.91});
    for (int32 I=0;I<4;++I)
    {
        const int32 A=K+I,B=K+(I+1)%4;
        Indices.Append({A,K+4,B,A,B,K+5});
    }
}

// A tapered triangular stem stays visible from either side of the bundle.
void FHandGoods::Straw(FVector A,FVector B,double Base,double Tip,FColor Tint)
{
    const FVector Axis=(B-A).GetSafeNormal();
    const FVector X=(Axis^(FMath::Abs(Axis.Z)<.92 ? FVector::UpVector : FVector::RightVector)).GetSafeNormal();
    const FVector Y=Axis^X;
    const FVector U=Y*.8660254-X*.5,V=-X-U;
    auto Side=[&](FVector D,FVector E)
    {
        Quad(A+D*Base,A+E*Base,B+E*Tip,B+D*Tip,Tint);
    };
    Side(X,U);
    Side(U,V);
    Side(V,X);
}

void FHandGoods::Sheaf(FVector Hand,FVector Right,FVector Forward,double Size,FVector Source,
    double Gathering,double Pour,double Fill)
{
    const FVector Up=FVector::UpVector;
    const FVector Axis=(-Right+Forward*.23+Up*(.46-Pour*.75)).GetSafeNormal();
    const FVector Across=(Axis^Up).GetSafeNormal();
    const FVector Rise=Across^Axis;
    const FVector Knot=Hand+Up*(Size*.29);
    const double Strength=FMath::Sqrt(FMath::Clamp(Fill,0.,1.));
    const double R=Size*(.66+.34*Strength);
    const FColor Light(249,202,107),Golden(227,161,65),Shaded(183,109,40),StrawTip(255,221,138);
    const FColor StrawShades[]={FColor(211,153,67),FColor(193,129,46),FColor(236,185,87)};
    // Each tuft starts at a different part of the field and joins the same grip.
    constexpr int32 Stalks=18;
    for (int32 I=0;I<Stalks;++I)
    {
        const double Angle=I*2.39996323;
        const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
        const double Radius=FMath::Sqrt((I+.5)/Stalks);
        const FVector Radial=(Across*C+Rise*S)*Radius;
        const double Delay=double((I*7)%Stalks)/(Stalks-1);
        const double Phase=FMath::SmoothStep(.69*Delay,.69*Delay+.31,Gathering);
        const double Fly=4.*Phase*(1.-Phase);
        const double Fade=.001+.999*FMath::SmoothStep(0.,.26,Phase)*Strength;
        const FVector Start=Source+(Right*C+Forward*S)*(Radius*390.);
        const FVector Origin=FMath::Lerp(Start,Knot,Phase)+Up*(Fly*Size*1.35);
        const FVector Along=FMath::Lerp(Up,Axis,Phase).GetSafeNormal();
        const double Scale=R*Fade;
        const FVector Pinch=Origin+Radial*(Scale*.165);
        const FVector Cut=Origin+(Radial*.35-Along*(.75+.17*C))*Scale;
        const FVector Base=Origin+(Along*(.71+.17*S)+Radial*.51)*Scale;
        const FVector Spike=(Along+Radial*.36-Up*(.15+.09*C)).GetSafeNormal();
        const FVector Flank=(Spike^Across).GetSafeNormal();
        Straw(Cut,Pinch,.057*Scale,.045*Scale,StrawShades[I%3]);
        Straw(Pinch,Base,.045*Scale,.029*Scale,StrawShades[(I+1)%3]);
        Straw(Base,Base+Spike*(Scale*.49),.058*Scale,.019*Scale,Shaded);
        // Paired spikelets taper up a central spine. Fine awns break the silhouette.
        for (int32 J=0;J<8;++J)
        {
            const double Side=J%2 ? 1. : -1.;
            const FVector Out=Flank*Side;
            const FVector Long=(Spike+Out*.54).GetSafeNormal();
            const FVector Width=(Long^Out).GetSafeNormal();
            const FVector At=Base+(Spike*(.04+J*.056)+Out*.047)*Scale;
            const FColor Paint=J>=6 ? StrawTip : J<2 ? Golden : Light;
            Kernel(At,Long,Width,(.069-J*.0025)*Scale,Paint);
            if (J>=6) Straw(At,At+(Spike*.27+Out*.079)*Scale,.014*Scale,.002*Scale,StrawTip);
        }
    }
    const double Tie=Strength*FMath::SmoothStep(.68,1.,Gathering);
    for (int32 J=0;J<2;++J)
    {
        const FVector Mid=Knot+Axis*((J-.5)*R*.082);
        const double Width=R*Tie*.041;
        auto Rim=[&](double A) { return Mid+(Across*FMath::Cos(A)+Rise*FMath::Sin(A))*(R*Tie*.224); };
        for (int32 I=0;I<12;++I)
        {
            const FVector A=Rim(PI*I/6.),B=Rim(PI*(I+1)/6.);
            Quad(A-Axis*Width,A+Axis*Width,B+Axis*Width,B-Axis*Width,
                J ? FColor(167,89,35) : FColor(119,62,29));
        }
    }
}

void FHandGoods::Mound(const FIslandGrid& Grid,FVector Foot,double Radius)
{
    // A continuous bed of grain under the loose kernels. The crown is offset and
    // rounded; the skirt follows the terrain, including on the side of a hill.
    constexpr int32 Rings=8,Sides=28;
    constexpr double Turn=2.*UE_DOUBLE_PI;
    const auto Coord=FIslandGrid::SourceXY(Foot);
    FRandomStream Noise(FMath::RoundToInt32(Coord.X)*613+FMath::RoundToInt32(Coord.Y));
    const double Twist=Noise.FRand()*Turn;
    auto Ground=[&](FVector Point)
    {
        const auto XY=FIslandGrid::SourceXY(Point);
        return Grid.Ground(XY.X,XY.Y)*100.;
    };
    auto Face=[&](int32 A,int32 B,int32 C)
    {
        Indices.Append({A,C,B});
        const FVector Normal=(P[B]-P[A])^(P[C]-P[A]);
        N[A]+=Normal;
        N[B]+=Normal;
        N[C]+=Normal;
    };
    for (int32 J=0;J<=Rings;++J)
    {
        const double U=double(J)/Rings;
        const int32 Row=P.Num();
        for (int32 I=0;I<(J ? Sides : 1);++I)
        {
            const double A=Twist+Turn*(I+.27*(J%2))/Sides;
            const double R=U*(1.+.042*FMath::Sin(3.*A+Twist)+.025*FMath::Cos(7.*A-Twist));
            const double Crest=.69*(1.01-FMath::Sqrt(U*U+.02));
            FVector Point=Foot+FVector(R*FMath::Cos(A)+.105*Crest,.9*R*FMath::Sin(A)-.13*Crest,0.)*Radius;
            const double Relief=Ground(Point)-Foot.Z;
            Point.Z+=Relief*(.35+.65*U)+Radius*(Crest+Noise.FRandRange(-.015f,.015f));
            if (J==Rings) Point.Z=Foot.Z+Relief-.025*Radius;
            const double Light=FMath::Clamp(.99-.24*U-.43*FMath::SmoothStep(.80,1.,U)+Noise.FRandRange(-.11f,.11f),0.,1.);
            P.Add(Point);
            N.Add(FVector::ZeroVector);
            Colors.Emplace(uint8(123+131*Light),uint8(52+142*Light),uint8(13+57*Light));
        }
        if (!J) continue;
        for (int32 I=0;I<Sides;++I)
        {
            const int32 A=Row+I,B=Row+(I+1)%Sides;
            Face(J==1 ? 0 : A-Sides,A,B);
            if (J>1) Face(A-Sides,B,B-Sides);
        }
    }
    for (auto& V:N) V.Normalize();

    // Scatter real grains on the mesh, not on a plane through its centre.
    // Fixed topology lets a growing pile reuse its GPU buffers throughout a pour.
    const int32 Skin=Indices.Num();
    const FColor Shades[]={{243,163,41},{255,210,98},{201,120,31},{254,184,63},{235,149,43}};
    for (int32 K=0;K<Skin;K+=3)
    {
        const int32 A=Indices[K],B=Indices[K+1],C=Indices[K+2];
        const double U=Noise.FRandRange(.15f,.64f),V=(1.-U)*Noise.FRandRange(.14f,.88f);
        const FVector At=P[A]*U+P[B]*V+P[C]*(1.-U-V);
        const FVector Normal=(N[A]+N[B]+N[C]).GetSafeNormal();
        const double Angle=Noise.FRand()*Turn;
        const FVector Across=(Normal^FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)).GetSafeNormal();
        const double Size=Radius*Noise.FRandRange(.016f,.031f);
        Kernel(At+Normal*(Size*.18),Across^Normal,Across,Size,Shades[Noise.RandRange(0,4)]);
    }
    for (int32 I=0;I<56;++I)
    {
        const double A=I*2.39996323+Twist;
        const FVector Out(FMath::Cos(A),FMath::Sin(A),0);
        FVector At=Foot+Out*(Radius*(.94+.28*FMath::Square(Noise.FRand())));
        const double Size=Radius*Noise.FRandRange(.012f,.026f);
        At.Z=Ground(At)+Size*.42;
        Kernel(At,Out,FVector::UpVector^Out,Size,Shades[Noise.RandRange(0,4)]);
    }
}

void FHandGoods::Draw(AActor& Owner,bool bWood,int32 HeldCount,FVector Hand,double Size,
    FVector From,FVector To,double Progress,int32 MovingCount,FVector Right,FVector Forward,
    bool Harvest,const FIslandGrid* Bed)
{
    if (HeldCount+MovingCount<=0 || Size<=0.)
    {
        StillCount=0;
        if (Mesh.IsValid()) Mesh->SetVisibility(false);
        return;
    }
    if (!Mesh.IsValid())
    {
        Mesh=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(true);
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
        Mesh->RegisterComponent();
        LastShape=FIntPoint(-1,-1);
    }
    // A ground pile only changes on pickup or when a pooled slot is reused.
    const auto* Island=Bed ? Cast<AEdenIsland>(&Owner) : nullptr;
    auto* Grain=Island && Island->Citadel ? Island->Citadel->Parts[FCitadelModel::Grain].Get() : nullptr;
    const int32 Model=Grain ? 3 : Bed ? 2 : int32(bWood);
    if (!MovingCount && StillCount==HeldCount && LastShape.X==Model &&
        Hand==LastCenter && Right==LastRight && LastSize==Size) return;
    StillCount=MovingCount ? 0 : HeldCount;
    LastCenter=Hand;
    LastRight=Right;
    LastSize=Size;
    Mesh->SetVisibility(true);
    P.Reset();
    N.Reset();
    Colors.Reset();
    Indices.Reset();

    const FVector Up=FVector::UpVector;
    const double T=FMath::Clamp(Progress,0.,1.);
    const bool Receiving=FVector::DistSquared(To,Hand)<FVector::DistSquared(From,Hand);
    const double Arch=FMath::Clamp(FVector::Distance(From,To)*.14,Size*.35,Size*1.35);
    const int32 Count=HeldCount+MovingCount;
    // Pool the imported pile along with the other hand goods. Its bottom
    // follows the terrain, including the downhill side of the skirt.
    if (Grain)
    {
        const auto& Source=*Grain->GetProcMeshSection(0);
        UV.Reset();
        for (const auto& Vertex:Source.ProcVertexBuffer)
        {
            FVector V=Vertex.Position*(Size/1550.);
            const FVector2D XY=Bed->SourceXY(Hand+V);
            V.Z+=(Bed->Ground(XY.X,XY.Y)*100.-Hand.Z-.022*Size)*(1.-FMath::Clamp(V.Z/Size,0.,.6));
            P.Add(Hand+V);
            N.Add(Vertex.Normal);
            UV.Add(Vertex.UV0);
        }
        if (LastShape.X!=Model)
        {
            for (uint32 Index:Source.ProcIndexBuffer) Indices.Add(int32(Index));
            Mesh->SetMaterial(0,Grain->GetMaterial(0));
            Mesh->CreateMeshSection(0,P,Indices,N,UV,{}, {},false);
            LastShape=FIntPoint(Model,0);
        }
        else Mesh->UpdateMeshSection(0,P,N,UV,{}, {});
        return;
    }
    if (LastShape.X==3)
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
    const double Portions=double(Count)/FHandSupply::Portion;
    // Separate the silhouettes of gathered stems and loose, falling grain.
    const bool Streaming=!bWood && MovingCount>0 && !Harvest;
    if (Bed) Mound(*Bed,Hand,Size);
    else if (!bWood)
    {
        const double Fraction=double(MovingCount)/Count;
        const double Fill=Harvest ? 1. : Receiving ? 1.-Fraction*(1.-FMath::SmoothStep(.12,.97,T)) :
            1.-Fraction*FMath::SmoothStep(.03,.85,T);
        Sheaf(Hand,Right,Forward,Size,From,Harvest ? T : 1.,
            !Receiving && MovingCount ? FMath::SmoothStep(0.,.75,T) : 0.,
            Fill*FMath::Min(1.,.51+Portions*.66));
    }
    // Sample a fixed set of paths. A still hand or a paused game never jitters.
    const int32 Pieces=bWood ? FMath::Clamp(FMath::CeilToInt32(Portions*8),1,8) : Streaming ? 132 : 0;
    const int32 InFlight=Streaming ? Pieces : MovingCount>0 && bWood ?
        FMath::Clamp(FMath::RoundToInt(double(Pieces)*MovingCount/Count),1,Pieces) : 0;
    const int32 Fixed=Pieces-InFlight;
    const double Span=FMath::Min(1.,.61+.66*Portions);
    for (int32 I=0;I<Pieces;++I)
    {
        const bool Moving=I>=Fixed;
        const int32 Order=Receiving ? I-Fixed : Pieces-I-1;
        const double Delay=InFlight>1 ? double(Order)/(InFlight-1)*(bWood ? .45 : .62) : 0.;
        const double Travel=InFlight>1 ? (bWood ? .55 : .38) : 1.;
        const double Phase=Moving ? FMath::Clamp((T-Delay)/Travel,0.,1.) : 0.;
        const double U=bWood ? FMath::SmoothStep(0.,1.,Phase) :
            (Receiving ? 1.-FMath::Square(1.-Phase) : FMath::Square(Phase));
        const double Arc=4.*Phase*(1.-Phase);
        const double AtHand=Moving ? (Receiving ? U : 1.-U) : 1.;
        const double Fade=.005+.995*FMath::SmoothStep(0.,bWood ? .17 : .055,AtHand);
        const double Angle=I*2.39996323;
        const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
        const FVector Center=Moving ? FMath::Lerp(From,To,U)+Up*(Arch*Arc) : Hand;
        if (bWood)
        {
            const double Roll=.17*S*Arc,Pitch=.32*C*Arc;
            const FQuat Pose=FQuat(Up,.32+.029*S+.23*C*Arc)*FQuat(Right,Roll)*FQuat(Forward,Pitch);
            const FVector X=Pose.RotateVector(Right),Y=Pose.RotateVector(-Forward);
            const double Row=I%2 ? .279 : -.279;
            const double Height=(I/2-(Pieces-1)/2*.5)*.24;
            const FVector Offset=Y*(Pieces==1 ? 0. : Row)+Up*Height+X*(.045*C);
            Plank(Center+Offset*(Size*AtHand)+Right*(Size*.39*S*Arc),X,Y,Size*Fade,I);
        }
        else
        {
            const double V=2.*((I*89)%Pieces+.5)/Pieces-1.;
            const FVector Side=Right*C+Forward*S;
            const double Spin=Angle*3.1+Phase*6.;
            const FVector Axis=Right*FMath::Cos(Spin)+Forward*FMath::Sin(Spin);
            const FVector Cross=(Up^Axis).GetSafeNormal();
            const FVector Stream=Side*(.12+.11*V*V)+Up*(V*.23);
            const FVector Lip=Receiving ? FVector::ZeroVector :
                (-Right*.76+Up*(.57-.65*FMath::SmoothStep(0.,.75,T)))*AtHand;
            const double Visible=FMath::SmoothStep(0.,.09,Phase)*(1.-FMath::SmoothStep(.91,1.,Phase));
            Kernel(Center+(Lip+Stream*Arc)*Size,Axis,Cross,Size*.061*Span*Visible,FColor(238,175,69));
        }
    }
    if (UV.Num()!=P.Num()) UV.Init(FVector2D(-1.,0.),P.Num());
    const FIntPoint Shape(Model,Pieces);
    if (Shape!=LastShape)
    {
        Mesh->CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
        LastShape=Shape;
    }
    else Mesh->UpdateMeshSection(0,P,N,UV,Colors,{});
}
