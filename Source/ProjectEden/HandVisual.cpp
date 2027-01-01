#include "EdenCamera.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "CitadelModel.h"
#include "HandContact.h"
#include "HandRig.h"
#include "Components/SphereComponent.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonSerializer.h"
#include "Materials/MaterialInterface.h"

void AEdenCamera::LoadHand()
{
    FString Text;
    TSharedPtr<FJsonObject> Data;
    auto* Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Hand.M_Hand"));
    if (!Skin || !FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Local/Hand.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Data) || !Data)
    {
        UE_LOG(LogTemp,Error,TEXT("Missing hand data or skin. Run Prepare."));
        return;
    }
    TArray<FVector2D> UV;
    auto Rig=MakeShared<FEdenHandRig>();
    if (!Rig->Load(*Data))
    {
        UE_LOG(LogTemp,Error,TEXT("Missing or invalid hand rig. Re-run Tools/hand.py and package again."));
        return;
    }
    TArray<FColor> Colors;
    for (const auto& Row:Data->GetArrayField(TEXT("vertices")))
    {
        const auto& V=Row->AsArray();
        if (V.Num()!=5) return;
        UV.Emplace(V[3]->AsNumber(),V[4]->AsNumber());
        const double Opacity=FMath::SmoothStep(-560.,-390.,V[1]->AsNumber());
        Colors.Emplace(255,255,255,FMath::RoundToInt(255.*Opacity));
    }
    if (UV.Num()!=Rig->Skin.Num()) return;
    for (const auto& Value:Data->GetArrayField(TEXT("indices")))
    {
        const int32 Index=Value->AsNumber();
        if (!UV.IsValidIndex(Index)) return;
        HandIndices.Add(Index);
    }
    if (HandIndices.Num()!=507) return;
    HandMesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    HandMesh->SetupAttachment(RootComponent);
    HandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HandMesh->SetCastShadow(true);
    HandMesh->SetRenderInMainPass(false);
    HandMesh->SetRenderInDepthPass(false);
    HandMesh->SetMaterial(0,Skin);
    HandRig=Rig;
    Rig->Evaluate(0.,FVector2D::ZeroVector,0.,0.,0.,FVector::ZeroVector,HandVertices);
    HandMesh->CreateMeshSection(0,HandVertices,HandIndices,{},UV,Colors,{},false);
    HandMesh->RegisterComponent();

    HandOverlay=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    HandOverlay->SetupAttachment(RootComponent);
    HandOverlay->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HandOverlay->SetCastShadow(false);
    HandOverlay->SetMaterial(0,Skin);
    HandOverlay->CreateMeshSection(0,HandVertices,HandIndices,{},UV,Colors,{},false);
    HandOverlay->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("EDEN_HAND_MODEL vertices=%d triangles=%d"),HandVertices.Num(),HandIndices.Num()/3);
}

