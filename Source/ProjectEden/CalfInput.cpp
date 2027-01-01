#include "EdenCamera.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "CalfVisual.h"
#include "VillageSimulation.h"

void AEdenCamera::TraceCalf()
{
    if (!Calf) return;
    auto& C=*Calf;
    C.Hovered=C.Pettable=false;
    if (Held>=0 || Village->Held>=0 || bDrag || bChord || Village->Supply.Moving) return;
    const FVector Eye=GetActorLocation();
    const FVector Delta=C.Feet+FVector(0,0,320)-Eye;
    if ((Delta-Ray*(Ray|Delta)).SizeSquared()>FMath::Square(465.)) return;
    double Depth=C.Close ? 26000. : FMath::Min(26000.,FVector::Distance(Contact,Eye));
    if (!C.Art->Hit(Eye,Ray,Depth,C.Pettable)) return;
    if (!C.Close && Island->TraceScenery(Eye,Ray,Depth)>=0) return;
    C.Hovered=true;
    Contact=Eye+Ray*Depth;
    Hover=Village->Hover=Village->StoreHover=-1;
    Village->Supply.HoverKind=EVillageResource::None;
}

bool AEdenCamera::CalfInput(bool Pressed,bool Released,double Seconds,bool Select)
{
    if (!Calf) return false;
    using ActionType=FEdenCalf::EInput;
    auto& C=*Calf;
    auto& H=Village->Supply;
    if (bDrag || bChord || Held>=0 || Village->Held>=0 || H.Moving || TapRock>=0)
    {
        C.Cancel();
        return false;
    }
    if (C.Input==ActionType::Reel || C.Input==ActionType::Order)
        return LeadInput(Pressed,Released,Seconds);
    if (Pressed)
    {
        if (!C.Hovered || H.Busy()) C.MealTime=-100.;
        C.Down=Pointer;
        C.PressTime=C.Time;
        if (H.Busy())
        {
            if (!C.Hovered || H.Kind!=EVillageResource::Food) return false;
            C.Input=ActionType::Feed;
        }
        else if (C.Hovered) { BeginContact(); C.Released=Released; }
        else
        {
            if (!C.Attached || !LeadInput(Pressed,Released,Seconds)) return false;
        }
        if (auto* PC=Cast<AEdenController>(GetController())) PC->RightPressPixel.Reset();
    }
    if (C.Input==ActionType::Feed)
    {
        const double AgeNow=C.Time-C.PressTime;
        if (!C.Hovered) C.Input=ActionType::Idle;
        else if (AgeNow>=.24)
        {
            C.Input=ActionType::Idle;
            C.Path.Reset();
            if (C.Hunger+C.Grain*.34<.19)
            {
                Village->Report(TEXT("Krowa odmawia jedzenia"));
                CalfSound(FEdenAudio::CalfRefuse);
            }
            else
            {
                H.Endpoint=C.Nose();
                H.ReleasePoint=H.Endpoint+GetActorRightVector()*148.+FVector::UpVector*70.-GetActorForwardVector()*105.;
                H.Elapsed=0;
                H.Duration=.94;
                H.bFeeding=H.bGiving=true;
                H.TargetTown=H.RepeatTown=-1;
                H.Moving=FMath::Min(H.Amount,FHandSupply::Portion);
                H.Amount-=H.Moving;
                if (Soundscape) Soundscape->Play(EEdenCue::Food,H.Endpoint);
            }
        }
        else if (Released) Village->Report(TEXT("Przytrzymaj PPM, aby nakarmić"));
        if (Released) C.Input=ActionType::Idle;
        return true;
    }
    if (Pressed || C.Close) return true;
    if (H.Busy()) { C.ClearGesture(); return false; }
    if (Select)
    {
        C.MealTime=-100.;
        const bool Take=!C.Holding();
        C.Anchor=-1;
        CalfLeash(C.Mode,Take);
        if (Take) C.Selecting=6.;
        return true;
    }
    if (!Released && !C.BlockDrawing) DrawGesture(Seconds);
    return false;
}

void AEdenCamera::DrawGesture(double Seconds)
{
    auto& C=*Calf;
    const double Height=Screen.Y;
    C.DrawRate=0.;
    if (C.Time<C.DrawAfter) return;
    if (C.SpellUntil<=0. && C.Holding() && C.Shake(Pointer,Height))
    {
        CalfLeash(C.Mode,false);
        C.DrawAfter=C.Time+.28;
        return;
    }
    const bool ChoosingSpell=C.SpellUntil>0.;
    const int32 Type=C.SampleGesture(Pointer,Height,Seconds);
    if (Type<0) return;
    if (bCalfTest) UE_LOG(LogTemp,Display,TEXT("EDEN_SIGN t=%.3f type=%d points=%d"),C.Time,Type,C.MagicStroke.Num());
    C.MealTime=-100.;
    if (ChoosingSpell)
    {
        TempleCommand(Type==1 ? TemplePanel::Heal : TemplePanel::Food,true);
        Village->Magic.Aim=DropPoint;
    }
    else if (Type==4)
    {
        C.SpellUntil=C.Time+Village->Magic.GestureTimeout;
        if (Soundscape) Soundscape->Play(EEdenCue::MiracleGesture);
    }
    else
    {
        CalfLeash(Type==3 ? 0 : Type,true,true);
        C.Selecting=7.;
    }
}

