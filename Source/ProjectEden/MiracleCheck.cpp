#include "EdenCamera.h"
#include "EdenIsland.h"
#include "CitadelModel.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Texture2D.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

namespace
{
// Replay through the live sampler too. Irregular frame times cross the
// stop threshold even when the last frame is much shorter than the previous one.
bool CheckFreehand()
{
    int32 Total=0,Passed=0;
    auto Replay=[&](const TCHAR* Name,int32 Expected,bool Picker,TArray<FVector2D> P,int32 Pause=INDEX_NONE)
    {
        FEdenCalf Hand;
        Hand.SpellUntil=Picker ? 30. : 0.;
        int32 Hit=INDEX_NONE;
        auto Step=[&](FVector2D V,double Dt)
        {
            Hand.Time+=Dt;
            const int32 Type=Hand.SampleGesture(V+FVector2D(640,320),1000.,Dt);
            if (Type!=INDEX_NONE) Hit=Type;
        };
        for (int32 I=0;I<P.Num();++I)
        {
            Step(P[I],I%2 ? .022 : .015);
            if (I==Pause) Step(P[I],.16);
        }
        for (double Dt:{.035,.035,.038,.006,.02}) Step(P.Last(),Dt);
        ++Total;
        if (Hit==Expected && Hand.Signs==(Expected<0 ? 0 : 1)) ++Passed;
        else UE_LOG(LogTemp,Error,TEXT("EDEN_STROKE %s expected=%d got=%d signs=%d"),Name,Expected,Hit,Hand.Signs);
    };
    Replay(TEXT("reach S"),5,true,{{-210,79},{-160,35},{-87,9},{12,0},{70,0},{29,0},{0,30},{36,55},{91,69},{94,98},{55,117}});
    Replay(TEXT("small S"),5,true,{{20,2},{5,0},{0,15},{23,35},{21,55},{5,53}});
    Replay(TEXT("reverse S"),5,true,{{18,97},{77,103},{90,77},{46,56},{0,31},{12,9},{61,0}},3);
    const TArray<FVector2D> Heart={{50,90},{0,40},{4,10},{20,0},{50,10},{70,0},{90,10},{100,40},{80,60}};
    Replay(TEXT("open heart"),1,true,Heart);
    Replay(TEXT("leash heart"),1,false,Heart);
    Replay(TEXT("quick E"),0,false,{{75,0},{24,4},{0,25},{42,44},{3,62},{17,87},{85,94}});
    Replay(TEXT("zigzag"),2,false,{{0,87},{24,10},{46,78},{79,0},{105,83}});
    TArray<FVector2D> Square,Spiral,Loop;
    for (const auto& V:FEdenCalf::Symbol(3)) Square.Add(V.GetRotated(18.)*108.);
    for (int32 I=0;I<=24;++I)
    {
        Spiral.Add(FVector2D(-76.+2.45*I,0.).GetRotated(I*19.)*FVector2D(.67,1.));
        Loop.Add(FVector2D(53.,0.).GetRotated(I*15.));
    }
    Replay(TEXT("tilted square"),3,false,Square);
    Replay(TEXT("short spiral"),4,false,Spiral);
    Replay(TEXT("circle"),-1,false,Loop);
    Replay(TEXT("picker circle"),-1,true,Loop);
    Replay(TEXT("reach"),-1,true,{{0,10},{60,26},{115,40},{140,42},{196,48},{225,45}});
    Replay(TEXT("jitter"),-1,false,{{0,0},{4,7},{7,0},{10,8},{14,0},{18,6}});
    UE_LOG(LogTemp,Display,TEXT("EDEN_GESTURE_FREEHAND %s matched=%d total=%d"),Passed==Total ? TEXT("PASS") : TEXT("FAIL"),Passed,Total);
    return Passed==Total;
}

bool CheckSpellShapes()
{
    auto Classify=[](const TArray<FVector2D>& P,bool Choosing)
    {
        return FEdenCalf::Recognize(P,1.,Choosing);
    };
    bool Ok=Classify(FEdenCalf::Symbol(1),false)==1 && Classify(FEdenCalf::Symbol(1),true)==1 &&
        Classify(FEdenCalf::Symbol(5),false)==-1 && Classify(FEdenCalf::Symbol(5),true)==5 &&
        Classify(FEdenCalf::Symbol(0),true)==-1 && Classify(FEdenCalf::Symbol(2),true)==-1 &&
        Classify(FEdenCalf::Symbol(3),true)==-1 && Classify(FEdenCalf::Symbol(3),false)==3;
    TArray<FVector2D> Mirror=FEdenCalf::Symbol(4),Loop;
    for (auto& V:Mirror) V.X=1.-V.X;
    for (int32 I=0;I<=60;++I) Loop.Add(FVector2D(1.,0.).GetRotated(I*12.));
    Ok&=Classify(Mirror,false)==-1 && Classify(Loop,false)==-1 && Classify(Loop,true)==-1;
    FString Path;
    if (FParse::Value(FCommandLine::Get(),TEXT("EdenGestureSamples="),Path))
    {
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*Path) || Rows.Num()!=19)
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_GESTURE_SAMPLES missing or incomplete"));
            return false;
        }
        int32 Passed=0;
        for (const FString& Row:Rows)
        {
            TArray<FString> Values;
            Row.ParseIntoArrayWS(Values);
            if (Values.Num()<12 || Values.Num()%2) return false;
            const int32 Target=FCString::Atoi(*Values[1]);
            TArray<FVector2D> Points;
            for (int32 I=2;I<Values.Num();I+=2)
                Points.Emplace(FCString::Atod(*Values[I]),FCString::Atod(*Values[I+1]));
            const int32 Hit=Classify(Points,Target==1 || Target==5);
            if (Hit==Target) ++Passed;
            else UE_LOG(LogTemp,Error,TEXT("EDEN_GESTURE_SAMPLE name=%s expected=%d got=%d"),*Values[0],Target,Hit);
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_GESTURE_SAMPLES matched=%d total=%d"),Passed,Rows.Num());
        Ok&=Passed==Rows.Num();
    }
    return Ok;
}
}