void AEdenCamera::DrawHand(float Seconds)
{
    TickTimber(Seconds);
    if (!HandMesh) return;
    ShowTreeTarget();
    auto* Shrine=Island->Citadel.Get();
    const bool CastArt=Shrine && Shrine->HasCasting();
    auto* Spell=Village && CastArt && !(Calf && Calf->Close) && Village->Magic.Aiming() ? &Village->Magic : nullptr;
    const bool Stock=Village && Village->Supply.Busy();
    const bool Carry=Stock || Held!=INDEX_NONE || (Village && Village->Held>=0);
    HandTime+=Seconds;
    if (Village)
    {
        auto& M=Village->Magic;
        M.AdvanceChargePulse(Seconds,Village->Praying);
        M.DismissAge=Carry || bDrag || (Calf && Calf->Close) ? 1. : FMath::Min(1.,M.DismissAge+Seconds);
    }
    const auto* Dismissal=Village && Village->Magic.Dismissing() ? &Village->Magic : nullptr;
    const double AgeOut=Dismissal ? Dismissal->DismissAge : 1.;
    const double Lower=Dismissal && Dismissal->DismissScale>0. && CastArt ? 1.-FMath::SmoothStep(.05,.46,AgeOut) : 0.;
    auto Follow=[Seconds](double& Value,double Target,double Rate)
    {
        Value+=(Target-Value)*(1.-FMath::Exp(-Rate*Seconds));
        if (FMath::Abs(Value-Target)<.00001) Value=Target;
    };
    Follow(PourPose,Spell && Spell->Pouring() ? 1. : 0.,12.);
    const bool Tree=Held!=INDEX_NONE && Island->Items[Held].bTree;
    const bool Pull=Tree && PullTime<TreeCarryTime;
    if (Pull) GripAlpha=FMath::SmoothStep(0.,TreeBreakTime,PullTime);
    else if (Spell) Follow(GripAlpha,Spell->Pouring() ? .74 : .86,18.);
    else if (Lower>0.) Follow(GripAlpha,.86*(1.-FMath::SmoothStep(.02,.23,AgeOut)),26.);
    else if (Stock)
    {
        const auto& H=Village->Supply;
        const double Open=H.bGiving ? FMath::SmoothStep(.05,.70,H.Progress()) : 0.;
        Follow(GripAlpha,.91-.68*Open,18.);
    }
    else if (Calf && Calf->Close)
        Follow(GripAlpha,Calf->Hovered ? .11+.18*FMath::Max(0.,Calf->Touch) : 0.,24.);
    else if (Calf && Calf->Holding()) Follow(GripAlpha,.82,22.);
    else Follow(GripAlpha,Carry ? 1. : 0.,Carry ? 19. : 25.);
    Follow(DragAlpha,bDrag && !Carry ? 1. : 0.,29.);
    Follow(HoverAlpha,(Hover!=INDEX_NONE || (Village && Village->Hover>=0) || (Calf && Calf->Hovered)) && !Carry && !bDrag ? 1. : 0.,19.);
    const FVector2D Speed=MouseStep/(Screen.Y*FMath::Max(.001f,Seconds));
    Follow(WristRoll,FMath::Clamp(Speed.X*13.,-16.,16.),16.);
    Follow(WristPitch,FMath::Clamp(Speed.Y*10.,-10.,10.),18.);
    Follow(CameraWeights.X,Edge==1 || bChord ? 1. : 0.,18.);
    Follow(CameraWeights.Y,Edge==2 ? 1. : 0.,18.);
    Follow(CameraWeights.Z,FMath::Min(1.,FMath::Abs(DesiredArm-Arm)*8./FMath::Max(1.,Arm)),16.);
    HandRig->Evaluate(HandTime,FVector2D(WristRoll/16.,WristPitch/10.),HoverAlpha,
        DragAlpha,GripAlpha,CameraWeights,HandVertices);
    HandNormals.SetNum(HandVertices.Num());
    for (auto& N:HandNormals) N=FVector::ZeroVector;
    for (int32 I=0; I<HandIndices.Num(); I+=3)
    {
        int32 A=HandIndices[I], B=HandIndices[I+1], C=HandIndices[I+2];
        FVector Normal=(HandVertices[C]-HandVertices[A])^(HandVertices[B]-HandVertices[A]);
        HandNormals[A]+=Normal;
        HandNormals[B]+=Normal;
        HandNormals[C]+=Normal;
    }
    for (auto& N:HandNormals) N.Normalize();
    HandMesh->UpdateMeshSection(0,HandVertices,HandNormals,{},{},{});
    HandOverlay->UpdateMeshSection(0,HandVertices,HandNormals,{},{},{});
    // During pickup, carry and wind-up the visual grip follows the actual
    // object. The first frame after release already uses the raw pointer.
    FVector Target=Stock ? SupplyGrip() : Contact;
    const FVector Eye=GetActorLocation();
    if (Spell || Lower>0.)
    {
        // Raise the grasp above the aiming point without changing the trace.
        const double Depth=FVector::Distance(Spell && Spell->Hot<0 ? Spell->Aim : Contact,Eye);
        const double Height=Shrine->Cast.Raise*100.;
        const double Range=FMath::Max(100.,Depth-FMath::Min(Depth*.24,Height));
        const EMiracle Kind=Spell ? Spell->Selected : Dismissal->Dismissed;
        const double LiftHand=FMath::Min((Kind==EMiracle::Heal ? .145 : .097)+.077*PourPose,.79*Pointer.Y/Screen.Y);
        const FVector Raised=Eye+Ray*Range+GetActorUpVector()*(Range*LiftHand);
        Target=Spell ? Raised : FMath::Lerp(Contact,Raised,Lower);
    }
    if (Village && (Stock || !SupplyMeshes.IsEmpty() || Village->Supply.Piles.Num() || Village->Magic.Pouring())) DrawSupply();
    if (Held!=INDEX_NONE)
    {
        const auto* Body=Bodies[Held].Get();
        Target=Body->GetComponentLocation()+GripOffset();
        if (Pull) Target=FMath::Lerp(ReachFrom,Target,FMath::SmoothStep(0.,TreeBreakTime,PullTime));
    }
    const double Distance=FMath::Max(100.,FVector::Distance(Target,Eye));
    const FVector Sight=(Target-Eye).GetSafeNormal();
    const double Axial=Sight.Dot(GetActorForwardVector());
    // Both distant references occupy about 2.2% of the viewport height.
    // The projected silhouette changes with pitch. Compensate at the
    // panorama angle without tying the hand to a particular resolution.
    const double FarSize=.0215+.0045*FMath::SmoothStep(35.,65.,-GetActorRotation().Pitch);
    const double BaseSize=FarSize+.137/(1.+FMath::Pow(Distance/1370.,2.65));
    const double DesiredSize=Calf && Calf->Close ? .108 : Stock ? FMath::Max(.073,BaseSize) :
        FMath::Lerp(BaseSize,FMath::Clamp(BaseSize,.109,.143),Spell ? 1. : Lower);
    HandSize=HandSize>0 ? FMath::Lerp(HandSize,DesiredSize,1.-FMath::Exp(-Seconds*24.)) : DesiredSize;
    const double Scale=Distance*Axial*HandSize/580.;
    const double Bottom=FMath::SmoothStep(.80,.99,Pointer.Y/Screen.Y);
    const double Right=FMath::SmoothStep(.82,.99,Pointer.X/Screen.X);
    const double Yaw=GetActorRotation().Yaw;
    const double Pitch=FMath::Clamp(-GetActorRotation().Pitch,0.,90.);
    const FQuat GroundPose=FRotator(-101.-Pitch*.14+WristPitch+HoverAlpha*26.,
        Yaw-14.+WristRoll+Right*70.,WristRoll*.4).Quaternion();
    const FQuat GripPoseRotation=FRotator(-Pitch-62.,Yaw,-12.).Quaternion();
    FQuat Pose=FQuat::Slerp(GroundPose,GripPoseRotation,GripAlpha);
    if (AgeOut<.46)
    {
        const double Flick=FMath::Sin(AgeOut*(2.*UE_DOUBLE_PI/.46))*(1.-AgeOut/.46);
        Pose=FQuat(GetActorForwardVector(),.42*Flick)*Pose;
    }
    Pose=FQuat(GetActorForwardVector(),FMath::DegreesToRadians(Bottom*125.*(1.-GripAlpha)))*Pose;
    const FVector Anchor=Calf && Calf->Close ? HandVertices[75] : FMath::Lerp(HandVertices[75],FVector(185,142,-182),GripAlpha);
    // Keep the contact point at the actual world hit. Only lift for terrain
    // under the moving palm, not as a fraction of camera distance.
    const auto& Grid=Island->Grid;
    auto FloorAt=[&](FVector Point)
    {
        const auto XY=Grid.SourceXY(Point);
        return 100.*FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y));
    };
    HandMesh->SetCastShadow(Distance<22000. && (Carry || Target.Z-FloorAt(Target)<250.));
    const FVector Tip=Calf && Calf->Close ? Target : FHandContact::Solve(Grid,HandVertices,Anchor,Target,Eye,Scale,
        DragAlpha,Carry ? 1. : GripAlpha,Seconds,ContactTilt,Pose);
    HandTip=Tip;
    TipGap=Tip.Z-FloorAt(Tip);
    const FVector Location=Tip-Pose.RotateVector(Anchor*Scale);
    HandMesh->SetWorldTransform(FTransform(Pose,Location,FVector(Scale)));
    // Uniform scaling about the eye preserves every projected vertex.
    // Keep the visual cursor just beyond the default 10 cm near plane.
    const double Depth=FVector::DotProduct(Location-Eye,GetActorForwardVector());
    const double Foreground=FMath::Clamp(18./FMath::Max(18.,Depth),0.,1.);
    HandOverlay->SetWorldTransform(FTransform(Pose,Eye+(Location-Eye)*Foreground,FVector(Scale*Foreground)));
    if (CastArt && Village)
    {
        auto& M=Village->Magic;
        const double Now=Village->Time+Village->Accumulator;
        const bool Food=(Dismissal ? M.Dismissed : M.Selected)==EMiracle::Food;
        const double Bend=Food ? FMath::Lerp(.15,double(Shrine->Cast.Tilt),PourPose) : 0.;
        const FQuat Turn=FQuat(FVector::ForwardVector,-Bend);
        const FVector Center=Tip-GetActorRightVector()*(Scale*(Food ? 82. : 147.))-GetActorUpVector()*(Scale*134.);
        const double Part=Dismissal ? (M.DismissScale>0. ? M.DismissScale : 1.) : .72+.28*M.Remaining();
        const double ModelScale=(Spell || Dismissal ? Scale*Foreground : 0.)*(Food ? 1.13 : 1.38)*Part;
        const FVector Object=Eye+(Center-Eye)*Foreground;
        const FVector At=Dismissal ? FMath::Lerp(HandOverlay->Bounds.Origin,Object,Lower) : Object;
        const FTransform Grip(GetActorQuat()*Turn,At,FVector(ModelScale));
        if (Spell && Food) M.Spout=Grip.TransformPosition(FVector(0,120,145));
        if (M.Pouring()) M.LastSpout=M.Spout;
        // Reuse the imported healing shell without touching the player's
        // held model, last cast, or mana. A fresh player heal takes priority.
        if (Calf && Calf->Lessons.LastCast==EMiracle::Heal && Calf->Time-Calf->Lessons.CastAt<Shrine->Cast.Fade &&
            (M.Effect!=EMiracle::Heal || Now-M.CastAt>=Shrine->Cast.Fade))
        {
            auto Display=M;
            Display.Effect=EMiracle::Heal;
            Display.Origin=Calf->Lessons.Target;
            Display.CastAt=Now-(Calf->Time-Calf->Lessons.CastAt);
            Shrine->DrawHeld(Display,Grip,Eye,Now);
        }
        else Shrine->DrawHeld(M,Grip,Eye,Now);
    }
}
