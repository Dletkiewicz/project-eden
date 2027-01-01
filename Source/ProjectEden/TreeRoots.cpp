#include "TreeRoots.h"
#include "EdenIsland.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
// The two brown patches of the second tile in the Land1 props atlas.
FVector2D Grain(double U,double V,bool bFresh=false)
{
    return FVector2D(500.+90.*U,(bFresh ? 178. : 50.)+92.*V)/2048.;
}

FVector Radial(double Angle)
{
    return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.);
}

struct FRootGeometry
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;

    int32 Add(FVector Pos,FVector2D Tex,FColor Color=FColor::White)
    {
        N.Add(FVector::ZeroVector);
        UV.Add(Tex);
        Colors.Add(Color);
        return P.Add(Pos);
    }

    void Face(int32 A,int32 B,int32 C)
    {
        Indices.Append({A,B,C});
        const FVector Normal=((P[C]-P[A])^(P[B]-P[A])).GetSafeNormal();
        N[A]+=Normal;
        N[B]+=Normal;
        N[C]+=Normal;
    }

    void Join(int32 A,int32 B,int32 Count)
    {
        for (int32 I=0; I<Count; ++I)
        {
            const int32 J=(I+1)%Count;
            Face(A+I,A+J,B+I);
            Face(B+I,A+J,B+J);
        }
    }

    UProceduralMeshComponent* Build(AActor* Owner,const FTransform& Transform,UMaterialInterface* Material,bool bShadow)
    {
        for (auto& V:N) if (!V.Normalize()) V=FVector::UpVector;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetWorldTransform(Transform);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(bShadow);
        Mesh->CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
        Mesh->SetMaterial(0,Material);
        Mesh->RegisterComponent();
        return Mesh;
    }
};

// Tapered, kinked strands. A branch and its fork share their first bend.
void Strand(FRootGeometry& G,FVector Base,FVector Elbow,FVector Bend,FVector Tip,double Width,bool bFresh)
{
    constexpr int32 Sides=5;
    const FVector Path[]={Base,Elbow,Bend};
    const double Sizes[]={Width,Width*.62,Width*.33};
    const FVector Axis=(Tip-Base).GetSafeNormal();
    const FVector X=(Axis^FVector::UpVector).GetSafeNormal();
    const FVector Y=X^Axis;
    const int32 First=G.P.Num();
    for (int32 K=0; K<3; ++K)
    {
        for (int32 I=0; I<Sides; ++I)
        {
            const FVector D=Radial(2.*PI*I/Sides);
            G.Add(Path[K]+(X*D.X+Y*D.Y)*Sizes[K],Grain(.5+.48*D.X,K*.42,bFresh));
        }
        if (K) G.Join(First+(K-1)*Sides,First+K*Sides,Sides);
    }
    const int32 End=G.Add(Tip,Grain(.45,1.,bFresh));
    for (int32 I=0; I<Sides; ++I) G.Face(End-Sides+I,End-Sides+(I+1)%Sides,End);
}

void RootBall(FRootGeometry& G,FRandomStream& Random)
{
    // Work in root-ball radii. Flare the exposed collar into the clod.
    constexpr int32 Count=15;
    const double Heights[]={.94,.34,.06,-.25,-.68};
    const double Widths[]={.22,.42,.88,1.,.65};
    for (int32 K=0; K<5; ++K)
    {
        for (int32 I=0; I<Count; ++I)
        {
            const FVector D=Radial(2.*PI*I/Count);
            FVector Pos=D*Widths[K]*Random.FRandRange(.82f,1.14f);
            Pos.Z=Heights[K]+Random.FRandRange(-.1f,.1f)*(K ? 1. : 3.);
            G.Add(Pos,Grain(.5+.48*D.X,K<2 ? .14+K*.78 : .5+.48*D.Y,K<2));
        }
        if (K) G.Join((K-1)*Count,K*Count,Count);
    }
    const int32 Bottom=G.Add(FVector(0,0,-.89),Grain(.5,.5));
    const int32 Top=G.Add(FVector(0,0,.98),Grain(.5,.2,true));
    for (int32 I=0; I<Count; ++I)
    {
        const int32 J=(I+1)%Count;
        G.Face(Top,J,I);
        G.Face(Bottom,4*Count+I,4*Count+J);
    }
    for (int32 I=0; I<11; ++I)
    {
        const FVector D=Radial(2.*PI*(I+Random.FRandRange(-.38f,.38f))/11.);
        const FVector Side=FVector::UpVector^D;
        const double Reach=Random.FRandRange(.88f,1.57f);
        const double Curl=Random.FRandRange(-.48f,.48f);
        const FVector Base=D*.22+FVector::UpVector*Random.FRandRange(.24f,.75f);
        const FVector Elbow=D*Random.FRandRange(.79f,1.06f)+Side*Curl*.3-FVector::UpVector*Random.FRandRange(.04f,.46f);
        const FVector Bend=D*Reach+Side*Curl-FVector::UpVector*Random.FRandRange(.51f,1.05f);
        const FVector End=Bend+D*Random.FRandRange(-.25f,.2f)-Side*Curl*.6-FVector::UpVector*Random.FRandRange(.25f,.72f);
        Strand(G,Base,Elbow,Bend,End,Random.FRandRange(.105f,.226f),I%3!=0);
        const FVector Fork=Elbow+D*.21-Side*.26-FVector::UpVector*Random.FRandRange(.47f,.84f);
        Strand(G,Elbow,FMath::Lerp(Elbow,Fork,.57)+Side*.1,Fork,
            Fork+Side*Curl-FVector::UpVector*Random.FRandRange(.21f,.57f),.083,true);
        for (int32 J=0; J<3; ++J)
        {
            const FVector Hair=FMath::Lerp(Elbow,Bend,Random.FRandRange(.2f,.9f));
            const FVector Mid=Hair+Side*Random.FRandRange(-.35f,.35f)-FVector::UpVector*.26;
            Strand(G,Hair,Mid,Mid+Side*.11-D*.1-FVector::UpVector*.18,
                Mid+D*.065-FVector::UpVector*Random.FRandRange(.31f,.63f),.042,J!=1);
        }
    }
}

