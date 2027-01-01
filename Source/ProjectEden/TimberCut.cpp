#include "EdenCamera.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "VillageLandscape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr double FirstCut=.48,SecondCut=.86,Stacked=1.56;
struct FSplitWood
{
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;

    void Face(FVector A,FVector B,FVector C,FVector D,FColor Color)
    {
        const int32 K=P.Num();
        const FVector Normal=((B-A)^(D-A)).GetSafeNormal();
        for (const FVector& V:{A,B,C,D})
        {
            P.Add(V);
            N.Add(Normal);
            UV.Emplace(-1.,0.);
            Colors.Add(Color);
        }
        Indices.Append({K,K+2,K+1,K,K+3,K+2});
    }

    // Long split faces, darker outer bark and pale end grain.
    void Block(FVector At,FVector X,FVector Y,FVector Z,bool Chip)
    {
        const FColor End(245,195,119),Side(164,92,42),Top(215,145,73);
        for (double S:{-1.,1.})
        {
            const FVector A=At+X*S,B=At+Y*S,C=At+Z*S;
            Face(A-Y*S-Z,A+Y*S-Z,A+Y*S+Z,A-Y*S+Z,End);
            Face(B+X*S-Z,B-X*S-Z,B-X*S+Z,B+X*S+Z,Chip ? End : Side);
            Face(C-X*S-Y,C+X*S-Y,C+X*S+Y,C-X*S+Y,Chip ? End : Top);
        }
        if (!Chip)
        {
            const FVector Line=At+Z*1.012+Y*.42;
            Face(Line-X*.94,Line+X*.73,Line+X*.88+Y*.09,Line-X*.79+Y*.053,Side);
        }
    }

    void Burst(FVector At,double Elapsed,int32 Seed)
    {
        if (Elapsed<0 || Elapsed>.57) return;
        FRandomStream R(Seed);
        for (int32 I=0;I<32;++I)
        {
            const FVector Out=FRotator(0,R.FRandRange(-180,180),0).Vector();
            const FVector Velocity=Out*R.FRandRange(240,830)+FVector::UpVector*R.FRandRange(160,720);
            const FVector Pos=At+Velocity*Elapsed-FVector::UpVector*(1450.*Elapsed*Elapsed);
            const FQuat Spin(Out^FVector::UpVector,R.FRandRange(-3,3)+Elapsed*14.);
            const double Size=(1.-FMath::SmoothStep(.25,.57,Elapsed))*R.FRandRange(6,16);
            Block(Pos,Spin.GetAxisX()*Size*2.,Spin.GetAxisY()*Size*.58,Spin.GetAxisZ()*Size*.34,true);
        }
    }
};
}

void AEdenCamera::ClearTimber()
{
    for (auto& Cut:TimberCuts)
        if (Cut.Pieces.IsValid()) Cut.Pieces->DestroyComponent();
    TimberCuts.Reset();
}

void AEdenCamera::TickTimber(double Seconds)
{
    if (!Village || bMenuOpen) return;
    for (int32 I=TimberCuts.Num()-1;I>=0;--I)
    {
        auto& Cut=TimberCuts[I];
        auto& S=*Village;
        auto& T=S.Towns[Cut.Town];
        auto& Tree=Island->Items[Cut.Item];
        const double Previous=Cut.Age;
        Cut.Age+=Seconds;
        const double Elapsed=Cut.Age;
        const auto& Store=Island->Items[T.StorageItem].Original;
        const FVector Up=FVector::UpVector;
        const FVector Along=Store.GetRotation().GetAxisY().GetSafeNormal2D();
        const FVector Across=Up^Along;
        const FVector Landing=Store.TransformPosition(T.StockTop(true,Cut.Value));
        const FVector Work=Landing+Up*380.;
        if (Previous<SecondCut)
        {
            const double U=FMath::SmoothStep(0.,FirstCut,Elapsed);
            const double Shrink=1.-FMath::SmoothStep(FirstCut,SecondCut,Elapsed);
            const double Fit=FMath::Min(1.,500./FMath::Max(1.,Tree.PickExtent.Z));
            const FQuat Rest=FQuat::FindBetweenNormals(Cut.Rotation.GetAxisZ(),Along)*Cut.Rotation;
            const FVector Center=FMath::Lerp(Cut.From,Work,U)+Up*(4.*U*(1.-U)*190.);
            const FVector Scale=Tree.Original.GetScale3D()*FMath::Lerp(1.,Fit,U)*Shrink;
            FTransform Pose(FQuat::Slerp(Cut.Rotation,Rest,U),Center,Scale);
            Pose.AddToTranslation(-Pose.TransformVector(Tree.Group->GetStaticMesh()->GetBoundingBox().GetCenter()));
            Tree.Group->UpdateInstanceTransform(Tree.Index,Pose,false,true,true);
        }
        for (const double Beat:{FirstCut,SecondCut})
            if (Soundscape && Previous<Beat && Elapsed>=Beat)
                Soundscape->Play(EEdenCue::Chop,Work,Beat==FirstCut ? .92f : 1.f,FEdenAudio::TimberOwner);
        if (Elapsed>=Stacked)
        {
            if (Cut.Pieces.IsValid()) Cut.Pieces->DestroyComponent();
            T.PendingTimber-=Cut.Value;
            T.IncomingWood-=Cut.Value;
            T.Wood+=Cut.Value;
            T.Gifted+=Cut.Value;
            T.LastDelivery=S.Time;
            S.Observe(EBeliefEvent::Wood,Landing,Cut.Value);
            if (VillageArt) VillageArt->Invalidate();
            S.Report(FString::Printf(TEXT("Dostarczono drewno   +%d"),Cut.Value));
            if (Soundscape) Soundscape->Play(EEdenCue::Gift,Landing);
            TimberCuts.RemoveAtSwap(I);
            continue;
        }
        if (Elapsed<FirstCut) continue;
        if (!Cut.Pieces.IsValid())
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Island,NAME_None,RF_Transient);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
            Mesh->RegisterComponent();
            Cut.Pieces=Mesh;
        }
        FSplitWood G;
        const double Split=FMath::SmoothStep(FirstCut,SecondCut,Elapsed);
        for (int32 K=0;K<6;++K)
        {
            const double Side=K%2 ? 1. : -1.;
            const double U=FMath::Clamp((Elapsed-SecondCut-.048*K)/.46,0.,1.);
            const double Arc=4.*U*(1.-U);
            const double V=FMath::SmoothStep(0.,1.,U);
            const double Row=K/2-1.;
            const FVector Start=Work+Along*Side*(178.+42.*Split)+Across*Row*(46.+30.*Split);
            const FVector End=Landing+Across*Row*80.+Along*(Side*155.)-Up*52.;
            const FVector At=FMath::Lerp(Start,End,V)+Up*(Arc*(135.+25.*K)+Split*(1.-V)*Row*40.);
            const FQuat Turn=FQuat(Up,Side*(.17*Split*(1.-V)+.32*Arc))*FQuat(Across,Arc*Side*.65);
            G.Block(At,Turn.RotateVector(Along)*149.,Turn.RotateVector(Across)*34.,Turn.RotateVector(Up)*22.,false);
        }
        G.Burst(Work-Along*128.,Elapsed-FirstCut,73);
        G.Burst(Work+Along*128.,Elapsed-SecondCut,221);
        Cut.Pieces->CreateMeshSection(0,G.P,G.Indices,G.N,G.UV,G.Colors,{},false);
    }
}
