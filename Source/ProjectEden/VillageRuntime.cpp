#include "EdenCamera.h"
#include "EdenAudioCapture.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "VillageLandscape.h"
#include "VillagerVisual.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Components/ShapeComponent.h"

struct FVillageTestRun
{
    bool Miracles=false,ChargeFilm=false,Learning=false,Mind=false,Brain=false;
    bool Stress=false,Population=false,Economy=false,Hand=false,Film=false,Roles=false,Supplies=false,Belief=false,Ok=true;
    FEdenAudioCapture Capture;
    FVector RoleTarget=FVector::ZeroVector;
    double RoleAim=0;
    int32 Frame=0,Count=0,Subject=-1,Tree=-1;
    double Last=0,Start=0,AI=0,Nav=0,Anim=0,Duration=1800,Rate=60;
    TArray<double> Frames;
};

void AEdenCamera::InitVillage(int32 Count)
{
    if (!VillagerArt)
    {
        VillagerArt=MakeShared<FVillagerVisual>();
        VillageArt=MakeShared<FVillageLandscape>();
        const TCHAR* Args=FCommandLine::Get();
        auto Run=MakeShared<FVillageTestRun>();
        Run->Stress=FParse::Param(Args,TEXT("EdenVillageStress")) || FParse::Param(Args,TEXT("EdenAudioStress"));
        Run->Population=FParse::Param(Args,TEXT("EdenPopulationTest"));
        Run->Economy=FParse::Param(Args,TEXT("EdenEconomyTest"));
        Run->Hand=FParse::Param(Args,TEXT("EdenVillagerHandTest"));
        Run->Roles=FParse::Param(Args,TEXT("EdenRoleTest"));
        Run->Supplies=FParse::Param(Args,TEXT("EdenSupplyTest"));
        Run->Belief=FParse::Param(Args,TEXT("EdenBeliefTest"));
        Run->Film=FParse::Param(Args,TEXT("EdenVillageFilm"));
        Run->ChargeFilm=FParse::Param(Args,TEXT("EdenChargeFilm"));
        Run->Learning=FParse::Param(Args,TEXT("EdenLearningTest"));
        Run->Mind=FParse::Param(Args,TEXT("EdenMindTest"));
        bBrainTest=Run->Brain=FParse::Param(Args,TEXT("EdenBrainTest")) ||
            FParse::Param(Args,TEXT("EdenBrainRecall")) || FParse::Param(Args,TEXT("EdenBrainRecover")) ||
            FParse::Param(Args,TEXT("EdenBrainProtect"));
        Run->Miracles=Run->Brain || Run->Mind || Run->Learning || Run->ChargeFilm || FParse::Param(Args,TEXT("EdenMiraclesTest")) ||
            FParse::Param(Args,TEXT("EdenGestureTest"));
        if (Run->Miracles || Run->Belief || Run->Supplies || Run->Stress || Run->Population || Run->Economy || Run->Hand || Run->Film || Run->Roles || FParse::Param(Args,TEXT("EdenVillageTest")))
        {
            FParse::Value(Args,TEXT("EdenDuration="),Run->Duration);
            FParse::Value(Args,TEXT("EdenRate="),Run->Rate);
            if (Run->Stress) FParse::Value(Args,TEXT("EdenCount="),Count);
            Count=Count==44 ? 44 : FMath::Clamp(Count,55,500);
            Run->Count=Count;
            VillageTest=Run;
        }
    }
    if (Village)
        for (int32 I=0;I<Island->Items.Num();++I)
            if (Island->Items[I].bHarvested) Village->SetTree(*Island,I,false);
    Village=MakeShared<FVillageSimulation>();
    if (!Village->Init(*Island,Count))
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_VILLAGE FAIL initialization. Check Local/Village.json and navigation."));
        Village.Reset();
        if (VillageTest) FPlatformMisc::RequestExit(false);
    }
    LastReaction=-1;
    if (Village) DrawTemple();
}

void AEdenCamera::TickVillage(double Seconds)
{
    if (!Village || bMenuOpen) return;
    const double Begin=FPlatformTime::Seconds();
    Village->Advance(*Island,Seconds,Held);
    VillageCpu=VillageCpu*.94+(FPlatformTime::Seconds()-Begin)*60;
}

void AEdenCamera::DrawVillage()
{
    if (!Village) return;
    VillageArt->Draw(*Island,*Village,*Island);
    DrawTemple();
    const double Begin=FPlatformTime::Seconds();
    VillagerArt->Draw(*Island,Village->People,GetActorLocation(),GetActorForwardVector(),
        Village->Time+Village->Accumulator,Village->Alpha());
    AnimationCpu=FPlatformTime::Seconds()-Begin;
}

