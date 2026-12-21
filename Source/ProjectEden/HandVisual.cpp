#include "EdenCamera.h"
#include "EdenIsland.h"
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
    auto ReadPose=[&](const TCHAR* Name,TArray<FVector>& Pose,bool bUV=false)
    {
        const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
        if (!Data->TryGetArrayField(Name,Rows) || Rows->Num()!=141) return false;
        for (const auto& Row:*Rows)
        {
            const auto& V=Row->AsArray();
            if (V.Num()!=(bUV ? 5 : 3)) return false;
            Pose.Emplace(V[2]->AsNumber(),-V[0]->AsNumber(),V[1]->AsNumber());
            if (bUV) UV.Emplace(V[3]->AsNumber(),V[4]->AsNumber());
        }
        return true;
    };
    if (!ReadPose(TEXT("vertices"),OpenPose,true) || !ReadPose(TEXT("point"),PointPose) ||
        !ReadPose(TEXT("idle"),IdlePose) || !ReadPose(TEXT("grip"),GripPose) || !ReadPose(TEXT("drag"),DragPose) || !ReadPose(TEXT("hover"),HoverPose))
    {
        UE_LOG(LogTemp,Error,TEXT("Invalid hand poses"));
        return;
    }
    for (const auto& Value:Data->GetArrayField(TEXT("indices")))
    {
        const int32 Index=Value->AsNumber();
        if (!OpenPose.IsValidIndex(Index)) return;
        HandIndices.Add(Index);
    }
    if (HandIndices.Num()!=507) return;
    HandMesh=NewObject<UProceduralMeshComponent>(this,NAME_None,RF_Transient);
    HandMesh->SetupAttachment(RootComponent);
    HandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HandMesh->SetCastShadow(true);
    HandMesh->SetMaterial(0,Skin);
    TArray<FColor> Colors;
    for (const FVector& V:OpenPose)
    {
        const double Opacity=FMath::SmoothStep(-560.,-390.,V.Z);
        Colors.Emplace(255,255,255,FMath::RoundToInt(255.*Opacity));
    }
    HandMesh->CreateMeshSection(0,PointPose,HandIndices,{},UV,Colors,{},false);
    HandMesh->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("EDEN_HAND_MODEL vertices=%d triangles=%d"),PointPose.Num(),HandIndices.Num()/3);
}

void AEdenCamera::DrawHand(float Seconds)
{
    if (!HandMesh) return;
    const bool Carry=Held!=INDEX_NONE;
    const double Alpha=1.-FMath::Exp(-Seconds*28.);
    GripAlpha+=((Carry ? 1. : 0.)-GripAlpha)*Alpha;
    DragAlpha+=((bDrag && !Carry ? 1. : 0.)-DragAlpha)*Alpha;
    HoverAlpha+=((Hover!=INDEX_NONE && !Carry && !bDrag ? 1. : 0.)-HoverAlpha)*Alpha;
    const double Wiggle=.42+.35*FMath::Sin(GetWorld()->GetTimeSeconds()*3.);
    HandVertices.Reset();
    for (int32 I=0; I<PointPose.Num(); ++I)
    {
        FVector V=FMath::Lerp(IdlePose[I],OpenPose[I],Wiggle);
        V=FMath::Lerp(V,PointPose[I],.28);
        V=FMath::Lerp(V,HoverPose[I],HoverAlpha);
        V=FMath::Lerp(V,DragPose[I],DragAlpha);
        HandVertices.Add(FMath::Lerp(V,GripPose[I],GripAlpha));
    }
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
    FVector Target=Contact;
    if (Carry)
    {
        auto* Body=Bodies[Held].Get();
        Target=Body->GetComponentLocation()+GetActorUpVector()*Body->GetScaledSphereRadius()*.47;
    }
    const FVector Eye=GetActorLocation();
    const double Distance=FMath::Max(100.,FVector::Distance(Target,Eye));
    const FVector Sight=(Target-Eye).GetSafeNormal();
    const double Axial=Sight.Dot(GetActorForwardVector());
    const double DesiredSize=.055+.20/(1.+FMath::Pow(Distance/2500.,1.16));
    HandSize=HandSize>0 ? FMath::Lerp(HandSize,DesiredSize,1.-FMath::Exp(-Seconds*24.)) : DesiredSize;
    const double Scale=Distance*Axial*HandSize/580.;
    // Let the wrist follow motion while the index responds on the current frame.
    const FVector2D Speed=MouseStep/(Screen.Y*FMath::Max(.001f,Seconds));
    WristRoll=FMath::Lerp(WristRoll,FMath::Clamp(Speed.X*13.,-16.,16.),Alpha);
    WristPitch=FMath::Lerp(WristPitch,FMath::Clamp(Speed.Y*10.,-10.,10.),Alpha);
    const double Bottom=FMath::SmoothStep(.80,.99,Pointer.Y/Screen.Y);
    const double Right=FMath::SmoothStep(.82,.99,Pointer.X/Screen.X);
    const double Yaw=GetActorRotation().Yaw;
    const double Pitch=FMath::Clamp(-GetActorRotation().Pitch,0.,90.);
    const FQuat GroundPose=FRotator(-101.-Pitch*.14+WristPitch,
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
    const double Gap=FMath::Lerp(9.,2.,DragAlpha);
    double Raise=Gap;
    if (!Carry && Target.Z-FloorAt(Target)<50.)
    {
        for (const auto& V:HandVertices)
        {
            const FVector P=Target+Pose.RotateVector((V-Anchor)*Scale);
            Raise=FMath::Max(Raise,FloorAt(P)+2.-P.Z);
        }
    }
    Raise=FMath::Min(Raise,Gap+(1.-DragAlpha)*FMath::Min(15.,Scale*54.))*(1.-GripAlpha);
    const FVector Tip=Target+FVector::UpVector*Raise;
    TipGap=Tip.Z-FloorAt(Tip);
    const FVector Location=Tip-Pose.RotateVector(Anchor*Scale);
    HandMesh->SetWorldTransform(FTransform(Pose,Location,FVector(Scale)));
}
