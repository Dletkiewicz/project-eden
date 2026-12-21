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
    HandMesh->SetCastShadow(false);
    HandMesh->SetMaterial(0,Skin);
    HandMesh->CreateMeshSection(0,PointPose,HandIndices,{},UV,{},{},false);
    HandMesh->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("EDEN_HAND_MODEL vertices=%d triangles=%d"),PointPose.Num(),HandIndices.Num()/3);
}

void AEdenCamera::DrawHand(float Seconds)
{
    if (!HandMesh) return;
    const bool Carry=Held!=INDEX_NONE;
    const double Alpha=1.-FMath::Exp(-Seconds*19.);
    GripAlpha+=((Carry ? 1. : 0.)-GripAlpha)*Alpha;
    DragAlpha+=((bDrag && !Carry ? 1. : 0.)-DragAlpha)*Alpha;
    HoverAlpha+=((Hover!=INDEX_NONE && !Carry && !bDrag ? 1. : 0.)-HoverAlpha)*Alpha;
    const double Wiggle=.42+.35*FMath::Sin(GetWorld()->GetTimeSeconds()*3.);
    HandVertices.Reset();
    for (int32 I=0; I<PointPose.Num(); ++I)
    {
        FVector V=FMath::Lerp(IdlePose[I],OpenPose[I],Wiggle);
        V=FMath::Lerp(V,PointPose[I],.23);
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
        Target=Body->GetComponentLocation()+GetActorUpVector()*Body->GetScaledSphereRadius()*.72;
    }
    const FVector Eye=GetActorLocation();
    const double Distance=FMath::Max(100.,FVector::Distance(Target,Eye));
    // Keep the fingertip on the pick ray and the wrist clear of nearby slopes.
    const double Depth=FMath::Min(Distance*.67,850.);
    const double Scale=Depth*FMath::Clamp(7.8/FMath::Sqrt(Distance),.115,.225)/580.;
    FRotator Rotation=GetActorRotation();
    Rotation.Pitch-=25.+GripAlpha*37.;
    Rotation.Roll+=FMath::Clamp(MouseStep.X*.18,-7.,7.)-GripAlpha*12.;
    const double Bottom=FMath::SmoothStep(.80,.99,Pointer.Y/Screen.Y);
    Rotation.Roll+=Bottom*(Pointer.X<Screen.X*.5 ? -95. : 120.);
    FVector Anchor=HandVertices[75];
    Anchor=FMath::Lerp(Anchor,FVector(185,142,-182),GripAlpha);
    FVector Location=Eye+(Target-Eye).GetSafeNormal()*Depth-Rotation.RotateVector(Anchor*Scale);
    HandMesh->SetWorldTransform(FTransform(Rotation,Location,FVector(Scale)));
}
