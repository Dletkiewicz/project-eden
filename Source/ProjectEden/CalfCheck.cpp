#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "EdenMenu.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/GameViewportClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
// Keep the intermediate corners while varying timing, aspect and hand wobble.
FVector2D SignPoint(int32 Type,double U,double Height)
{
    const auto& P=FEdenCalf::Symbol(Type);
    const double Progress=FMath::Clamp((U-.07)/(.6+.048*Type),0.,1.);
    const double X=Progress*(P.Num()-1);
    const int32 I=FMath::Min(P.Num()-2,FMath::FloorToInt(X));
    const FVector2D Q=FMath::Lerp(P[I],P[I+1],X-I);
    const FVector2D Noise(.013*FMath::Sin(25.*Progress),.018*FMath::Sin(17.*Progress));
    return (Q+Noise)*FVector2D(1.,.92)*(Height*(.133+Type*.018));
}
}

void AEdenCamera::CheckCalf(float Seconds)
{
    if (!Calf)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_CALF FAIL initialization"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto& C=*Calf;
    auto& H=Village->Supply;
    auto* PC=CastChecked<APlayerController>(GetController());
    const int32 FPS=FMath::Clamp(FMath::RoundToInt(1./Seconds),30,120);
    const int32 Step=TestPhase/FPS,Frame=TestPhase%FPS;
    const int32 Last=FParse::Param(FCommandLine::Get(),TEXT("EdenCalfMinute")) ? 109 : 49;
    const double U=double(Frame)/FPS;
    const bool Finish=Step==Last && Frame==FPS-1;
    auto Project=[&](FVector Point)
    {
        const FVector D=Point-GetActorLocation();
        const double Scale=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.))*FMath::Max(1.,D|GetActorForwardVector()));
        return Screen*.5+FVector2D(D|GetActorRightVector(),-(D|GetActorUpVector()))*Scale;
    };
    if (!TestPhase)
    {
#if WITH_EDITOR
        FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        int32 W,Height;
        PC->GetViewportSize(W,Height);
        Screen=FVector2D(W,Height);
        bTestOK=CheckCalfSpeed();
        FEdenCalf Body;
        const bool Initial=Body.Hunger==0. && Body.Fatigue==0. && FMath::IsNearlyEqual(Body.BodySize,.22,1.e-6);
        for (int32 I=0;I<FPS;++I) Body.AdvanceBody(1./FPS,true,false);
        const bool Metabolism=Body.BodyTurns==10 && FMath::IsNearlyEqual(Body.Hunger,.001162/1.11,1.e-7) &&
            FMath::IsNearlyEqual(Body.Fatigue,.00154,1.e-7);
        Body.Hunger=1.;
        Body.EatGrain(132);
        const bool Half=FMath::IsNearlyEqual(Body.Hunger,.5,1.e-6);
        Body.EatGrain(FHandSupply::Portion);
        const bool Full=Body.Hunger==0. && Body.Eaten==132+FHandSupply::Portion;
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_BODY initial=%d metabolism=%d half=%d full=%d"),Initial,Metabolism,Half,Full);
        bTestOK&=Initial && Metabolism && Half && Full;
        VillageView();
        Pointer=Screen*FVector2D(.485,.729);
        bTestOK&=C.Recognize({{250,34},{157,18},{65,40},{46,91},{100,153},{156,159},{91,170},{49,222},{76,268},{197,288},{241,250}},900)==0;
        bTestOK&=C.Recognize({{216,30},{32,31},{33,116},{153,118},{34,120},{32,225},{231,229}},900)==0;
        bTestOK&=C.Recognize({{231,229},{32,225},{34,120},{153,118},{33,116},{32,31},{216,30}},900)==0;
        bTestOK&=C.Recognize({{220,25},{90,25},{32,69},{25,140},{44,192},{112,236},{223,214}},900)==-1;
        bTestOK&=C.Recognize({{170,299},{229,237},{279,158},{294,80},{255,42},{204,52},{161,99},{120,51},{65,56},{24,113},{63,206},{149,297}},900)==1;
        bTestOK&=C.Recognize({{20,13},{66,260},{109,6},{168,268},{210,19},{269,230},{327,43}},900)==2;
        bTestOK&=C.Recognize({{317,289},{29,278},{36,37},{324,48},{319,213},{103,227},{108,95},{237,105},{243,170}},900)==3;
        bTestOK&=C.Recognize({{0,0},{30,20},{50,70},{70,80},{95,100}},500)==-1;
    }
    TickVillage(Seconds);
    const FVector2D Before=Pointer;
    bool Press=false,Release=false,Down=false,Select=false,Orbit=false;
    const int32 DoubleFrame=FPS/6;
    auto Click=[&](bool Twice)
    {
        Press=Frame==1 || (Twice && Frame==1+DoubleFrame);
        Release=Frame==2 || (Twice && Frame==2+DoubleFrame);
        Down=Press;
    };
    if (Step==1 && !Frame) CalfView();
    if (Step>=2 && Step<=5)
    {
        const int32 Modes[]={0,3,1,2};
        const int32 Type=Modes[Step-2];
        // Pause inside the first arc, before curvature can activate the sound.
        const double Phase=Step==2 ? U-FMath::Clamp(U-.19,0.,.17) : U;
        Pointer=Screen*FVector2D(.658,.55)+SignPoint(Type,Phase,Screen.Y);
        if (Step==2 && U<.82) bTestOK&=C.Signs==0 && C.MagicStroke.IsEmpty();
    }
    if (Step==6 && U<.56) Pointer=Screen*FVector2D(.6+.13*FMath::Cos(12.*UE_DOUBLE_PI*U),.63);
    if (Step==7 && !Frame)
    {
        Select=true;
        TestOrigin=C.Feet;
        // Choose a clear track and look across it for the running profile.
        auto& Nav=C.Lead->Nav;
        for (int32 I=0;I<36;++I)
        {
            const FVector Axis=FRotator(0,C.Yaw+I*10.,0).Vector();
            FVector Goal=C.Feet+Axis*930.;
            Goal.Z=Nav.Ground(Goal);
            if (!Nav.Walkable(Goal) || !Nav.Clear(C.Feet,Goal)) continue;
            const FVector Middle=(C.Feet+Goal)*.5+FVector(0,0,250.);
            const FVector Eye=Middle+(Axis^FVector::UpVector)*1760.+FVector(0,0,1050.);
            double Depth=FVector::Dist(Eye,Goal);
            if (Island->TraceScenery(Eye,(Goal-Eye).GetSafeNormal(),Depth)>=0) continue;
            SetActorLocationAndRotation(Eye,(Middle-Eye).Rotation());
            TestPointer=Project(Goal);
            break;
        }
    }
    if (Step==7) { Pointer=TestPointer; Click(false); }
    if (Step==9 && !Frame) { Select=true; CalfView(); }
    if (Step>=10 && Step<=25)
    {
        const int32 Stage=(Step-10)%8;
        if (Stage==0)
        {
            if (!Frame)
            {
                C.Hunger=.67;
                H.Kind=EVillageResource::Food;
                const int32 Food=Village->Towns[0].Food;
                H.Amount=Village->TakeStock(0,H.Kind,FHandSupply::Portion);
                TestItem=C.Eaten+H.Amount;
                bTestOK&=H.Amount==FHandSupply::Portion && Food-Village->Towns[0].Food==H.Amount;
            }
            Pointer=Screen*.5;
            Press=Frame==1; Release=Frame==FPS/2; Down=Frame>=1 && Frame<FPS/2;
        }
        if (Stage==2) { Pointer=Screen*.5; Click(false); }
        if (Stage==3)
        {
            // Fast discontinuities across the screen and air strokes are inert.
            Pointer=Screen*FVector2D(U<.3 ? .13+.07*FMath::Sin(U*50.) : .46,.66);
        }
        if (Stage==5 || Stage==6)
        {
            const double T=U+Stage-5;
            if (Step<18)
                Pointer=Screen*FVector2D(.497-.045*FMath::Cos(2.*UE_DOUBLE_PI*T),.66);
            else
            {
                const double Sweep=FMath::Clamp((T-.21)/.1,0.,1.)-FMath::Clamp((T-.38)/.1,0.,1.);
                Pointer=Screen*FVector2D(.443+.112*Sweep,.65);
            }
        }
        if (Stage==7)
        {
            if (Step==17) Click(false);
            else if (!Frame)
            {
                auto* Menu=CastChecked<AEdenMenu>(PC->GetHUD());
                bTestOK&=Menu->Handle(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),EKeys::Escape,IE_Pressed,FPlatformTime::Cycles64()));
            }
        }
    }
    if (Step==26)
    {
        Pointer=Screen*.5;
        Click(false);
        // An up edge missed by viewport capture must not lock out petting.
        Release=false;
        // A short, vertical, pixel-quantized rub on the belly after a meal
        // was already scored and the camera was reopened.
        if (U>.54)
        {
            const double T=FMath::Clamp((U-.58)/.38,0.,1.);
            Pointer.Y=FMath::RoundToDouble(Screen.Y*(.62+.038*(1.-FMath::Abs(2.*T-1.))));
        }
    }
    if (Step==27) Click(false);
    if (Step==28 && !Frame) bTestOK&=CheckCalfAnchors();
    if (Step>=28 && Step<32 && C.Fixtures.IsValidIndex(Step-28))
    {
        const auto& F=C.Fixtures[Step-28];
        if (F.Item>=0)
        {
            if (!Frame)
            {
                CalfLeash(0,false);
                CalfLeash(0,true);
                C.Feet=C.Home=F.Feet;
                C.Yaw=(F.Target-F.Feet).Rotation().Yaw;
                SetActorLocationAndRotation(F.Eye,(F.Target-F.Eye).Rotation());
                Arm=FVector::Dist(F.Eye,F.Target)*.01;
                Focus=Island->Grid.SourceXY(C.Feet);
            }
            Pointer=F.Pixel;
            // Replay independent screen picks from the four reference frames.
            const int32 Slot=Step-28;
            int32 X=0,Y=0;
            if (FParse::Value(FCommandLine::Get(),*FString::Printf(TEXT("EdenCalfX%d="),Slot),X) &&
                FParse::Value(FCommandLine::Get(),*FString::Printf(TEXT("EdenCalfY%d="),Slot),Y))
            {
                Pointer=FVector2D(X,Y);
                if (!Frame)
                    UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_PICK step=%d x=%d y=%d expected=%d"),Step,X,Y,F.Item);
            }
            Click(true);
            if (Step==28 && Frame==FPS/2 && C.Lead->Curve.Num()>4)
                TestPointer=Project(C.Lead->Curve[C.Lead->Curve.Num()/2]);
            if (Step==28 && Frame>=FPS/2)
            {
                Pointer=TestPointer+FVector2D(Screen.Y*.18*FMath::Max(0.,U-.53),0.);
                Press=Frame==FPS/2; Release=Frame==FPS-2; Down=Frame<FPS-2;
            }
        }
    }
    if (Step==32)
    {
        Pointer=Project(C.Feet+FVector(0,0,335.));
        Click(false);
    }
    if (Step==33)
    {
        // Slightly curved stroke on the forehead with a pause at the turn.
        const double Reach=FMath::Clamp(U/.24,0.,1.)-FMath::Clamp((U-.45)/.24,0.,1.);
        Pointer=Screen*FVector2D(.502+.042*Reach,.246+.011*FMath::Sin(Reach*UE_DOUBLE_PI));
        Pointer.X=FMath::RoundToDouble(Pointer.X);
        Pointer.Y=FMath::RoundToDouble(Pointer.Y);
    }
    if (Step==34) Click(false);
    if (Step==35 && !Frame) { Select=true; VillageView(); }
    if (Step==35 && Frame==3) { bTestOK&=C.Holding(); Select=true; }
    if (Step==36 && C.Fixtures.IsValidIndex(0) && C.Fixtures[0].Item>=0)
    {
        const auto& F=C.Fixtures[0];
        if (!Frame)
        {
            CalfLeash(0,true);
            C.Feet=C.Home=F.Feet;
            C.Yaw=(F.Target-F.Feet).Rotation().Yaw;
            SetActorLocationAndRotation(F.Eye,(F.Target-F.Eye).Rotation());
            Focus=Island->Grid.SourceXY(C.Feet);
            Arm=FVector::Dist(F.Eye,F.Target)*.01;
        }
        Pointer=F.Pixel;
        Click(true);
    }
    // Click/drag lengths are measured by CheckCalfAnchors. Exercise the
    // resulting physical limits here with fixed radii and live animation.
    if (Step==37 && !Frame)
    {
        // Start the reel test at the fixture's verified open spot, with
        // no approach route left from the previous double-click. Otherwise
        // at low FPS the animal may already be less than 1 m from the hitch.
        C.Feet=C.Home;
        C.Path.Reset();
        C.Waypoint=0;
        C.Speed=0.;
        C.Lead->Returning=false;
        TestOrigin=C.Knot;
        C.RestLength=C.Lead->Minimum;
        TestRange=FVector::Dist2D(C.Feet,C.Knot);
    }
    if (Step==39 || Step==40)
    {
        Pointer=Project(C.Feet+FVector(0,0,320.));
        Click(false);
    }
    if (Step==41 && !Frame)
    {
        C.RestLength=C.Lead->Minimum+750.;
        C.NextIdle=C.Time;
    }
    if (Step==45 && !Frame)
    {
        CalfLeash(0,false);
        // Seat the QA fixture on a real slope with an open downhill view.
        const auto& Nav=C.Lead->Nav;
        bool Found=false;
        for (int32 I=0;I<360 && !Found;++I)
        {
            const FVector Axis=FRotator(0,137.51*I,0).Vector();
            FVector P=Village->Towns[0].Store+Axis*(2500.+I*32.);
            if (!Nav.Walkable(P)) continue;
            P.Z=Nav.Ground(P);
            const FVector Grade(Nav.Ground(P+FVector(200,0,0))-Nav.Ground(P-FVector(200,0,0)),
                Nav.Ground(P+FVector(0,200,0))-Nav.Ground(P-FVector(0,200,0)),0);
            if (Grade.Size()<100. || Grade.Size()>185.) continue;
            const FVector Look=-Grade.GetSafeNormal();
            const FVector Target=P+FVector(0,0,320.);
            const FVector Eye=Target+Look*1280.+FVector(0,0,290.);
            double Depth=FVector::Dist(Eye,Target);
            if (Island->TraceScenery(Eye,(Target-Eye).GetSafeNormal(),Depth)>=0) continue;
            C.Feet=C.Home=P;
            C.Yaw=Look.Rotation().Yaw;
            SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
            Focus=Island->Grid.SourceXY(P);
            Arm=13.;
            Found=true;
            UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_SLOPE grade=%.2f"),Grade.Size()/400.);
        }
        bTestOK&=Found;
        Pointer=Screen*.5;
    }
    if (Step==46 || Step==47) Click(false);
    if (Step==46 && U>.57)
    {
        // A single, one-way move is not a rub.
        Pointer=Screen*FVector2D(.5,.58+.17*(U-.57));
    }
    if (Step==48)
    {
        if (!Frame)
        {
            C.Hunger=0.;
            TestItem=C.Eaten;
            H.Kind=EVillageResource::Food;
            H.Amount=FHandSupply::Portion/2;
        }
        Pointer=Screen*.5;
        Press=Frame==1; Release=Frame==FPS/2; Down=Frame>=1 && Frame<FPS/2;
    }
    if (Step==49 && !Frame)
    {
        // Remove the test-only portion and resume normal stock interaction.
        H.Amount=0;
        H.Kind=EVillageResource::None;
        VillageView();
    }
    if (Step>=50)
    {
        const int32 Part=(Step-50)%10;
        if (Part==0 && !Frame) VillageView();
        if (Part<=2)
        {
            const auto& T=Village->Towns[0];
            Pointer=Project(Island->Items[T.StorageItem].Original.TransformPosition(
                T.StockTop(true)));
            if (Part!=1) Click(false);
        }
        else
        {
            const double T=Part+U;
            Pointer=Screen*FVector2D(.5+.39*FMath::Sin(3.2*T),.53+.38*FMath::Sin(1.7*T));
            Orbit=Part==4 || Part==8;
            if (Orbit) { Azimuth=DesiredAzimuth+=Seconds*70.; UpdatePose(Seconds); }
        }
    }
    MouseStep=Pointer-Before;
    HandFrame(Seconds,Press,Release,Down,Select,Orbit);
    bTestOK&=CaptureCalfSound(Seconds,Finish);
    if (Step==7 && Frame==FPS/4)
    {
        const bool Launched=C.Speed>600. && C.Time-C.OrderStamp<.28;
        UE_LOG(LogTemp,Display,TEXT("EDEN_LEAD_RUN ok=%d age=%.3f speed=%.1f"),Launched,C.Time-C.OrderStamp,C.Speed);
        bTestOK&=Launched;
    }
    if (FPS==60 && ((Step>=2 && Step<=5 && Frame==58) || (Step==7 && Frame==13)))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Lead%d.png"),Step),false,false);
    if (FPS==60 && Frame==39 && Step<50)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Calf%d.png"),Step),false,false);
    if (Frame==FPS-1)
    {
        bool OK=true;
        if (Step==2) OK=C.Holding() && C.Mode==0 && C.Signs==1;
        if (Step>=3 && Step<=5) OK=C.Holding() && C.Mode==Step-3 && C.Signs==Step-1;
        if (Step>=2 && Step<=5) OK&=C.MagicStroke.Num()>=5 && C.Time-C.MagicStamp<.4;
        if (Step==6) OK=!C.Attached;
        if (Step==7) OK=C.Holding() && C.Time-C.OrderStamp<1. && C.Speed>600.;
        if (Step==8) OK=FVector::Dist2D(C.Feet,TestOrigin)>500.;
        if (Step==11 || Step==19) OK=C.Eaten==TestItem && !H.Busy() && C.Hunger<.01 &&
            Village->Towns[0].Observation.Event==EBeliefEvent::Creature;
        if (Step==14 || Step==22) OK=C.Close && C.PendingMeal && C.Appraisal==0.;
        if (Step==15 || Step==16) OK=C.Close && C.Appraisal>0 && FMath::IsNearlyEqual(C.Grain,.24);
        if (Step==23 || Step==24) OK=C.Close && FMath::IsNearlyEqual(C.Appraisal,-.34) && FMath::IsNearlyZero(C.Grain) && C.Damage==0.;
        if (Step==17 || Step==25 || Step==27 || Step==34) OK=!C.Close && !bMenuOpen && GetActorTransform().Equals(C.ReturnView,.001);
        if (Step==26) OK=C.Close && !C.PendingMeal && FMath::IsNearlyZero(C.Grain) && FMath::IsNearlyEqual(C.Appraisal,.34);
        if (Step>=28 && Step<32) OK=C.Fixtures.IsValidIndex(Step-28) && C.Anchor>=0 && C.Anchor==C.Fixtures[Step-28].Item && !H.Busy();
        if (Step==33) OK=C.Close && C.Anchor>=0 && FMath::IsNearlyEqual(C.Appraisal,.34);
        if (Step==36) OK=C.Anchor>=0;
        if (Step==38 || Step==44)
        {
            const double Range=FVector::Dist2D(C.Feet,C.Knot);
            OK=C.Anchor>=0 && C.Knot.Equals(TestOrigin) &&
                (Step==38 ? Range<TestRange-100. && FVector::Dist2D(C.Feet,C.Lead->Approach)<20. :
                    Range>TestRange+100.);
            UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_LIMIT step=%d previous=%.1f distance=%.1f target=%.1f tension=%.2f ok=%d"),
                Step,TestRange,Range,C.RestLength,C.Tension,OK);
            TestRange=Range;
        }
        if (Step==39 || Step==46) OK=C.Close && C.Blend==1. && C.Appraisal==0.;
        if (Step==40 || Step==47) OK=!C.Close && GetActorTransform().Equals(C.ReturnView,.001);
        if (Step==48) OK=C.Eaten==TestItem && H.Amount==FHandSupply::Portion/2 && !H.Moving && !C.Close;
        if (Step==35 || Step>=49) OK=!C.Attached && C.Signs==4 && !C.Close;
        if (Step>=50 && (Step-50)%10==1) OK&=H.Amount==FHandSupply::Portion;
        if (Step>=50 && (Step-50)%10==3) OK&=!H.Busy();
        if (Step<50 || !OK || Finish)
            UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_STEP step=%d ok=%d leash=%d mode=%d signs=%d score=%.2f walked=%.0f ate=%d stock=%d"),
                Step,OK,C.Attached,C.Mode,C.Signs,C.Appraisal,FVector::Dist2D(C.Feet,C.Home),C.Eaten,H.Amount);
        bTestOK&=OK;
        if (Finish)
        {
            UE_LOG(LogTemp,Display,TEXT("EDEN_CALF %s fps=%d seconds=%d"),bTestOK ? TEXT("PASS") : TEXT("FAIL"),FPS,Last+1);
            FPlatformMisc::RequestExit(false);
        }
    }
    ++TestPhase;
}
