#include "EdenCamera.h"
#include "EdenIsland.h"
#include "UnrealClient.h"

namespace
{
// Find two similarly sized trees on level ground without relying on fixed IDs.
// The old padded-box picker must hit the near box on both sample rays.
bool FindDepthPair(const TArray<FSceneItem>& Items,int32& Front,int32& Back)
{
    for (int32 I=1; I<Items.Num(); ++I)
    {
        const auto& A=Items[I];
        const auto& B=Items[I-1];
        if (!A.bTree || !B.bTree || A.Group!=B.Group || A.PickExtent.Z<600.) continue;
        const FVector Delta=B.Bounds.GetCenter()-A.Bounds.GetCenter();
        if (FMath::Abs(Delta.Z)>10. || !FMath::IsWithinInclusive(Delta.Size2D(),950.,1000.)) continue;
        Front=I;
        Back=I-1;
        return true;
    }
    return false;
}
}

// Run with -EdenDepth. The two fixed samples are independent of picker results.
void AEdenCamera::CheckDepth(float Seconds)
{
    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_DEPTH FAIL phase=%d reason=%s hover=%d held=%d"),TestPhase,Reason,Hover,Held);
        TestPhase=4;
        FPlatformMisc::RequestExit(false);
    };
    if (TestPhase>=4) return;
    if (TestItem==INDEX_NONE)
    {
        if (!FindDepthPair(Island->Items,TestItem,Shot)) return Fail(TEXT("missing tree pair"));
        const FVector A=Island->Items[TestItem].Bounds.GetCenter();
        const FVector B=Island->Items[Shot].Bounds.GetCenter();
        const FVector Along=(B-A).GetSafeNormal2D();
        const FVector Mid=(A+B)*.5;
        const FVector Eye=Mid-Along*3000.+(FVector::UpVector^Along)*990.+FVector::UpVector*1050.;
        SetActorLocationAndRotation(Eye,(Mid-Eye).Rotation());
        Arm=DesiredArm=(Mid-Eye).Size()*.01;
        CenterPointer();
    }

    const bool Distant=TestPhase>=2;
    const int32 Expected=Distant ? Shot : TestItem;
    const FVector Eye=GetActorLocation();
    const FVector Sample=Island->Items[Expected].Bounds.GetCenter();
    const FVector Local=GetActorTransform().InverseTransformPosition(Sample);
    const double Focal=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.)));
    Pointer=Screen*.5+FVector2D(Local.Y,-Local.Z)*(Focal/Local.X);

    const auto& Front=Island->Items[TestItem];
    const FQuat Rotation=Front.Original.GetRotation();
    const FVector Start=Rotation.UnrotateVector(Eye-Front.Bounds.GetCenter());
    const FVector Direction=Rotation.UnrotateVector(Sample-Eye);
    if (!FMath::LineBoxIntersection(FBox(-Front.PickExtent,Front.PickExtent),Start,Start+Direction,Direction))
        return Fail(TEXT("ray misses near box"));
    TracePointer();
    if (Hover!=Expected) return Fail(TEXT("wrong depth"));
    DrawHand(Seconds);
    TestTime+=Seconds;
    if (!(TestPhase%2))
    {
        if (TestTime<(Distant ? .65f : 2.f)) return;
        FScreenshotRequest::RequestScreenshot(Distant ? TEXT("DepthFar.png") : TEXT("DepthNear.png"),false,false);
        ++TestPhase;
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_DEPTH sample=%s index=%d distanceCm=%.1f"), Distant ? TEXT("far") : TEXT("near"),Hover,(Contact-Eye).Size());
    RockInput(true,true,Seconds);
    if (Held!=Expected) return Fail(TEXT("click disagrees with hover"));
    Restore();
    if (Held!=INDEX_NONE || Bodies.Contains(Expected)) return Fail(TEXT("reset"));
    TestTime=0;
    if (++TestPhase==4)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_DEPTH PASS"));
        FPlatformMisc::RequestExit(false);
    }
}
