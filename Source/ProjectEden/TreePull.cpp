#include "EdenCamera.h"
#include "EdenIsland.h"
#include "TreeRoots.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ShapeComponent.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"

FVector AEdenCamera::GripOffset() const
{
    const auto* Body=Bodies[Held].Get();
    const auto& Item=Island->Items[Held];
    if (!Item.bTree) return GetActorUpVector()*(HalfHeight(Body)*GripTop);
    return Body->GetUpVector()*(Item.PickExtent.Z*.19);
}

void AEdenCamera::PullTree(float Seconds,FVector Target)
{
    auto& Item=Island->Items[Held];
    auto* Body=Bodies[Held].Get();
    PullTime=FMath::Min(TreeCarryTime,PullTime+Seconds);
    // Keep the trunk planted while the hand closes. One quick lift, no recoil.
    if (PullTime<TreeBreakTime) return;
    if (!Item.bUprooted)
    {
        Item.bUprooted=true;
        if (Soundscape) Soundscape->Play(EEdenCue::Uproot,Item.Original.GetLocation());
        TreeRoots::Create(Island,Item);
        ScatterSoil(Held);
    }
    const FVector Rest=Item.Original.TransformPosition(Item.Group->GetStaticMesh()->GetBoundingBox().GetCenter());
    const double Progress=(PullTime-TreeBreakTime)/(TreeCarryTime-TreeBreakTime);
    const double Follow=FMath::SmoothStep(.18,1.,Progress);
    FVector P=FMath::Lerp(Rest,Target,Follow);
    const double LiftAlpha=FMath::SmoothStep(0.,.79,Progress);
    P.Z=FMath::Lerp(Rest.Z,FMath::Lerp(Rest.Z+CarryHeight*100.,Target.Z,Follow),LiftAlpha);
    if (!Body->IsSimulatingPhysics())
    {
        // Clear the ground vertically before enabling swept movement.
        Body->SetWorldLocation(FVector(Rest.X,Rest.Y,P.Z));
        if (Progress>=.18)
        {
            Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Body->SetSimulatePhysics(true);
            Body->SetEnableGravity(false);
        }
    }
    if (Body->IsSimulatingPhysics())
    {
        Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
        Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        Body->SetWorldLocationAndRotation(P,Item.Original.GetRotation(),true,nullptr,ETeleportType::TeleportPhysics);
    }
    UpdateLooseMesh(Held);
}

// A single transient mesh batches the short-lived clods.
void AEdenCamera::ScatterSoil(int32 Index)
{
    const auto& Item=Island->Items[Index];
    auto* Mesh=NewObject<UProceduralMeshComponent>(Island,NAME_None,RF_Transient);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetWorldLocation(Item.Original.GetLocation());
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
    Mesh->RegisterComponent();
    SoilBursts.Add(FSoilBurst{Mesh,Index,0.f});
}

void AEdenCamera::ClearSoil(int32 Index)
{
    for (int32 I=SoilBursts.Num()-1;I>=0;--I)
    {
        auto& Burst=SoilBursts[I];
        if (Burst.Index!=Index) continue;
        if (Burst.Mesh.IsValid()) Burst.Mesh->DestroyComponent();
        SoilBursts.RemoveAtSwap(I);
    }
}

void AEdenCamera::TickSoil(float Seconds)
{
    for (int32 I=SoilBursts.Num()-1;I>=0;--I)
    {
        auto& Burst=SoilBursts[I];
        Burst.Time+=Seconds;
        auto* Mesh=Burst.Mesh.Get();
        if (!Mesh || Burst.Time>.55f)
        {
            if (Mesh) Mesh->DestroyComponent();
            SoilBursts.RemoveAtSwap(I);
            continue;
        }
        const double Height=Island->Items[Burst.Index].PickExtent.Z*2.;
        const double Size=FMath::Clamp(Height*.001,.38,1.35);
        const bool First=Mesh->GetNumSections()==0;
        TArray<FVector> P,N;
        TArray<FVector2D> UV;
        TArray<FColor> Colors;
        TArray<int32> Faces;
        FRandomStream Random(7283+Burst.Index);
        for (int32 J=0;J<12;++J)
        {
            const double ParticleAge=Burst.Time-Random.FRandRange(0.f,.045f);
            const double T=FMath::Max(0.,ParticleAge);
            const double A=Random.FRand()*UE_TWO_PI;
            const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
            const double R=Random.FRandRange(.45f,1.f);
            FVector Center=Out*Size*R*(53.+T*295.);
            Center.Z=Size*(10.+(165.+135.*R)*T)-490.*T*T;
            const auto XY=Island->Grid.SourceXY(Mesh->GetComponentLocation()+Center);
            const double Gap=Center.Z+Mesh->GetComponentLocation().Z-100.*Island->Grid.Ground(XY.X,XY.Y);
            const double Fade=FMath::SmoothStep(0.,.04,ParticleAge)*FMath::SmoothStep(-2.,22.,Gap)*(1.-FMath::SmoothStep(.29,.5,T));
            const double Width=Size*Random.FRandRange(8.f,19.f)*Fade;
            const FQuat Spin=FQuat(Out,T*13.)*FQuat(FVector::UpVector,A+T*5.);
            const FVector Shape(1.,.82,.68);
            const int32 Base=P.Num();
            for (const FVector V:{FVector(1,0,0),FVector(0,1,0),FVector(-1,0,0),FVector(0,-1,0),FVector(0,0,1),FVector(0,0,-1)})
            {
                P.Add(Center+Spin.RotateVector(V*Shape)*Width);
                N.Add(Spin.RotateVector(V));
                if (!First) continue;
                UV.Add(FVector2D(545.+V.X*42.,96.+V.Y*42.)/2048.);
                Colors.Add(FColor::White);
            }
            if (First) for (int32 K=0;K<4;++K)
            {
                const int32 B=Base+K,C=Base+(K+1)%4;
                Faces.Append({B,Base+4,C,C,Base+5,B});
            }
        }
        if (First) Mesh->CreateMeshSection(0,P,Faces,N,UV,Colors,{},false);
        else Mesh->UpdateMeshSection(0,P,N,{},{},{});
    }
}