void AEdenCamera::TestVillage(float Seconds)
{
    if (!Village) return;
    auto& R=*VillageTest;
    auto& S=*Village;
    int32 W,H;
    CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
    Screen=FVector2D(W,H);
    ++R.Frame;
    const int32 F=R.Frame;
    if (F==1)
    {
        // A cold editor DDC can still be compiling the materials at first capture.
#if WITH_EDITOR
        FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        VillageView();
        Pointer=Screen*.5;
        if (R.Film) IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("VillageFilm")),true);
    }
    if (R.Supplies) { TestSupply(Seconds); return; }
    if (R.ChargeFilm)
    {
        const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("ChargeFilm"));
        if (F==1)
        {
            IFileManager::Get().MakeDirectory(*Dir,true);
            R.Ok=Soundscape && R.Capture.Start(GetWorld());
        }
        const bool CastFilm=FParse::Param(FCommandLine::Get(),TEXT("EdenCastFilm"));
        const bool Gestures=FParse::Param(FCommandLine::Get(),TEXT("EdenGestureTest"));
        if (F>FMath::RoundToInt((R.Brain ? 26. : R.Mind ? 23. : R.Learning ? 16. : Gestures ? 18. : CastFilm ? 12. : 11.)/Seconds))
        {
            R.Capture.Finish(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AudioQA/Charge.wav")));
            R.Ok&=R.Capture.bSignal && Soundscape && Soundscape->Ready();
            if (!R.Brain && !R.Learning && !R.Mind) R.Ok&=Soundscape && Soundscape->Plays(EEdenCue::MiracleHealVoice)==1 && Soundscape->Plays(EEdenCue::MiracleFoodVoice)==1 &&
                Soundscape->Plays(EEdenCue::MiracleReady)==(CastFilm || Gestures ? 2 : 1) && Soundscape->Plays(EEdenCue::MiracleCharge)>0;
            if (CastFilm) R.Ok&=Soundscape && Soundscape->Plays(EEdenCue::MiracleHeal)==1 &&
                Soundscape->Plays(EEdenCue::MiracleFood)==2;
            UE_LOG(LogTemp,Display,TEXT("EDEN_CHARGE_FILM %s frames=%d"),R.Ok ? TEXT("PASS") : TEXT("FAIL"),F-1);
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (R.Brain) TestCalfBrain(Seconds,F,R.Ok);
        else if (R.Mind) TestCalfMind(Seconds,F,R.Ok);
        else if (R.Learning) TestCalfLearning(Seconds,F,R.Ok);
        else TestMiracles(Seconds,F,R.Ok);
        R.Capture.Advance(Seconds);
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("%04d.png"),F-1),false,false);
        return;
    }
    if (R.Brain) { TestCalfBrain(Seconds,F,R.Ok); return; }
    if (R.Mind) { TestCalfMind(Seconds,F,R.Ok); return; }
    if (R.Learning) { TestCalfLearning(Seconds,F,R.Ok); return; }
    if (R.Miracles) { TestMiracles(Seconds,F,R.Ok); return; }
    if (R.Belief)
    {
        TestBelief(Seconds,F,R.Ok);
        return;
    }
    if (R.Roles)
    {
        using Job=EVillageJob;
        using Cue=EEdenCue;
        const Job Jobs[]={Job::Wood,Job::Farm,Job::Fish,Job::Family};
        const Cue Cues[]={Cue::RoleWood,Cue::RoleFarm,Cue::RoleFish,Cue::RoleFamily};
        const int32 Stage=(F-1)/150, Phase=(F-1)%150;
        if (F==1)
        {
            R.Subject=S.People.IndexOfByPredicate([](const auto& P){return P.Town==0 && P.Life==EVillageLife::Adult;});
            R.Ok=R.Subject>=0 && Soundscape && R.Capture.Start(GetWorld());
        }
        if (R.Ok && Stage<4)
        {
            auto& P=S.People[R.Subject];
            auto Aim=[&]()
            {
                Pointer=Screen*.5;
                const FVector Delta=R.RoleTarget+FVector(0,0,R.RoleAim)-GetActorLocation();
                const double Scale=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.))*(Delta|GetActorForwardVector()));
                Pointer+=FVector2D(Delta|GetActorRightVector(),-(Delta|GetActorUpVector()))*Scale;
                TracePointer();
            };
            auto FrameTarget=[&]()
            {
                Focus=DesiredFocus=Island->Grid.SourceXY(R.RoleTarget);
                Arm=DesiredArm=Stage==0 ? 20. : 12.;
                Tilt=DesiredTilt=42.;
                TargetHeight=2.;
                Lift=0;
                UpdatePose(0);
            };
            if (Phase==0)
            {
                S.Hover=P.Id;
                R.Ok&=VillageInput(false);
                bool Found=false;
                R.RoleAim=Stage==0 ? 230. : 0.;
                if (Stage<3)
                {
                    for (int32 I:S.Towns[P.Town].Sites)
                    {
                        const auto& Site=S.Sites[I];
                        for (const FVector At:{Site.Source,Site.Point})
                            if (S.RoleAt(At,P.Id)==Jobs[Stage]) { R.RoleTarget=At; Found=true; break; }
                        if (Found) break;
                    }
                }
                else for (const auto& Q:S.People)
                {
                    if (Q.Id!=P.Id && Q.bAlive && Q.Town==P.Town && Q.Life==EVillageLife::Adult &&
                        Q.bFemale!=P.bFemale && S.RoleAt(Q.Position,P.Id)==Job::Family)
                    {
                        R.RoleTarget=Q.Position;
                        R.RoleAim=85.*Q.Height;
                        FrameTarget();
                        Aim();
                        if (S.RoleAt(DropPoint,P.Id)==Job::Family) { Found=true; break; }
                    }
                }
                R.Ok&=Found;
                if (Found) FrameTarget();
            }
            Aim();
            if (Phase>=5 && Phase<30)
            {
                const bool Match=S.RoleAt(DropPoint,P.Id)==Jobs[Stage];
                if (!Match && Phase==5)
                    UE_LOG(LogTemp,Warning,TEXT("EDEN_ROLE_TRACE stage=%d actual=%d wanted=%d distance=%.1f"),Stage,int32(S.RoleAt(DropPoint,P.Id)),int32(Jobs[Stage]),FVector::Dist2D(DropPoint,R.RoleTarget));
                R.Ok&=Match;
                if (Phase==20) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("RolePreview%d.png"),Stage),false,false);
            }
            if (Phase==30)
            {
                RockInput(true,true,Seconds);
                R.Ok&=S.Held<0 && P.bAssigned && P.Job==Jobs[Stage] && S.Validate(*Island);
                UE_LOG(LogTemp,Display,TEXT("EDEN_ROLE stage=%d job=%d assigned=%d plays=%d"),Stage,int32(P.Job),P.bAssigned,Soundscape->Plays(Cues[Stage]));
                R.Ok&=Soundscape->Plays(Cues[Stage])==1;
            }
            if (Phase==40) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("RoleAssigned%d.png"),Stage),false,false);
            DrawVillage();
            DrawHand(Seconds);
            R.Capture.Advance(Seconds);
        }
        if (!R.Ok || Stage>=4)
        {
            R.Capture.Finish(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AudioQA/Roles.wav")));
            R.Ok&=R.Capture.bSignal && Soundscape && Soundscape->Ready();
            if (R.Ok)
            {
                R.Count=S.People.Num();
                S.Rules.Gestation=15.f;
                bool Born=false;
                double StartedAt=S.Time;
                for (int32 I=0;I<300 && !Born;++I)
                {
                    S.Advance(*Island,1.);
                    Born=S.People.ContainsByPredicate([&](const auto& Child){
                        return Child.Id>=R.Count && (Child.Mother==R.Subject || Child.Father==R.Subject);
                    });
                }
                R.Ok&=Born && S.Validate(*Island);
                UE_LOG(LogTemp,Display,TEXT("EDEN_ROLE_FAMILY %s births=%d elapsed=%.1f"),Born ? TEXT("PASS") : TEXT("FAIL"),S.Births,S.Time-StartedAt);
            }
            UE_LOG(LogTemp,Display,TEXT("EDEN_ROLE_TEST %s"),R.Ok ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (R.Population || R.Economy)
    {
        const bool Ok=S.CheckScenarios(*Island,R.Population);
        Restore();
        UE_LOG(LogTemp,Display,TEXT("EDEN_SCENARIOS %s"),Ok && Village && Village->Time==0 && Village->Validate(*Island) ? TEXT("PASS") : TEXT("FAIL"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (R.Hand) { TestVillageHand(); return; }
    if (R.Stress)
    {
        const double Now=FPlatformTime::Seconds();
        TickVillage(Seconds);
        TracePointer();
        DrawVillage();
        DrawHand(Seconds);
        if (F==180)
        {
            R.Start=Now;
            R.AI=S.AISeconds;
            R.Nav=S.NavSeconds;
        }
        if (F>180)
        {
            R.Frames.Add((Now-R.Last)*1000);
            R.Anim+=AnimationCpu;
        }
        R.Last=Now;
        if (F==2580)
        {
            const int32 N=R.Frames.Num();
            R.Frames.Sort();
            const auto Memory=FPlatformMemory::GetStats();
            R.Ok&=S.Validate(*Island) && VillagerArt->Visible>0 && S.AISeconds>R.AI && S.NavSeconds>R.Nav;
            UE_LOG(LogTemp,Display,TEXT("EDEN_STRESS %s res=%dx%d population=%d visible=%d n=%d mean=%.3f p95=%.3f p99=%.3f aiMs=%.7f navMs=%.7f animMs=%.7f rssMiB=%.1f"),
                R.Ok ? TEXT("PASS") : TEXT("FAIL"),W,H,S.People.Num(),VillagerArt->Visible,N,(Now-R.Start)*1000/N,
                R.Frames[95*N/100],R.Frames[99*N/100],(S.AISeconds-R.AI)*1000/N,(S.NavSeconds-R.Nav)*1000/N,R.Anim*1000/N,Memory.UsedPhysical/1048576.);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (R.Film)
    {
        if (F==1)
        {
            TickVillage(5.);
            R.Subject=S.People.IndexOfByPredicate([](const auto& P){return P.Site>=0 && P.State==EVillageState::Moving;});
        }
        TickVillage(Seconds);
        if (R.Subject>=0) VillageView(R.Subject);
        Pointer=Screen*FVector2D(.83,.72);
        DrawVillage();
        if (F>60 && F<=180)
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("VillageFilm")/FString::Printf(TEXT("%04d.png"),F-61)),false,false);
        if (F==184) FPlatformMisc::RequestExit(false);
        return;
    }
    const double Before=S.Time;
    const bool Pausing=F>=90 && F<110;
    bMenuOpen=Pausing;
    TickVillage(Seconds*R.Rate);
    bMenuOpen=false;
    if (Pausing || F==110) R.Ok&=Pausing ? S.Time==Before : S.Time>Before;
    if (F%5==0) R.Ok&=S.Validate(*Island);
    if (F==130) S.bDebug=true;
    if (F==155) S.bDebug=false;
    if (F==170) View(1);
    if (F==220) VillageView();
    // Prefer a delivery on the open approach over a carrier under a tree.
    bool CaptureCarrier=false;
    if (F>=300 && F<330 && R.Subject<0)
    {
        double Near=MAX_dbl;
        for (const auto& P:S.People)
        {
            if (!P.Amount || P.bHeld) continue;
            const double D=FVector::DistSquared2D(P.Position,S.Towns[P.Town].Store);
            if (D<Near) { Near=D; R.Subject=P.Id; }
        }
        CaptureCarrier=R.Subject>=0;
    }
    if (F>=300 && F<330 && R.Subject>=0) VillageView(R.Subject);
    if (F==330) VillageView();
    if (F>=365 && F<=369) VillageView(2);
    if (F==395) VillageView();
    Pointer=Screen*((F>=300 && F<=395) ? FVector2D(.82,.78) : FVector2D(.5,.5));
    TracePointer();
    DrawVillage();
    DrawHand(Seconds);
    auto Capture=[](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Name,false,false);};
    if (F==86) Capture(TEXT("VillageStore.png"));
    if (F==145) Capture(TEXT("VillageDebug.png"));
    if (F==201) Capture(TEXT("VillageOverview.png"));
    if (CaptureCarrier) Capture(TEXT("VillageCarry.png"));
    if (F==366) Capture(TEXT("VillageChild.png"));
    if (F%300==0 || S.Time>=R.Duration || !R.Ok)
    {
        const auto& T=S.Towns[0];
        UE_LOG(LogTemp,Display,TEXT("EDEN_LEDGER t=%.1f people=%d births=%d grown=%d deaths=%d food=%d crops=%d fish=%d consumed=%d wood=%d chopped=%d failed=%d blocked=%d"),
            S.Time,S.People.Num()-S.Deaths,S.Births,S.AdultsGrown,S.Deaths,T.Food,T.Farmed,T.Fished,T.Consumed,T.Wood,T.Chopped,S.Failures,S.Blocked);
        if (S.Time>=R.Duration || !R.Ok)
        {
            R.Ok&=S.Validate(*Island) && S.Blocked<30 && S.Failures<100 && T.Farmed>0 && T.Fished>0 && T.Chopped>0 && T.Consumed>0 && S.Births>0 && S.AdultsGrown>0;
            const double Elapsed=S.Time;
            Restore();
            R.Ok&=Village && Village->Time==0 && Village->Validate(*Island) && Village->Births==0;
            UE_LOG(LogTemp,Display,TEXT("EDEN_VILLAGE %s simulated=%.1f frames=%d reset=1"),R.Ok ? TEXT("PASS") : TEXT("FAIL"),Elapsed,F);
            FPlatformMisc::RequestExit(false);
        }
    }
}

void AEdenCamera::TestVillageHand()
{
    auto& R=*VillageTest;
    auto& S=*Village;
    ++TestPhase;
    SyncBodies();
    if (TestPhase==1)
    {
        TickVillage(3.);
        R.Subject=S.People.IndexOfByPredicate([](const auto& P){return P.Town==0 && P.Site>=0;});
        if (R.Subject<0) { UE_LOG(LogTemp,Error,TEXT("EDEN_VILLAGER_HAND FAIL missing worker")); FPlatformMisc::RequestExit(false); return; }
        VillageView(R.Subject);
    }
    auto& P=S.People[R.Subject];
    const auto& T=S.Towns[0];
    Pointer=Screen*.5;
    if (TestPhase<90)
    {
        const FVector Delta=FMath::Lerp(P.Previous,P.Position,S.Alpha())+FVector(0,0,103)-GetActorLocation();
        const double Scale=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.))*(Delta|GetActorForwardVector()));
        Pointer+=FVector2D(Delta|GetActorRightVector(),-(Delta|GetActorUpVector()))*Scale;
    }
    TracePointer();
    if (TestPhase==80) FScreenshotRequest::RequestScreenshot(TEXT("VillagePerson.png"),false,false);
    if (TestPhase==85)
    {
        const int32 Site=P.Site;
        RockInput(true,true,0);
        R.Ok&=S.Held==P.Id && Site>=0 && S.Sites[Site].Owner<0 && P.Path.IsEmpty();
        R.Ok&=T.Observation.Event==EBeliefEvent::Pickup && T.Observation.RadiusMetres==35.;
        UE_LOG(LogTemp,Display,TEXT("EDEN_PERSON id=%d selected=%d held=%d"),P.Id,S.Hover,S.Held);
    }
    if (TestPhase==110) FScreenshotRequest::RequestScreenshot(TEXT("VillageLift.png"),false,false);
    if (TestPhase==115)
    {
        const auto* Field=S.Sites.FindByPredicate([](const auto& Site){return Site.Town==0 && Site.Task==EVillageTask::Harvest;});
        if (Field) DropPoint=Field->Source;
        RockInput(true,true,0);
        R.Ok&=S.Held<0 && P.Job==EVillageJob::Farm && S.Validate(*Island);
        R.Ok&=T.Observation.Event==EBeliefEvent::Drop && T.Observation.RadiusMetres==10.;
        S.Pickup(P.Id);
        R.Ok&=S.Drop(P.Position,true) && P.Job==EVillageJob::Family;
        VillageView();
    }
    if (TestPhase==120)
    {
        for (const auto& Site:S.Sites)
        {
            if (Site.Owner<0 || Site.Item<0 || Site.Town!=0) continue;
            const int32 Worker=Site.Owner;
            R.Tree=Site.Item;
            Grab(R.Tree);
            R.Ok&=Site.Owner<0 && S.People[Worker].Site<0;
            break;
        }
        R.Ok&=R.Tree>=0;
    }
    if (TestPhase>=120 && TestPhase<152 && Held>=0)
        PullTree(1.f/60.f,T.Store+FVector(0,0,1200));
    if (TestPhase==152 && Held>=0)
    {
        DropPoint=T.Store;
        const int32 Before=T.Wood;
        Release(false,true);
        const int32 After=T.Wood+T.PendingTimber;
        R.Ok&=After>Before && Held<0 && Island->Items[R.Tree].bHarvested &&
            !S.OfferTree(*Island,R.Tree,0) && Before==T.Wood;
        UE_LOG(LogTemp,Display,TEXT("EDEN_GIFT before=%d after=%d item=%d"),Before,After,R.Tree);
    }
    DrawVillage();
    DrawHand(.016f);
    if (TestPhase==164) FScreenshotRequest::RequestScreenshot(TEXT("VillageGift.png"),false,false);
    if (TestPhase==265)
    {
        R.Ok&=S.Validate(*Island) && T.PendingTimber==0 && T.Gifted>0 && TimberCuts.IsEmpty();
        Restore();
        R.Ok&=Village && Village->Validate(*Island) && Village->Held<0;
        UE_LOG(LogTemp,Display,TEXT("EDEN_VILLAGER_HAND %s"),R.Ok ? TEXT("PASS") : TEXT("FAIL"));
        FPlatformMisc::RequestExit(false);
    }
}
