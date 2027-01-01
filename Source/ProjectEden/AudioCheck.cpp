#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "EdenAudioCapture.h"
#include "VillageSimulation.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

struct FEdenAudioCheck
{
    FEdenAudioCapture Capture;
    double Time=0;
    int32 Person=-1,Tree=-1,Rock=-1;
    FVector Foot=FVector::ZeroVector;
    bool Hand=true,Coast=false,Paused=false,Worker=false,CalfOnly=false;
    bool WasClose=false;
    double CheckSilenceAt=-1.;
    int32 QuietExits=0;
};

void AEdenCamera::InitSound()
{
    for (const TCHAR* Name:{TEXT("EdenCalfAudio"),TEXT("EdenAudioTest"),TEXT("EdenAudioTour"),TEXT("EdenAudioHand"),
        TEXT("EdenAudioVillage"),TEXT("EdenAudioLifecycle")})
        if (FParse::Param(FCommandLine::Get(),Name)) { AudioCheck=MakeShared<FEdenAudioCheck>(); break; }
    Soundscape=MakeShared<FEdenAudio>();
    const bool Trace=bBrainTest || AudioCheck.IsValid() || FParse::Param(FCommandLine::Get(),TEXT("EdenChargeFilm")) ||
        FParse::Param(FCommandLine::Get(),TEXT("EdenGestureTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("EdenMindTest")) || FParse::Param(FCommandLine::Get(),TEXT("EdenLearningTest"));
    if (!Soundscape->Start(GetWorld(),Trace)) Soundscape.Reset();
}

void AEdenCamera::EndPlay(const EEndPlayReason::Type Reason)
{
    SaveCalf();
    AudioCheck.Reset();
    if (Soundscape) { Soundscape->Stop(); Soundscape.Reset(); }
    Super::EndPlay(Reason);
}

void AEdenCamera::Listen(float Seconds)
{
    if (!Soundscape) return;
    const auto& Grid=Island->Grid;
    const auto XY=Grid.SourceXY(DropPoint);
    const bool Wet=Grid.Ground(XY.X,XY.Y)<Grid.Sea;
    if (Wet && !bWetPointer && MouseStep.Size()>1. && Held<0 && (!Village || Village->Held<0) &&
        (!Calf || (!Calf->Close && !Calf->Drawing)))
        Soundscape->Play(EEdenCue::Water);
    bWetPointer=Wet;
    Soundscape->Listen(*Island,Focus,GetActorLocation(),GetActorRightVector(),Seconds,Village.Get(),Calf.Get());
}

// With both QA flags the input scenario drives all cues. Keep the world
// audible and check the near channels separately after each camera return.
bool AEdenCamera::CaptureCalfSound(float Seconds,bool Finish)
{
    if (!AudioCheck) return true;
    auto& R=*AudioCheck;
    if (R.Time==0 && (!Soundscape || !R.Capture.Start(GetWorld())))
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_CALF_INTERACTION FAIL reason=no_device"));
        R.Time=-1.;
    }
    if (R.Time<0.) return false;
    R.Time+=Seconds;
    R.Capture.Advance(Seconds);
    if (R.WasClose && !Calf->Close) R.CheckSilenceAt=R.Time+.35;
    R.WasClose=Calf->Close;
    if (Calf->Close) R.CheckSilenceAt=-1.;
    if (R.CheckSilenceAt>=0 && R.Time>=R.CheckSilenceAt)
    {
        const bool Quiet=Soundscape->CalfNearSilent();
        UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_RETURN t=%.3f nearSilent=%d"),R.Time,Quiet);
        R.Hand&=Quiet;
        R.QuietExits+=Quiet;
        R.CheckSilenceAt=-1.;
    }
    if (!Finish) return true;
    R.Capture.Finish(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AudioQA/CalfInteraction.wav")),Soundscape.Get());
    const int32 Seen=Soundscape->CalfLayersSeen();
    const bool Reactions=Soundscape->CalfPlays(FEdenAudio::CalfPoint)==1 &&
        Soundscape->CalfPlays(7)>=1 && Soundscape->CalfPlays(8)>=1 && Soundscape->CalfPlays(9)>=1 &&
        Soundscape->CalfPlays(1)>0 && Soundscape->CalfPlays(2)>0 &&
        Soundscape->CalfPlays(FEdenAudio::CalfChew)==2 && Soundscape->CalfPlays(FEdenAudio::CalfRefuse)==1;
    const bool Clean=Soundscape->CalfAudioClean();
    const bool OK=Clean && R.Hand && R.QuietExits>0 && Reactions && (Seen&5)==5 &&
        R.Capture.bSignal && R.Capture.bHoofSynced;
    UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_INTERACTION %s signal=%d hoof=%d reactions=%d quietExits=%d layers=%d clean=%d"),
        OK ? TEXT("PASS") : TEXT("FAIL"),R.Capture.bSignal,R.Capture.bHoofSynced,Reactions,R.QuietExits,Seen,Clean);
    return OK;
}

// Exercise normal gameplay entry points and record the actual main submix.
void AEdenCamera::CheckSound(float Seconds)
{
    using Cue=EEdenCue;
    auto& R=*AudioCheck;
    const auto& Grid=Island->Grid;
    auto SetView=[&](FVector2D XY)
    {
        Focus=DesiredFocus=XY;
        Arm=DesiredArm=48.;
        Tilt=DesiredTilt=38.;
        TargetHeight=1.8;
        Lift=0;
        UpdatePose(0);
    };
    if (R.Time==0.)
    {
#if WITH_EDITOR
        FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        if (!Soundscape || !Village || !R.Capture.Start(GetWorld()))
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_AUDIO FAIL reason=unavailable"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        int32 W,H;
        CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
        if (W>0 && H>0) Screen=FVector2D(W,H);
        CenterPointer();
        SetView(FVector2D(900.,1380.));
        R.CalfOnly=FParse::Param(FCommandLine::Get(),TEXT("EdenCalfAudio"));
    }
    const double Previous=R.Time;
    R.Time+=Seconds;
    auto At=[&](double T){return Previous<T && R.Time>=T;};
    auto Count=[&](Cue C){return Soundscape->Plays(C);};
    if (R.CalfOnly)
    {
        // Isolate each cue in the actual UE submix without world or menu audio.
        // No Listen() here, so the mixer's listener remains at the origin.
        if (At(.12))
        {
            Soundscape->Pause(true);
            Soundscape->Calf(FVector::ZeroVector,0);
            R.Hand=Soundscape->CalfPlays(0)==0;
        }
        if (At(.40)) Soundscape->Pause(false);
        constexpr double Times[]={.60,2.50,3.20,4.35,4.90,5.50,6.00,6.55,7.10,7.65,8.20,8.85,9.85};
        static_assert(UE_ARRAY_COUNT(Times)==FEdenAudio::CalfEventCount);
        for (int32 I=0;I<FEdenAudio::CalfEventCount;++I)
            if (At(Times[I]))
            {
                Soundscape->Calf(FVector(0,100000,0),I);
                R.Hand&=Soundscape->CalfPlays(I)==int32(I==FEdenAudio::CalfPoint || (I>=7 && I<=9));
                Soundscape->Calf(FVector::ZeroVector,I);
                Soundscape->Calf(FVector::ZeroVector,I);
                R.Hand&=Soundscape->CalfPlays(I)==1;
            }
        const double LayerTime=R.Time-2.;
        if (LayerTime>=9.)
        {
            const double Draw=LayerTime<9.8 ? (LayerTime-9.)*1.7 : 0.;
            const double Reel=LayerTime>=10.1 && LayerTime<11. ? 600. : 0.;
            Soundscape->CalfMotion(FVector::ZeroVector,Draw,Reel,0.,LayerTime>=11.4 && LayerTime<13.7,LayerTime);
        }
        R.Capture.Advance(Seconds);
        if (At(12.08) || At(13.34) || At(16.1))
        {
            const int32 Active=Soundscape->CalfLayersSeen(true);
            R.Hand&=Active==0;
            UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_FADE t=%.3f layers=%d"),R.Time,Active);
        }
        if (At(16.20))
        {
            R.Capture.Finish(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AudioQA/Calf.wav")));
            R.Hand&=Soundscape->CalfLayersSeen()==7 && Soundscape->CalfNearSilent() && Soundscape->CalfAudioClean();
            UE_LOG(LogTemp,Display,TEXT("EDEN_CALF_AUDIO %s gates=%d signal=%d"),
                R.Hand && R.Capture.bSignal ? TEXT("PASS") : TEXT("FAIL"),R.Hand,R.Capture.bSignal);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (At(2.5))
    {
        for (double X=Grid.Left;X<2300;X+=2)
            if (Grid.Ground(X,2350)<=Grid.Sea && Grid.Ground(X+2,2350)>Grid.Sea)
            {
                SetView(FVector2D(X,2350));
                R.Coast=true;
                break;
            }
    }
    if (At(5)) View(2);
    if (At(7.5)) VillageView();
    if (At(10))
    {
        for (const auto& P:Village->People)
            if (P.bAlive && P.State==EVillageState::Moving && P.Town==0) { R.Person=P.Id; break; }
        if (R.Person<0) R.Person=0;
    }
    if (R.Time>=10 && R.Time<13) VillageView(R.Person);
    if (At(13))
    {
        R.Foot=Village->People[R.Person].Position;
        Village->Hover=R.Person;
        R.Hand&=VillageInput(false);
    }
    if (At(14))
    {
        DropPoint=R.Foot;
        R.Hand&=VillageInput(false);
    }
    if (At(14.5))
    {
        Grab(-1);
        R.Hand&=Held<0 && Count(Cue::Lift)==0;
        R.Tree=FramePickup(0);
    }
    if (At(15)) Grab(R.Tree);
    if (Held>=0 && Held==R.Tree && R.Time<15.9)
        PullTree(Seconds,Island->Items[Held].Original.GetLocation()+FVector(0,0,1800));
    if (At(15.9) && Held>=0)
    {
        DropPoint=FVector::ZeroVector;
        Release(false,true);
        R.Hand&=Count(Cue::Gift)==0;
    }
    if (At(16.4)) { Grab(R.Tree); R.Hand&=Held>=0; }
    if (At(17)) VillageView();
    if (At(17.2))
    {
        // A full store must refuse the same tree, even when aimed exactly.
        auto& Town=Village->Towns[0];
        DropPoint=Town.Store;
        const int32 Capacity=Town.MaxWood;
        Town.MaxWood=Town.Wood+Town.IncomingWood;
        R.Hand&=!GiveTree() && Count(Cue::Gift)==0 && Held>=0;
        Town.MaxWood=Capacity;
    }
    if (At(17.5))
    {
        const int32 Before=Village->Towns[0].PendingTimber;
        DropPoint=Village->Towns[0].Store;
        Release(false,true);
        R.Hand&=Village->Towns[0].PendingTimber>Before;
    }
    // Keep the full timber sequence on screen and isolate the rock tap in the mix.
    if (At(19.25)) R.Rock=FramePickup(2);
    if (At(19.8)) R.Hand&=SplitRock(R.Rock);
    if (At(20.3)) { Grab(R.Rock); R.Hand&=Held>=0; Release(true); R.Hand&=Flying>=0; }
    if (At(21))
    {
        R.Paused=true;
        Soundscape->Pause(true);
        Soundscape->Play(Cue::Menu);
    }
    if (At(22.5)) { R.Paused=false; Soundscape->Pause(false); }
    if (At(23)) { Restore(); VillageView(); }
    if (R.Time>24 && R.Time<29 && !R.Worker)
    {
        for (const auto& P:Village->People)
            if (P.State==EVillageState::Working && (P.Task==EVillageTask::Chop || P.Task==EVillageTask::Harvest))
            {
                VillageView(P.Id);
                R.Worker=true;
                break;
            }
    }
    if (At(12.) && FParse::Param(FCommandLine::Get(),TEXT("EdenAudioShot")))
        FScreenshotRequest::RequestScreenshot(TEXT("AudioVillage.png"),false,false);
    if (At(29)) SetView(FVector2D(900.,1380.));
    if (!R.Paused)
    {
        TickSoil(Seconds);
        SyncBodies();
        TickVillage(Seconds);
        TracePointer();
        DrawVillage();
        DrawHand(Seconds);
        Listen(Seconds);
    }
    R.Capture.Advance(Seconds);
    if (At(31))
    {
        R.Capture.Finish(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AudioQA/Scene.wav")));
        const int32 Voices=Count(Cue::Man)+Count(Cue::Woman)+Count(Cue::Child);
        const int32 Steps=Count(Cue::Grass)+Count(Cue::Gravel);
        const int32 Work=Count(Cue::Chop)+Count(Cue::Dig)+Count(Cue::Cast);
        R.Hand&=Count(Cue::Uproot)==1 && Count(Cue::Gift)==1 && Count(Cue::Tap)==1 && Voices==1;
        const bool Life=Soundscape->Resets==1 && Soundscape->Pauses==1 && Count(Cue::Menu)==1;
        const bool People=R.Worker && Steps>0 && Work>0;
        const int32 Hits=Count(Cue::RockS)+Count(Cue::RockM)+Count(Cue::RockL)+Count(Cue::Rocks)+Count(Cue::Pebbles);
        R.Hand&=Hits>0 && Count(Cue::Lift)==2;
        const bool TourOk=R.Coast && Count(Cue::Wave)>0;
        const bool Ok=Soundscape->Ready() && R.Capture.bSignal && R.Hand && Life && People && TourOk;
        UE_LOG(LogTemp,Display,TEXT("EDEN_AUDIO %s tour=%d hand=%d village=%d lifecycle=%d voices=%d steps=%d work=%d uproot=%d gifts=%d taps=%d impacts=%d"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),TourOk,R.Hand,People,Life,Voices,Steps,Work,Count(Cue::Uproot),Count(Cue::Gift),Count(Cue::Tap),Hits);
        FPlatformMisc::RequestExit(false);
    }
}