void AEdenCamera::TestMiracles(float Seconds,int32 Frame,bool& Ok)
{
    auto& S=*Village;
    auto& M=S.Magic;
    auto& T=S.Towns[S.TempleTown];
    auto Check=[&](bool Valid,const TCHAR* Label)
    {
        if (!Valid) UE_LOG(LogTemp,Error,TEXT("EDEN_MAGIC check=%s frame=%d"),Label,Frame);
        Ok&=Valid;
    };
    auto AimAt=[&](FVector Point)
    {
        const FVector D=Point-GetActorLocation();
        const double Scale=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.))*(D|GetActorForwardVector()));
        Pointer=Screen*.5+FVector2D(D|GetActorRightVector(),-(D|GetActorUpVector()))*Scale;
        TracePointer();
    };
    auto CourtView=[&]()
    {
        TempleView();
        Focus=DesiredFocus=Island->Grid.SourceXY(S.WorshipCenter);
        Arm=DesiredArm=48.;
        Tilt=DesiredTilt=41.;
        Azimuth=DesiredAzimuth=Island->Citadel ? 7.-Island->Citadel->Orientation.Rotator().Yaw : 7.;
        TargetHeight=2.3;
        UpdatePose(0);
        Pointer=Screen*FVector2D(.36,.6);
    };
    auto VisiblePatient=[&]()
    {
        int32 Index=INDEX_NONE;
        double Best=-1.;
        for (int32 I=0;I<S.People.Num();++I)
        {
            const auto& P=S.People[I];
            const double D=FVector::DistSquared2D(P.Position,S.TempleCenter);
            if (P.bPraying && D>Best) { Best=D; Index=I; }
        }
        return Index;
    };
    auto PatientView=[&](const FVillager& P)
    {
        Focus=DesiredFocus=Island->Grid.SourceXY(P.Position);
        Arm=DesiredArm=10.;
        Tilt=DesiredTilt=40.;
        Azimuth=DesiredAzimuth=90.-(P.Position-S.WorshipCenter).Rotation().Yaw;
        TargetHeight=.65;
        UpdatePose(0);
        Pointer=Screen*.5;
    };
    if (FParse::Param(FCommandLine::Get(),TEXT("EdenGestureTest")))
    {
        if (!Calf)
        {
            UE_LOG(LogTemp,Error,TEXT("EDEN_GESTURE FAIL hand initialization"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        auto& C=*Calf;
        const int32 Hz=FMath::RoundToInt(1./Seconds);
        // Leave one second for scenery streaming and let both voice lines finish.
        const double Time=double(Frame-1)/Hz-1.;
        const bool Film=FParse::Param(FCommandLine::Get(),TEXT("EdenChargeFilm"));
        auto At=[&](double T0){ return Frame==1+Hz+FMath::RoundToInt(T0*Hz); };
        if (Frame==1)
        {
            Check(CheckSpellShapes(),TEXT("gesture classifier"));
            Check(CheckFreehand(),TEXT("freehand sampler"));
            S.SetWorshipPercent(18);
            for (int32 N=0;N<120 && S.Praying<8;++N) TickVillage(1.);
            Check(S.Praying>=5,TEXT("gesture prayer"));
            M.Mana=M.FoodCost-2.3*S.Praying*M.Rate/S.Step;
            VillageView();
            C.Cancel();
        }
        TickVillage(Seconds);
        // Drive the same pointer and input path as normal play. Vary size,
        // timing and aspect, with a small wobble, a reach and an in-stroke pause.
        auto Trace=[&](int32 Shape,double Start,double Duration,double X,double Size)
        {
            const auto& P=C.Symbol(Shape);
            double U=FMath::Clamp((Time-Start)/Duration,0.,1.);
            if (Shape==5) U=(U-FMath::Clamp(U-.32,0.,.14))/.86;
            const double Progress=FMath::Clamp(U,0.,1.)*(P.Num()-1);
            const int32 I=FMath::Min(P.Num()-2,int32(Progress));
            const auto Q=FMath::Lerp(P[I],P[I+1],Progress-I)+FVector2D(.008*FMath::Sin(17.*U),.01*FMath::Cos(13.*U));
            return Screen*FVector2D(X,.47)+(Q-FVector2D(.5,.5))*FVector2D(1.,.92)*(Size*Screen.Y);
        };
        if (Time<8.55)
        {
            Pointer=FMath::Lerp(Trace(4,.38,1.3,.68,.26),Trace(5,2.7,1.05,.68,.24),FMath::SmoothStep(2.05,2.31,Time));
            Pointer=FMath::Lerp(Pointer,Screen*.5,FMath::SmoothStep(4.18,5.25,Time));
        }
        else if (Time<15.)
        {
            if (At(8.55))
            {
                Check(T.HandFoodDelta>0 && M.OpenHorn() && !M.Flowing,TEXT("gesture portion"));
                const double Refund=M.Mana+M.Reserved();
                TempleCommand(TemplePanel::Cancel);
                Check(M.Dismissing() && M.Dismissed==EMiracle::Food && M.DismissScale>0. &&
                    !M.OpenHorn() && M.Selected==EMiracle::None && FMath::IsNearlyEqual(M.Mana,Refund,1.e-5),TEXT("horn dismissal"));
                M.Mana=M.HealCost;
            }
            Pointer=FMath::Lerp(Trace(4,9.34,1.12,.65,.22),Trace(1,11.22,1.,.65,.23),FMath::SmoothStep(10.74,10.96,Time));
            Pointer=FMath::Lerp(Screen*.5,Pointer,FMath::SmoothStep(9.03,9.24,Time));
        }
        if (At(15.))
        {
            const int32 Patient=VisiblePatient();
            Check(Patient>=0,TEXT("gesture patient"));
            if (Patient>=0)
            {
                S.People[Patient].Health=.3f;
                PatientView(S.People[Patient]);
            }
        }
        if (Time>15.76) Pointer=Screen*FVector2D(.5+.25*FMath::SmoothStep(15.76,16.42,Time),.5);
        const bool Heal=At(15.6);
        HandFrame(Seconds,At(7.65)||Heal,At(8.2)||Heal,Time>=7.65 && Time<8.2,false,false);
        if (Time<1.68) Check(C.Signs==0 && C.MagicStroke.IsEmpty(),TEXT("early spiral"));
        if (At(1.95) || At(10.68)) Check(C.SpellUntil>C.Time && !C.Attached && M.Selected==EMiracle::None,TEXT("spell picker"));
        if (At(3.43)) Check(C.SpellUntil>C.Time && C.Signs==1,TEXT("incomplete S"));
        if (At(4.)) Check(M.Selected==EMiracle::Food && M.Charging(S.Praying),TEXT("gesture food charge"));
        if (At(5.55)) Check(M.Aiming() && M.Selected==EMiracle::Food,TEXT("gesture horn"));
        if (At(12.55)) Check(M.Aiming() && M.Selected==EMiracle::Heal && !C.Attached,TEXT("gesture heart"));
        if (!Film)
        {
            if (At(1.95)) FScreenshotRequest::RequestScreenshot(TEXT("GestureSpiral.png"),false,false);
            if (At(4.)) FScreenshotRequest::RequestScreenshot(TEXT("GestureFood.png"),false,false);
            if (At(12.55)) FScreenshotRequest::RequestScreenshot(TEXT("GestureHeal.png"),false,false);
        }
        if (Frame==18*Hz)
        {
            Check(M.Selected==EMiracle::None && M.Effect==EMiracle::Heal && C.Signs==4 && !C.Attached && C.SpellUntil==0.,TEXT("gesture cast"));
            using Cue=EEdenCue;
            Check(Soundscape && Soundscape->Ready() && Soundscape->Plays(Cue::MiracleGesture)==4 &&
                Soundscape->Plays(Cue::MiracleCancel)==1 &&
                Soundscape->Plays(Cue::MiracleFoodVoice)==1 && Soundscape->Plays(Cue::MiracleHealVoice)==1 &&
                Soundscape->Plays(Cue::MiracleSelect)==0 && Soundscape->Plays(Cue::MiracleFail)==0 &&
                Soundscape->Plays(Cue::MiracleFood)==1 && Soundscape->Plays(Cue::MiracleHeal)==1,TEXT("gesture audio"));
            if (!Film)
            {
                // Check the timeout boundary without waiting for a real 30-second pause.
                C.SpellUntil=C.Time;
                HandFrame(Seconds,false,false,false,false,false);
                Check(C.SpellUntil==0.,TEXT("picker timeout"));
                C.SpellUntil=C.Time+M.GestureTimeout;
                const double Mana=M.Mana;
                for (int32 I=0;I<5;++I)
                {
                    Pointer=Screen*FVector2D(I%2 ? .77 : .59,.53);
                    HandFrame(Seconds,false,false,false,false,false);
                }
                Check(C.SpellUntil==0. && C.Signs==4 && M.Mana==Mana && M.Dismissing() &&
                    Soundscape && Soundscape->Plays(Cue::MiracleCancel)==2,TEXT("shake cancels picker"));
            }
            UE_LOG(LogTemp,Display,TEXT("EDEN_GESTURE %s hz=%d signs=%d portions=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,C.Signs,T.HandFoodDelta);
            if (!Film) FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("EdenCastFilm")))
    {
        auto At=[&](double Tm){return Frame==1+FMath::RoundToInt(Tm/Seconds);};
        const double Tm=(Frame-1)*double(Seconds);
        if (Frame==1)
        {
            S.SetWorshipPercent(18);
            for (int32 N=0;N<120 && S.Praying<8;++N) TickVillage(1.);
            Check(S.Praying>=5,TEXT("film prayer"));
            // Fast-forward the initial reserve, then charge the final second live.
            M.Mana=M.FoodCost-10.*S.Praying*M.Rate;
            CourtView();
            AimAt(M.Symbols[1]);
        }
        TickVillage(Seconds);
        if (Tm<1.78)
        {
            AimAt(M.Symbols[1]);
            Pointer=FMath::Lerp(Pointer,Screen*FVector2D(.74,.52),FMath::SmoothStep(.54,1.42,Tm));
        }
        if (At(1.8)) { VillageView(); Pointer=Screen*.5; }
        if (At(3.9))
        {
            Check(T.HandFoodDelta>0 && T.HandFoodDelta==M.Units && M.OpenHorn() && !M.Flowing,TEXT("film pause"));
            CourtView();
            AimAt(S.WorshipCenter+FVector(0,0,M.BowlHeight));
        }
        if (At(7.2))
        {
            Check(M.Units==M.FoodUnits && !M.Aiming() && S.WorshipFood()>0,TEXT("film empty"));
            M.Mana=M.HealCost;
        }
        if (Tm>=7.18 && Tm<8.38)
        {
            AimAt(M.Symbols[0]);
            Pointer=FMath::Lerp(Pointer,Screen*FVector2D(.16,.47),FMath::SmoothStep(7.61,8.24,Tm));
        }
        if (At(8.4))
        {
            const int32 Person=VisiblePatient();
            Check(Person>=0,TEXT("film patient"));
            if (Person>=0)
            {
                auto& P=S.People[Person];
                P.Health=.3f;
                PatientView(P);
            }
        }
        if (Tm>9.15) Pointer=Screen*FVector2D(.5+.26*FMath::SmoothStep(9.15,9.76,Tm),.5);
        const bool Click=At(.4) || At(7.5) || At(9.);
        const bool Press=At(2.1) || At(4.3);
        const bool Release=At(3.4) || At(7.1);
        const bool Down=(Tm>=2.1 && Tm<3.4) || (Tm>=4.3 && Tm<7.1);
        HandFrame(Seconds,Click || Press,Click || Release,Down,false,false);
        if (At(1.7)) Check(M.Aiming() && M.Selected==EMiracle::Food,TEXT("film horn"));
        if (At(8.)) Check(S.NoticeEnd<=S.Time,TEXT("new selection clears last cast"));
        if (At(9.)) Check(!M.Aiming() && M.Effect==EMiracle::Heal,TEXT("film heal"));
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("EdenChargeFilm")))
    {
        const double Tm=(Frame-1)*double(Seconds);
        const int32 Apple=1+FMath::RoundToInt(.6/Seconds),Heart=1+FMath::RoundToInt(5.5/Seconds);
        if (Frame==1)
        {
            S.SetWorshipPercent(18);
            for (int32 N=0;N<120 && S.Praying<8;++N) TickVillage(1.);
            Check(S.Praying>=5,TEXT("film prayer"));
            // The camera cuts compare a low reserve, half a horn and a nearly full heart.
            M.Mana=.05*M.FoodCost;
            CourtView();
            AimAt(M.Symbols[1]);
        }
        TickVillage(Seconds);
        if (Frame==Apple) AimAt(M.Symbols[1]);
        if (Tm>=1.45 && Tm<3.75)
        {
            AimAt(M.Symbols[1]);
            Pointer=FMath::Lerp(Pointer,Screen*FVector2D(.82,.74),FMath::SmoothStep(1.45,2.60,Tm));
        }
        if (Frame==1+FMath::RoundToInt(3.75/Seconds))
        {
            M.Mana=.5*M.FoodCost;
            AgoraView();
            Arm=DesiredArm=21.;
            UpdatePose(0);
        }
        if (Tm>=3.75 && Tm<5.15)
            Pointer=Screen*FVector2D(.32+.39*FMath::SmoothStep(3.8,5.1,Tm),.64);
        if (Frame==1+FMath::RoundToInt(5.15/Seconds))
        {
            M.Mana=M.HealCost-4.45*S.Praying*M.Rate/S.Step;
            CourtView();
            AimAt(M.Symbols[0]);
        }
        if (Frame==Heart) AimAt(M.Symbols[0]);
        if (Tm>=6.15)
        {
            AimAt(M.Symbols[0]);
            // Repeat the low-power view on the same patch of grass.
            Pointer=FMath::Lerp(Pointer,Screen*FVector2D(.82,.74),FMath::SmoothStep(6.15,7.35,Tm));
        }
        const bool Click=Frame==Apple || Frame==Heart;
        HandFrame(Seconds,Click,Click,false,false,false);
        if (Frame==Apple || Frame==Heart)
            Check(M.Charging(S.Praying) && M.Source==(Frame==Apple ? 1 : 0),TEXT("film selected"));
        if (Tm>10.9) Check(M.Aiming(),TEXT("film charged"));
        return;
    }
    if (Frame==1)
    {
        // Exercise the same integrated phase used by the hand at this run's frame rate.
        FTempleMagic Probe;
        Probe.Selected=EMiracle::Food;
        Probe.FoodCost=M.FoodCost;
        double PreviousRate=0.;
        for (double Level:{.1,.5,.9})
        {
            Probe.Mana=Level*Probe.FoodCost;
            Probe.ChargePhase=0.;
            const int32 Frames=FMath::RoundToInt(2./Seconds);
            int32 Cycles=0;
            for (int32 I=0;I<Frames;++I)
            {
                const double Before=Probe.ChargePhase;
                Probe.AdvanceChargePulse(Seconds,1);
                if (Probe.ChargePhase<Before) ++Cycles;
            }
            const double Rate=(Cycles+Probe.ChargePhase)/(Frames*Seconds);
            Check(Rate>PreviousRate && FMath::IsNearlyEqual(Rate,Probe.ChargeHz(),1.e-5),TEXT("charge cadence"));
            PreviousRate=Rate;
            UE_LOG(LogTemp,Display,TEXT("EDEN_PULSE level=%.2f cyclesPerSecond=%.4f"),Level,Rate);
        }
        Probe.AdvanceChargePulse(Seconds,0);
        Check(Probe.ChargePhase==0.,TEXT("no pulse without prayer"));
        Probe.Mana=Probe.FoodCost;
        Probe.AdvanceChargePulse(Seconds,1);
        Check(Probe.ChargePhase==0.,TEXT("charged pulse stopped"));
        Probe.StoredAtPick=true;
        for (int32 I=0;I<FMath::RoundToInt(1./Seconds);++I) Probe.AdvanceChargePulse(Seconds,0);
        Check(Probe.ChargePhase==1.,TEXT("stored power pulse ended"));
        Check(TemplePanel::Hit(FVector2D(897,132),1100,false)==TemplePanel::Heal &&
              TemplePanel::Hit(FVector2D(996,132),1100,false)==TemplePanel::Food &&
              TemplePanel::Hit(FVector2D(996,132),1100,true)==TemplePanel::None,TEXT("buttons"));
        TempleView();
        if (FParse::Param(FCommandLine::Get(),TEXT("EdenRequireCitadel")))
            Check(Island->Citadel.IsValid(),TEXT("imported citadel required"));
        if (Island->Citadel)
        {
            const auto& C=*Island->Citadel;
            if (FParse::Param(FCommandLine::Get(),TEXT("EdenRequireCitadel")))
                Check(C.HasSpells() && C.HasCasting() && C.Parts[FCitadelModel::PitFood].IsValid() &&
                    C.Parts[FCitadelModel::PitWood].IsValid(),TEXT("spell bundle required"));
            if (C.HasSpells())
            {
                Check(C.Parts[FCitadelModel::Column].IsValid() && C.ChargeRing.IsValid() &&
                    C.ChargeRing->GetSizeX()==64 && C.ChargeRing->GetSizeY()==64,TEXT("light layers"));
                for (int32 I=0;I<4;++I)
                    Check(C.Signs[I].IsValid() && C.Holders[I].IsValid() &&
                        C.Signs[I]->GetNumSections()==(I%2 ? 2 : 1) &&
                        FVector::Dist(C.Holders[I]->GetComponentLocation(),M.Symbols[I])<500.,TEXT("mounted symbol"));
            }
            Check(C.Mounts[8].Equals(S.WorshipCenter) && C.Parts[FCitadelModel::Tower].IsValid() &&
                C.Parts[FCitadelModel::Worship].IsValid() && C.Parts[FCitadelModel::Altar].IsValid(),TEXT("imported meshes"));
            AimAt(C.Point(FVector(-770,-928,240)));
            Check(C.Hit(GetActorLocation(),DropPoint,true),TEXT("entrance"));
            Check(!C.Hit(GetActorLocation(),C.Point(FVector(0,0,4000.)),true),TEXT("outside entrance"));
        }
        AimAt(S.TempleCenter+FVector(0,0,1240.));
        Check(TempleHit() && M.Mana==0 && S.PrayerTarget==0,TEXT("temple"));
        const int32 Child=S.People.IndexOfByPredicate([](const auto& P){return P.Life==EVillageLife::Child;});
        const int32 Foreign=S.People.IndexOfByPredicate([&](const auto& P){return P.Town!=S.TempleTown && P.FitForPrayer();});
        Check(Child>=0 && Foreign>=0 && !S.AssignPrayer(Child,true) && !S.AssignPrayer(Foreign,true),TEXT("eligibility"));
        AgoraView();
        AimAt(M.TotemHead(0));
        HandFrame(Seconds,true,false,true,false,false);
        Pointer.Y-=Screen.Y*.063;
        HandFrame(Seconds,false,true,false,false,false);
        Check(S.PrayerTarget==8 && S.WorshipPercent==18,TEXT("drag"));
        AimAt(M.Symbols[3]);
        HandFrame(Seconds,false,false,false,false,false);
        Check(M.Hot==3,TEXT("agora food hover"));
        AimAt(M.Symbols[2]);
        HandFrame(Seconds,true,true,false,false,false);
        if (M.Source!=2)
        {
            const FVector Eye=GetActorLocation();
            UE_LOG(LogTemp,Error,TEXT("EDEN_MAGIC agora hot=%d visible=%d depth=%.1f hit=%.1f box=%s drop=%s symbol=%s"),
                M.Hot,S.WorshipVisible(Eye,M.Symbols[2]),FVector::Distance(Eye,M.Symbols[2]),FVector::Distance(Eye,DropPoint),
                *Island->Items[T.Belief.AgoraItem].Bounds.ToString(),*DropPoint.ToString(),*M.Symbols[2].ToString());
        }
        Check(M.Selected==EMiracle::Heal && M.Source==2,TEXT("agora symbol"));
        Check(!S.CastMiracle(T.Store,-1),TEXT("empty"));
    }
    if (Frame<=165) TickVillage(1.);
    else TickVillage(.1);
    if (Frame==3)
    {
        Pointer=Screen*FVector2D(.26,.65);
        HandFrame(Seconds,true,true,false,false,false);
        Check(S.PrayerTarget==8 && M.Mana==0 && M.Selected==EMiracle::Heal,TEXT("unready"));
    }
    if (Frame==8) FScreenshotRequest::RequestScreenshot(TEXT("MagicAgora.png"),false,false);
    if (Frame==16) TempleView();
    if (Frame==5) Check(!S.Praying && M.Mana==0,TEXT("walking"));
    if (Frame==89)
    {
        CourtView();
        AimAt(M.Symbols[1]);
        HandFrame(Seconds,true,true,false,false,false);
        Check(M.Source==1 && M.Selected==EMiracle::Food,TEXT("charge from apple"));
    }
    if (Frame==96) Pointer=Screen*FVector2D(.82,.74);
    if (Frame==102) AimAt(S.WorshipCenter+FVector(0,0,M.BowlHeight));
    if (Frame==106)
    {
        AgoraView();
        Arm=DesiredArm=21.;
        UpdatePose(0);
        Pointer=Screen*FVector2D(.34,.59);
    }
    if (Frame==94 || Frame==100 || Frame==105 || Frame==111)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_CHARGE frame=%d praying=%d mana=%.2f ready=%d"),Frame,S.Praying,M.Mana,M.Aiming());
        Check(M.Charging(S.Praying) && M.Mana>0,TEXT("live transfer"));
        const TCHAR* CaptureName=Frame==94 ? TEXT("MagicStill.png") : Frame==100 ? TEXT("MagicCharge.png") :
            Frame==105 ? TEXT("MagicNear.png") : TEXT("MagicAway.png");
        FScreenshotRequest::RequestScreenshot(CaptureName,false,false);
    }
    if (Frame==112)
    {
        Azimuth=DesiredAzimuth=-(M.PoleBase-S.WorshipCenter).Rotation().Yaw;
        UpdatePose(0);
        Pointer=Screen*FVector2D(.63,.32);
    }
    if (Frame==114)
    {
        Check(((S.WorshipCenter-GetActorLocation())|GetActorForwardVector())<0. && M.Charging(S.Praying),
            TEXT("altar behind camera"));
        FScreenshotRequest::RequestScreenshot(TEXT("MagicBehind.png"),false,false);
    }
    if (Frame==115)
    {
        CourtView();
        AimAt(M.Symbols[0]);
        HandFrame(Seconds,true,true,false,false,false);
        Check(M.Source==0 && M.Selected==EMiracle::Heal,TEXT("switch charge"));
        Pointer=Screen*FVector2D(.19,.62);
    }
    if (Frame==165)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_PRAYER assigned=%d praying=%d mana=%.2f"),S.PrayerTarget,S.Praying,M.Mana);
        Check(S.Praying>0 && M.Aiming() && S.Validate(*Island),TEXT("generated"));
        TempleCommand(TemplePanel::Cancel);
        Pointer=Screen*FVector2D(.32,.68);
    }
    if (Frame==150)
    {
        CourtView();
        Pointer=Screen*FVector2D(.1,.76);
    }
    if (Frame==160)
    {
        if (Island->Citadel && Island->Citadel->HasSpells())
        {
            auto* Light=Island->Citadel->Light.Get();
            for (int32 I=0;I<FCitadelModel::LayerCount;++I)
                Check(Light->GetProcMeshSection(I) && Light->IsMeshSectionVisible(I),TEXT("light section"));
        }
        FScreenshotRequest::RequestScreenshot(TEXT("MagicReady.png"),false,false);
    }
    if (Frame==161) TempleView();
    if (Frame==173) FScreenshotRequest::RequestScreenshot(TEXT("MagicTemple.png"),false,false);
    if (Frame==174) CourtView();
    if (Frame==175) FScreenshotRequest::RequestScreenshot(TEXT("MagicHands.png"),false,false);
    if (Frame==176)
    {
        AimAt(M.Symbols[0]);
        HandFrame(Seconds,true,true,false,false,false);
        Check(M.Selected==EMiracle::Heal && M.Source==0,TEXT("wall heal"));
    }
    if (Frame==178) FScreenshotRequest::RequestScreenshot(TEXT("MagicCourt.png"),false,false);
    if (Frame==180)
    {
        const double Before=M.Mana;
        Check(!S.CastMiracle(FVector::ZeroVector,-1) && M.Mana==Before,TEXT("miss"));
        const int32 Person=VisiblePatient();
        if (Person>=0)
        {
            auto& P=S.People[Person];
            P.Health=.3f;
            PatientView(P);
            HandFrame(Seconds,true,true,false,false,false);
            Check(P.Health==1 && M.Mana==Before-M.HealCost && M.Selected==EMiracle::None,TEXT("heal"));
        }
        else Check(false,TEXT("dancer"));
    }
    if (Frame==186) FScreenshotRequest::RequestScreenshot(TEXT("MagicHeal.png"),false,false);
    if (Frame==200)
    {
        S.SetWorshipPercent(0);
        const double Before=M.Mana;
        TickVillage(1.);
        Check(!S.Praying && S.PrayerTarget==0 && M.Mana==Before && S.Validate(*Island),TEXT("recall"));
        CourtView();
        M.Mana=M.FoodCost;
        AimAt(M.Symbols[1]);
        HandFrame(Seconds,true,true,false,false,false);
        Check(M.Selected==EMiracle::Food && M.Source==1,TEXT("wall food"));
        VillageView();
        TempleCommand(TemplePanel::Cancel);
        Check(M.Mana==M.FoodCost && !M.Aiming(),TEXT("refund"));
        TempleCommand(TemplePanel::Food);
        Check(!S.CastMiracle(FVector(1.e6,1.e6,0),-1) && M.Mana==M.FoodCost,TEXT("bad ground"));
        Pointer=Screen*.5;
    }
    if (Frame==204) FScreenshotRequest::RequestScreenshot(TEXT("MagicHorn.png"),false,false);
    // One second over the store, a release, then empty the same horn at the bowl.
    if ((Frame>=206 && Frame<=215) || (Frame>=223 && Frame<=252))
    {
        HandFrame(.1f,Frame==206 || Frame==223,false,true,false,false);
        if (Frame==206)
        {
            Check(M.Pouring() && M.Mana==0 && M.Delivery==S.TempleTown && M.Units==M.FoodAt(.1) &&
                T.HandFoodDelta==M.Units,TEXT("supply"));
            Check(T.Observation.Event==EBeliefEvent::Spell && T.Observation.RadiusMetres==60.,TEXT("witnesses"));
        }
        if (Frame==212) FScreenshotRequest::RequestScreenshot(TEXT("MagicFood.png"),false,false);
        if (Frame==223) Check(M.Pouring() && M.Delivery<0 && S.IsWorshipSite(M.Origin) &&
            FVector::Dist2D(M.Origin,S.WorshipCenter)>410.,TEXT("bowl"));
        if (Frame==243) FScreenshotRequest::RequestScreenshot(TEXT("MagicGrain.png"),false,false);
        if (Frame==252)
        {
            UE_LOG(LogTemp,Display,TEXT("EDEN_CAST store=%d court=%d total=%d held=%.3f"),T.HandFoodDelta,S.WorshipFood(),M.Units,M.PourTime);
            Check(!M.Aiming() && !M.Flowing && M.Units==M.FoodUnits && T.HandFoodDelta+S.WorshipFood()==M.FoodUnits &&
                S.Validate(*Island),TEXT("balance"));
        }
        return;
    }
    if (Frame==221) FScreenshotRequest::RequestScreenshot(TEXT("MagicPaused.png"),false,false);
    if (Frame==222)
    {
        Check(!M.Pouring() && M.OpenHorn() && M.Units==M.FoodAt(1.) && T.HandFoodDelta==M.Units &&
            M.Mana==0 && S.Validate(*Island),TEXT("paused"));
        CourtView();
        AimAt(S.WorshipCenter+FVector(0,0,M.BowlHeight));
    }
    if (Frame==258) Pointer=Screen*FVector2D(.36,.6);
    if (Frame==294) FScreenshotRequest::RequestScreenshot(TEXT("MagicMeal.png"),false,false);
    if (Frame==295)
    {
        const int32 AtSite=S.WorshipFood();
        Check(S.Supply.Piles.Num()==1 && AtSite==M.FoodUnits-M.FoodAt(1.),TEXT("pile"));
        const int32 Adult=S.People.IndexOfByPredicate([&](const auto& P){return P.Town==S.TempleTown && P.FitForPrayer() && !P.Amount && !P.bMeal;});
        if (Adult>=0) S.Pickup(Adult);
        TempleView();
        AimAt(S.TempleCenter+FVector(0,0,1150));
        Check(Adult>=0 && VillageInput(false) && S.People[Adult].bWorshipper && S.Validate(*Island),TEXT("hand"));
        Check(AtSite>0 && S.WorshipFood()==AtSite,TEXT("food at site"));
        if (Adult>=0)
        {
            auto& Guest=S.People[Adult];
            Check(S.IsWorshipSite(Guest.Position),TEXT("landed on site"));
            Guest.Hunger=.91f;
            Guest.Energy=.98f;
            const int32 Meal=T.Appetite(Guest);
            for (int32 J=0;J<180 && S.WorshipMeals==0;++J) TickVillage(.1);
            UE_LOG(LogTemp,Display,TEXT("EDEN_COURT food=%d meals=%d hunger=%.2f task=%d amount=%d worship=%d pos=%.2f"),S.WorshipFood(),S.WorshipMeals,Guest.Hunger,int32(Guest.Task),Guest.Amount,int32(Guest.bWorshipper),FVector::Dist2D(S.WorshipCenter,Guest.Position));
            Check(S.WorshipMeals==1 && S.WorshipFood()==AtSite-Meal && Guest.Hunger<.1f && S.Validate(*Island),TEXT("ate"));
        }
        TickVillage(4.);
        Check(S.Validate(*Island),TEXT("after meal"));
        if (Adult>=0)
        {
            S.People[Adult].Energy=.02f;
            S.RefreshWorship();
            Check(S.PrayerTarget==1 && !S.People[Adult].bWorshipper,TEXT("rest relief"));
        }
        S.SetWorshipPercent(0);
        S.SetWorshipPercent(5);
        AgoraView();
        AimAt(M.TotemHead(S.WorshipPercent));
        const int32 Count=S.PrayerTarget;
        TArray<int32> Prior;
        for (const auto& Guest:S.People) if (Guest.bWorshipper) Prior.Add(Guest.Id);
        HandFrame(Seconds,true,true,false,false,false);
        Check(S.PrayerTarget==Count && Prior.ContainsByPredicate([&](int32 Id){return !S.People[Id].bWorshipper;}),TEXT("tap"));
        S.SetWorshipPercent(0);
        M.Mana=M.HealCost;
        S.SelectMiracle(EMiracle::Heal);
        FEdenCalf Sample;
        Sample.Feet=T.Store;
        Sample.Damage=.5;
        Check(S.CastMiracle(T.Store,-1,&Sample) && Sample.Damage==0 && !M.Mana,TEXT("calf"));
        M.Mana=M.FoodCost;
        S.SelectMiracle(EMiracle::Food);
        const int32 Limit=T.MaxFood,Before=T.HandFoodDelta;
        T.MaxFood=T.Food+T.IncomingFood;
        Check(S.PourFood(T.Store,S.TempleTown,M.PourDuration),TEXT("overflow cast"));
        T.MaxFood=Limit;
        Check(S.Supply.Piles.Num()==2 && S.Supply.Piles.Last().Count==M.FoodUnits &&
            T.HandFoodDelta==Before && S.Validate(*Island),TEXT("overflow"));
        M.Mana=M.FoodCost;
        S.SelectMiracle(EMiracle::Food);
        Check(S.CastMiracle(T.Store,S.TempleTown) && M.Units==M.FirstDrop,TEXT("initial dose"));
        M.Flowing=false;
        Check(!S.PourFood(FVector(1.e6,1.e6,0),-1,1.) && M.Units==M.FirstDrop,TEXT("invalid target"));
        Check(S.CastMiracle(T.Store,S.TempleTown) && T.HandFoodDelta==Before+M.FirstDrop,TEXT("no free refill"));
        const double Refund=M.FoodCost*(1.-double(M.FirstDrop)/M.FoodUnits);
        S.SelectMiracle(EMiracle::Heal);
        S.SelectMiracle(EMiracle::None);
        Check(FMath::IsNearlyEqual(M.Mana,Refund) && !M.OpenHorn() && S.Validate(*Island),TEXT("partial refund"));
        // Use the runtime timestep too. The fixed screenshots above intentionally
        // sample the same moments at every test frequency.
        const int32 Hz=FMath::RoundToInt(1.f/Seconds);
        const int32 StartDelta=T.HandFoodDelta;
        M.Mana=M.FoodCost;
        S.SelectMiracle(EMiracle::Food);
        const int32 Frames=FMath::RoundToInt(M.PourDuration/Seconds);
        for (int32 I=0;I<Frames;++I)
        {
            Check(S.PourFood(T.Store,S.TempleTown,Seconds),TEXT("frame delivery"));
            if (I+1==Hz) Check(T.HandFoodDelta-StartDelta==M.FoodAt(1.),TEXT("one second delivery"));
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_DOSE hz=%d frames=%d total=%d"),Hz,Frames,T.HandFoodDelta-StartDelta);
        Check(T.HandFoodDelta-StartDelta==M.FoodUnits && !M.Flowing && !M.Aiming() && M.Mana==0 &&
            S.Validate(*Island),TEXT("frame balance"));
        if (Soundscape)
        {
            const int32 Heal=Soundscape->Plays(EEdenCue::MiracleHeal);
            const int32 Food=Soundscape->Plays(EEdenCue::MiracleFood);
            const int32 Select=Soundscape->Plays(EEdenCue::MiracleSelect);
            const int32 Fail=Soundscape->Plays(EEdenCue::MiracleFail);
            const int32 Flow=Soundscape->Plays(EEdenCue::MiracleCharge);
            const int32 Ready=Soundscape->Plays(EEdenCue::MiracleReady);
            const int32 NamesHeal=Soundscape->Plays(EEdenCue::MiracleHealVoice);
            const int32 NamesFood=Soundscape->Plays(EEdenCue::MiracleFoodVoice);
            UE_LOG(LogTemp,Display,TEXT("EDEN_MAGIC_SOUND heal=%d food=%d select=%d fail=%d flow=%d ready=%d healVoice=%d foodVoice=%d"),
                Heal,Food,Select,Fail,Flow,Ready,NamesHeal,NamesFood);
            Check(Flow>=2 && Ready>0 && NamesHeal==3 && NamesFood==3,TEXT("charge sounds"));
            Check(Heal==1 && Food==2 && Select>=1 && Fail==1,TEXT("sound"));
        }
        InitVillage();
        Check(Village && Village->Magic.Mana==0 && !Village->PrayerTarget && Village->Validate(*Island),TEXT("reset"));
        UE_LOG(LogTemp,Display,TEXT("EDEN_MAGIC %s hz=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),FMath::RoundToInt(1.f/Seconds));
        FPlatformMisc::RequestExit(false);
        return;
    }
    HandFrame(Seconds,false,Frame==216 || Frame==253,false,false,false);
}