void Earth(FRootGeometry& G,const FIslandGrid& Grid,FVector Origin,double Radius,FRandomStream& Random)
{
    auto Ground=[&](FVector Offset)
    {
        const FVector2D XY=Grid.SourceXY(Origin+Offset);
        Offset.Z=Grid.Ground(XY.X,XY.Y)*100.-Origin.Z+2.;
        return Offset;
    };
    // Recessed dark interior, torn rim and individual bent blades on the lip.
    constexpr int32 Count=22;
    G.Add(Ground(FVector::ZeroVector),FVector2D(-1,0),FColor(46,27,19));
    for (int32 I=0; I<Count; ++I)
    {
        const FVector D=Radial(2.*PI*I/Count);
        G.Add(Ground(D*Radius*.68),FVector2D(-1,0),FColor(83,51,32));
    }
    for (int32 I=0; I<Count; ++I) G.Face(0,1+(I+1)%Count,1+I);
    // Duplicate the inner edge at the UV seam to avoid sampling unrelated atlas tiles.
    for (int32 I=0; I<Count; ++I)
    {
        const FVector D=Radial(2.*PI*I/Count);
        const FVector Inner=G.P[1+I];
        G.Add(Inner,Grain(.5+.47*D.X,.45));
    }
    for (int32 K=0; K<2; ++K)
    {
        for (int32 I=0; I<Count; ++I)
        {
            const FVector D=Radial(2.*PI*I/Count);
            FVector Pos=Ground(D*Radius*(K ? Random.FRandRange(1.15f,1.57f) : .93f));
            if (!K) Pos.Z+=Radius*Random.FRandRange(.06f,.23f);
            G.Add(Pos,Grain(.5+.47*D.X,K ? .92 : .08));
        }
        G.Join(1+(K+1)*Count,1+(K+2)*Count,Count);
    }
    for (int32 I=0; I<Count; I+=3)
    {
        const FVector Base=G.P[1+2*Count+I];
        for (int32 J=0; J<4; ++J)
        {
            const FVector D=Radial(Random.FRand()*2.*PI);
            const FVector Side=(D^FVector::UpVector)*Radius*.038;
            const FVector Start=Base+D*Radius*.08;
            const FVector End=Start+(D*.21+FVector::UpVector*Random.FRandRange(.12f,.36f))*Radius;
            const FVector2D Paint(-1.,0.);
            const int32 A=G.Add(Start-Side,Paint,FColor(76,65,30));
            G.Add(Start+Side,Paint,FColor(91,80,40));
            G.Add(End,Paint,FColor(165,162,69));
            G.Face(A,A+1,A+2);
        }
    }
}

FTransform RootPose(const FSceneItem& Item,const FTransform& Pose)
{
    return FTransform(Pose.GetRotation(),Pose.GetLocation(),FVector(FMath::Clamp(Item.PickExtent.Z*.21,24.,155.)));
}
}

void TreeRoots::Create(AActor* Owner,FSceneItem& Item)
{
    if (!Item.bTree || Item.RootMesh.IsValid()) return;
    auto* Island=Cast<AEdenIsland>(Owner);
    if (!Island) return;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove"));
    if (!Material) return;
    const FVector Origin=Item.Original.GetLocation();
    FRandomStream Random(GetTypeHash(Origin));
    FRootGeometry Roots,Soil;
    const FTransform Start=RootPose(Item,Item.Original);
    RootBall(Roots,Random);
    Earth(Soil,Island->Grid,Origin,Start.GetScale3D().X,Random);
    Item.RootMesh=Roots.Build(Owner,Start,Material,true);
    Item.SoilMesh=Soil.Build(Owner,FTransform(Origin),Material,false);
}

void TreeRoots::Pose(FSceneItem& Item,const FTransform& TreePose)
{
    if (Item.RootMesh.IsValid()) Item.RootMesh->SetWorldTransform(RootPose(Item,TreePose));
}

void TreeRoots::Clear(FSceneItem& Item)
{
    if (Item.RootMesh.IsValid()) Item.RootMesh->DestroyComponent();
    if (Item.SoilMesh.IsValid()) Item.SoilMesh->DestroyComponent();
    Item.RootMesh.Reset();
    Item.SoilMesh.Reset();
}