int32 FEdenCalf::SampleGesture(FVector2D Pixel,double Height,double Seconds)
{
    DrawRate=0.;
    auto Restart=[&]()
    {
        // A wide shake crosses this gap on every reversal. Preserve its detector.
        ClearGesture(false);
        MotionOrigin=Pixel;
        Stroke.Add(Pixel);
        StrokeTimes.Add(Time);
        LastMotion=Time;
    };
    if (Stroke.IsEmpty() || (Pixel-Stroke.Last()).Size()>Height*.42)
    {
        Restart();
        return INDEX_NONE;
    }
    const double D=(Pixel-Stroke.Last()).Size()/Height;
    if (D>=.0018)
    {
        // Keep a rolling history long enough for the slow tutorial spiral.
        while (Stroke.Num()>1 && Time-StrokeTimes[0]>5.)
        {
            Length-=(Stroke[1]-Stroke[0]).Size()/Height;
            Stroke.RemoveAt(0,1,EAllowShrinking::No);
            StrokeTimes.RemoveAt(0,1,EAllowShrinking::No);
        }
        if (Stroke.Num()==1) StrokeTimes[0]=Time-Seconds;
        Length+=D;
        Stroke.Add(Pixel);
        StrokeTimes.Add(Time);
        // Keep fine detail without forcing the user to hold perfectly still.
        if ((Pixel-MotionOrigin).Size()>.0045*Height)
        {
            MotionOrigin=Pixel;
            LastMotion=Time;
            StrokePending=true;
        }
        if (!Drawing && Stroke.Num()>=5 && Length>.086)
        {
            const auto Extent=FBox2D(Stroke).GetSize()/Height;
            Drawing=FMath::Min(Extent.X,Extent.Y)>.022 && Length>Extent.Size()*1.42;
        }
        if (Drawing) DrawRate=D/FMath::Max(.001,Seconds);
    }
    const double Still=Time-LastMotion;
    if (Stroke.Num()<2 || Still<.080) return INDEX_NONE;
    // The previous frame duration may differ from this one. Latch each stop
    // instead of trying to reconstruct the instant it crossed the threshold.
    if (!StrokePending || Stroke.Num()<5)
    {
        if (Still>.55) Restart();
        return INDEX_NONE;
    }
    StrokePending=false;
    const bool Spells=SpellUntil>0.;
    TArray<int32,TInlineAllocator<16>> Starts;
    // A straight reach followed by a stop can make a round spiral look
    // square. Try the stroke after that stop first, retaining the whole
    // path as a fallback for a player who hesitated within a symbol.
    for (int32 I=Stroke.Num()-5;I>0 && Starts.Num()<7;--I)
        if (StrokeTimes[I+1]-StrokeTimes[I]>.065) Starts.Add(I);
    Starts.Add(0);

    // Hands often travel to the first arc without a pause. Look for turns
    // measured across several pixels, not the direction of a single sample.
    const double Window=Height*.014;
    int32 Before=0,After=1;
    double NextTurn=0.,Travel=0.;
    for (int32 I=1;I<Stroke.Num()-4 && Starts.Num()<16;++I)
    {
        Travel+=(Stroke[I]-Stroke[I-1]).Size();
        if (Travel>Length*Height*(Spells ? .66 : .48)) break;
        if (Travel<NextTurn) continue;
        while (Before+1<I && (Stroke[I]-Stroke[Before+1]).Size()>=Window) ++Before;
        After=FMath::Max(After,I+1);
        while (After<Stroke.Num()-1 && (Stroke[After]-Stroke[I]).Size()<Window) ++After;
        const auto In=Stroke[I]-Stroke[Before],Out=Stroke[After]-Stroke[I];
        if (In.Size()>=Window && Out.Size()>=Window && (In.GetSafeNormal()|Out.GetSafeNormal())<.57)
        {
            Starts.AddUnique(I);
            NextTurn=Travel+Window;
        }
    }

    for (const int32 Start:Starts)
    {
        if (LastMotion-StrokeTimes[Start]<.065) continue;
        TArray<FVector2D> Sign(Stroke.GetData()+Start,Stroke.Num()-Start);
        int32 Type=Recognize(Sign,Height,Spells);
        if (Type<0 && Sign.Num()>=10)
        {
            // Suppress local jitter while retaining fast corners and endpoints.
            for (int32 I=1;I<Sign.Num()-1;++I)
            {
                const auto Mid=(Stroke[Start+I-1]+Stroke[Start+I+1])*.5;
                if ((Mid-Sign[I]).Size()<Height*.009)
                    Sign[I]=FMath::Lerp(Sign[I],Mid,.65);
            }
            Type=Recognize(Sign,Height,Spells);
        }
        if (Type<0) continue;
        MagicStroke=MoveTemp(Sign);
        MagicStamp=Time;
        ++Signs;
        ClearGesture();
        return Type;
    }
    return INDEX_NONE;
}
