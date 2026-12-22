#include "EdenCamera.h"
#include "EdenIsland.h"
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
    if (!HandMesh) return;
    const bool Carry=Held!=INDEX_NONE;
    HandTime+=Seconds;
    auto Follow=[Seconds](double& Value,double Target,double Rate)
    {
        Value+=(Target-Value)*(1.-FMath::Exp(-Rate*Seconds));
        if (FMath::Abs(Value-Target)<.00001) Value=Target;
    };
    Follow(GripAlpha,Carry ? 1. : 0.,Carry ? 19. : 25.);
    Follow(DragAlpha,bDrag && !Carry ? 1. : 0.,29.);
    Follow(HoverAlpha,Hover!=INDEX_NONE && !Carry && !bDrag ? 1. : 0.,19.);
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
    FVector Target=Contact;
    if (Carry)
    {
        const auto* Body=Bodies[Held].Get();
        Target=Body->GetComponentLocation()+GetActorUpVector()*Body->GetScaledSphereRadius()*GripTop;
    }
    const FVector Eye=GetActorLocation();
    const double Distance=FMath::Max(100.,FVector::Distance(Target,Eye));
    const FVector Sight=(Target-Eye).GetSafeNormal();
    const double Axial=Sight.Dot(GetActorForwardVector());
    // Both distant references occupy about 2.2% of the viewport height.
    // The projected silhouette changes with pitch. Compensate at the
    // panorama angle without tying the hand to a particular resolution.
    const double FarSize=.0215+.0045*FMath::SmoothStep(35.,65.,-GetActorRotation().Pitch);
    const double DesiredSize=FarSize+.137/(1.+FMath::Pow(Distance/1370.,2.65));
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
    Pose=FQuat(GetActorForwardVector(),FMath::DegreesToRadians(Bottom*125.*(1.-GripAlpha)))*Pose;
    const FVector Anchor=FMath::Lerp(HandVertices[75],FVector(185,142,-182),GripAlpha);
    // Keep the contact point at the actual world hit. Only lift for terrain
    // under the moving palm, not as a fraction of camera distance.
    const auto& Grid=Island->Grid;
    auto FloorAt=[&](FVector Point)
    {
        const auto XY=Grid.SourceXY(Point);
        return 100.*FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y));
    };
    HandMesh->SetCastShadow(Distance<22000. && (Carry || Target.Z-FloorAt(Target)<250.));
    const FVector Tip=FHandContact::Solve(Grid,HandVertices,Anchor,Target,Eye,Scale,
        DragAlpha,Carry ? 1. : GripAlpha,Seconds,ContactTilt,Pose);
    TipGap=Tip.Z-FloorAt(Tip);
    const FVector Location=Tip-Pose.RotateVector(Anchor*Scale);
    HandMesh->SetWorldTransform(FTransform(Pose,Location,FVector(Scale)));
    // Uniform scaling about the eye preserves every projected vertex.
    // Keep the visual cursor just beyond the default 10 cm near plane.
    const double Depth=FVector::DotProduct(Location-Eye,GetActorForwardVector());
    const double Foreground=FMath::Clamp(18./FMath::Max(18.,Depth),0.,1.);
    HandOverlay->SetWorldTransform(FTransform(Pose,Eye+(Location-Eye)*Foreground,FVector(Scale*Foreground)));
}
