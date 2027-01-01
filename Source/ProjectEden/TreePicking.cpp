#include "EdenIsland.h"
#include "EdenCamera.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

bool AEdenIsland::TraceTree(const FSceneItem& Item,FVector Eye,FVector Ray,double& Best) const
{
    FTransform Pose;
    if (!PickModels.IsValidIndex(Item.TreeModel) || !Item.Group->GetInstanceTransform(Item.Index,Pose,true)) return false;
    const auto& Model=PickModels[Item.TreeModel];
    // Match the material's wind in world centimetres (Tools/trees_wind.hlsl).
    const double Seconds=GetWorld()->GetTimeSeconds();
    const double T=Seconds*1.65+Item.WindPhase*UE_TWO_PI;
    const double Gust=.65+.35*FMath::Sin(.63*Seconds);
    const double Ripple=4.*FMath::Sin(3.2*T);
    TArray<FVector,TInlineAllocator<80>> Points;
    for (const auto& Vertex:Model.Vertices)
    {
        const double W=Vertex.Bend;
        const FVector Wind(19.*FMath::Sin(T-W)+Ripple,8.*FMath::Cos(1.3*T-W),-1.);
        Points.Add(Pose.TransformPosition(Vertex.Position)-Eye+Wind*(W*W*Gust));
    }

    auto Visible=[this](FVector2D UV)
    {
        if (TreeAlpha.IsEmpty()) return true;
        const FVector2D Texel=UV*AtlasSize-FVector2D(.5,.5);
        const int32 X=FMath::Clamp(FMath::FloorToInt(Texel.X),0,AtlasSize-2);
        const int32 Y=FMath::Clamp(FMath::FloorToInt(Texel.Y),0,AtlasSize-2);
        const uint8* A=TreeAlpha.GetData()+Y*AtlasSize+X;
        const double U=FMath::Clamp(Texel.X-X,0.,1.);
        const double V=FMath::Clamp(Texel.Y-Y,0.,1.);
        const double Top=FMath::Lerp(double(A[0]),double(A[1]),U);
        const double Bottom=FMath::Lerp(double(A[AtlasSize]),double(A[AtlasSize+1]),U);
        return FMath::Lerp(Top,Bottom,V)>=85.;
    };

    // Double-sided ray/triangle intersection. Preserve the depth limit on transparent hits.
    bool Hit=false;
    for (int32 I=0;I<Model.Indices.Num();I+=3)
    {
        const int32 A=Model.Indices[I], B=Model.Indices[I+1], C=Model.Indices[I+2];
        const FVector AB=Points[B]-Points[A], AC=Points[C]-Points[A];
        const FVector H=Ray^AC;
        const double Det=AB.Dot(H);
        if (FMath::Abs(Det)<1.e-8) continue;
        const FVector S=-Points[A];
        const double U=S.Dot(H)/Det;
        if (U<0. || U>1.) continue;
        const FVector Q=S^AB;
        const double V=Ray.Dot(Q)/Det;
        if (V<0. || U+V>1.) continue;
        const double Depth=AC.Dot(Q)/Det;
        if (Depth<10. || Depth>=Best) continue;
        if (!Visible(Model.Vertices[A].UV*(1.-U-V)+Model.Vertices[B].UV*U+Model.Vertices[C].UV*V)) continue;
        Best=Depth;
        Hit=true;
    }
    return Hit;
}

void AEdenCamera::ShowTreeTarget()
{
    const bool Show=bTreeMarker && Held==INDEX_NONE && !bDrag && !bChord && Island->Items.IsValidIndex(Hover) &&
        Island->Items[Hover].bTree && !Island->Items[Hover].bUprooted;
    if (!Show)
    {
        if (TreeTarget) TreeTarget->SetVisibility(false);
        return;
    }
    const auto& Item=Island->Items[Hover];
    const FVector Origin=Item.Original.GetLocation();
    if (!TreeTarget)
    {
        TreeTarget=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
        TreeTarget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        TreeTarget->SetCastShadow(false);
        TreeTarget->SetCanEverAffectNavigation(false);
        TreeTarget->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
        TreeTarget->RegisterComponent();
    }
    if (TreeTarget->GetNumSections() && TreeTarget->GetComponentLocation().Equals(Origin,.01))
    {
        TreeTarget->SetVisibility(true);
        return;
    }
    // A broken amber ring makes the depth of the selected trunk visible on slopes.
    TreeTarget->SetWorldLocation(Origin);
    const double Radius=FMath::Clamp(Item.PickExtent.Z*.36,60.,235.);
    TArray<FVector> P,N;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    for (int32 Arc=0;Arc<4;++Arc)
    for (int32 I=0;I<=12;++I)
    {
        const double Angle=(Arc+(I+1.)/14.)*UE_HALF_PI;
        const FVector Dir(FMath::Cos(Angle),FMath::Sin(Angle),0.);
        for (double Scale:{.9,1.})
        {
            FVector V=Dir*Radius*Scale;
            const auto XY=Island->Grid.SourceXY(Origin+V);
            V.Z=100.*Island->Grid.Ground(XY.X,XY.Y)-Origin.Z+4.;
            P.Add(V);
            N.Add(FVector::UpVector);
            UV.Add(FVector2D(-1.,0.));
            Colors.Add(FColor(255,222,128));
        }
        const int32 K=P.Num()-4;
        if (I) Indices.Append({K,K+2,K+1,K+1,K+2,K+3});
    }
    TreeTarget->CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
    TreeTarget->SetVisibility(true);
}
