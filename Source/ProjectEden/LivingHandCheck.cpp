#include "EdenCamera.h"
#include "EdenIsland.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"

// One -EdenLiving run per process. Use -UseFixedTimeStep -FPS=N as well
// as -EdenHz=N to advance the rest of the world (notably Chaos) at this rate.
void AEdenCamera::CheckLivingHand(float Seconds)
{
    struct FRun
    {
        int32 Frame=-30, Hz=60, TipSamples=0;
        bool Film=false, Valid=true;
        FString Folder;
        TArray<FVector> Idle;
        double IdleTilt=0, Finger=0, Wrist=0, Rest=0, IdleGap=0, DragGap=0;
        double HoverWeight=0, GripWeight=0, DragWeight=0, ReleaseWeight=0;
        double MaxXY=0, PixelSquares=0, MaxPixel=0, DrawTotal=0, DrawMax=0;
    };
    static FRun Run;
    if (Run.Frame==-30)
    {
        FParse::Value(FCommandLine::Get(),TEXT("EdenHz="),Run.Hz);
        Run.Film=FParse::Param(FCommandLine::Get(),TEXT("EdenFilm"));
        int32 Width=0, Height=0;
        CastChecked<APlayerController>(GetController())->GetViewportSize(Width,Height);
        if (!HandMesh || !HandRig.IsValid() || Width<2 || Height<2 ||
            (Run.Hz!=30 && Run.Hz!=60 && Run.Hz!=120))
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_LIVING FAIL check rig, viewport and EdenHz=30/60/120"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        Screen=FVector2D(Width,Height);
        if (Run.Film)
        {
            Run.Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("LivingFilm"));
            IFileManager::Get().MakeDirectory(*Run.Folder,true);
        }
    }

    Seconds=1.f/Run.Hz;
    const int32 Frame=Run.Frame++;
    const double T=double(Frame)/Run.Hz;
    auto At=[&](double Time){ return Frame==FMath::RoundToInt(Time*Run.Hz); };
    if (At(6.))
    {
        const double RMS=FMath::Sqrt(Run.PixelSquares/FMath::Max(1,Run.TipSamples));
        const bool OK=Run.Valid && Run.IdleTilt<25. && Run.Finger>.05 && Run.Wrist>1. && Run.Rest<.75 &&
            Run.HoverWeight>.9 && Run.GripWeight>.9 && Run.DragWeight>.9 && Run.ReleaseWeight<.05 &&
            Run.IdleGap>=0. && Run.IdleGap<=25. && Run.DragGap>=0. && Run.DragGap<=5. &&
            Run.TipSamples>Run.Hz && Run.MaxXY<=49. && RMS<Screen.Y*.01;
        UE_LOG(LogTemp,Display,TEXT("EDEN_LIVING %s hz=%d frames=%d fingerUnits=%.3f idleTiltDeg=%.2f wristDeg=%.2f restDeg=%.3f hover=%.3f grip=%.3f released=%.3f drag=%.3f idleCm=%.2f dragCm=%.2f n=%d maxXYcm=%.2f rmsPx=%.3f maxPx=%.3f avgDrawUs=%.2f maxDrawUs=%.2f"),
            OK ? TEXT("PASS") : TEXT("FAIL"),Run.Hz,Frame,Run.Finger,Run.IdleTilt,Run.Wrist,Run.Rest,
            Run.HoverWeight,Run.GripWeight,Run.ReleaseWeight,Run.DragWeight,Run.IdleGap,Run.DragGap,
            Run.TipSamples,Run.MaxXY,RMS,Run.MaxPixel,Run.DrawTotal/Frame,Run.DrawMax);
        FPlatformMisc::RequestExit(false);
        return;
    }

    const FVector2D Start(.485,.729), End(.705,.615), Rock(.174,.282), Drop(.34,.48);
    auto Slide=[&](FVector2D A,FVector2D B,double Begin,double Finish)
    {
        return FMath::Lerp(A,B,FMath::SmoothStep(Begin,Finish,T));
    };
    FVector2D UV;
    if (T<2.1) UV=Slide(Start,End,1.,1.6);
    else if (T<3.3) UV=Slide(End,Rock,2.1,2.8);
    else if (T<4.2) UV=Slide(Rock,Drop,3.55,4.);
    else if (T<5.) UV=Slide(Drop,Start,4.35,4.9);
    else UV=Slide(Start,FVector2D(.59,.66),5.1,5.75);
    MouseStep=Screen*UV-Pointer;
    Pointer=Screen*UV;
    if (At(5.))
    {
        TracePointer();
        BeginDrag();
        bDrag=true;
    }
    UpdatePose(Seconds);
    PinGround(Seconds);
    TracePointer();
    const FVector2D Next=Island->Grid.SourceXY(Contact)-Focus;
    if (MouseStep.IsNearlyZero() || bDrag) Offset=Next;
    Aim(Seconds,Next-Offset);
    if (At(3.3) || At(4.2))
    {
        Action(true);
        Action(false);
        Run.Valid&=(At(3.3) ? Held==TestItem && Held!=INDEX_NONE : Held==INDEX_NONE);
    }
    const double Before=FPlatformTime::Seconds();
    DrawHand(Seconds);
    const double Elapsed=(FPlatformTime::Seconds()-Before)*1.e6;
    if (FParse::Param(FCommandLine::Get(),TEXT("EdenOcclusion")))
    {
        if (Frame==-1)
        {
            // Completely hide the cursor behind an opaque surface while
            // leaving the interaction ray and ground contact undisturbed.
            const FVector Eye=GetActorLocation();
            const auto WallTransform=FTransform(GetActorQuat(),FMath::Lerp(Eye,Contact,.55),
                FVector(.10,FVector::Dist(Eye,Contact)*.003,FVector::Dist(Eye,Contact)*.003));
            auto* Wall=GetWorld()->SpawnActor<AStaticMeshActor>(WallTransform.GetLocation(),WallTransform.Rotator());
            Wall->SetActorScale3D(WallTransform.GetScale3D());
            auto* Mesh=Wall->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(false);
            Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            HandOverlay->SetMeshSectionVisible(0,false);
            HandMesh->SetRenderInMainPass(true);
            HandMesh->SetRenderInDepthPass(true);
        }
        if (At(.25)) FScreenshotRequest::RequestScreenshot(TEXT("HandOccluded.png"),false,false);
        if (At(.50))
        {
            HandMesh->SetRenderInMainPass(false);
            HandMesh->SetRenderInDepthPass(false);
            HandOverlay->SetMeshSectionVisible(0,true);
        }
        if (At(.75)) FScreenshotRequest::RequestScreenshot(TEXT("HandVisible.png"),false,false);
        if (At(.95)) FPlatformMisc::RequestExit(false);
        return;
    }
    if (Frame<0) return;
    Run.DrawTotal+=Elapsed;
    Run.DrawMax=FMath::Max(Run.DrawMax,Elapsed);
    if (HandVertices.Num()!=141)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_LIVING FAIL missing index vertex"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (!Frame) Run.Idle=HandVertices;
    if (T<1.) Run.IdleTilt=FMath::Max(Run.IdleTilt,FMath::RadiansToDegrees(ContactTilt.GetAngle()));
    // Measure changes in fingertip separation so a rigid wrist bob cannot pass.
    if (T<1.)
        for (int32 I:{0,27,50,101})
        {
            const double Baseline=FVector::Dist(Run.Idle[I],Run.Idle[75]);
            const double Separation=FVector::Dist(HandVertices[I],HandVertices[75]);
            Run.Finger=FMath::Max(Run.Finger,FMath::Abs(Baseline-Separation));
        }
    if (T>=1. && T<1.6) Run.Wrist=FMath::Max(Run.Wrist,FMath::Abs(WristRoll));
    if (At(2.1)) Run.Rest=FMath::Max(FMath::Abs(WristPitch),FMath::Abs(WristRoll));
    if (At(2.9)) TestItem=Hover;
    if (T>=2.9 && T<3.3) Run.Valid&=Hover!=INDEX_NONE && Hover==TestItem;
    if (At(4.9)) Run.ReleaseWeight=GripAlpha;

    // Measure rendered vertex 75, excluding the change of anchor in a grip.
    // The cursor ray is evaluated at this tick's camera, not last frame's.
    if (Held==INDEX_NONE && GripAlpha<.0001)
    {
        const FVector Tip=HandMesh->GetComponentTransform().TransformPosition(HandVertices[75]);
        const FVector P=GetActorTransform().InverseTransformPosition(Tip);
        const double Focal=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.)));
        const FVector2D Pixel=Screen*.5+FVector2D(P.Y,-P.Z)*(Focal/FMath::Max(.001,P.X));
        const double Error=(Pixel-Pointer).Size();
        Run.Valid&=P.X>0 && !Tip.ContainsNaN() && FMath::IsFinite(Error);
        Run.MaxXY=FMath::Max(Run.MaxXY,FVector::Dist2D(Tip,Contact));
        Run.MaxPixel=FMath::Max(Run.MaxPixel,Error);
        Run.PixelSquares+=Error*Error;
        ++Run.TipSamples;
    }

    FString ShotName;
    if (At(.8)) { Run.IdleGap=TipGap; ShotName=TEXT("LivingIdle.png"); }
    if (At(1.3)) ShotName=TEXT("LivingSweep.png");
    if (At(3.2)) { Run.HoverWeight=HoverAlpha; ShotName=TEXT("LivingHover.png"); }
    if (At(4.1)) { Run.GripWeight=GripAlpha; ShotName=TEXT("LivingGrip.png"); }
    if (At(4.8)) ShotName=TEXT("LivingRelease.png");
    if (At(5.6)) { Run.DragGap=TipGap; Run.DragWeight=DragAlpha; ShotName=TEXT("LivingDrag.png"); }
    if (Run.Film) ShotName=Run.Folder/FString::Printf(TEXT("%04d.png"),Frame);
    if (!ShotName.IsEmpty()) FScreenshotRequest::RequestScreenshot(ShotName,false,false);
}
