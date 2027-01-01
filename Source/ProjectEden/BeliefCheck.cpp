#include "EdenCamera.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "UnrealClient.h"

void AEdenCamera::TestBelief(float Seconds,int32 Frame,bool& Ok)
{
    auto& S=*Village;
    if (S.Towns.Num()!=2 || S.Towns.ContainsByPredicate([&](const FVillageTown& T){
        return !Island->Items.IsValidIndex(T.Belief.AgoraItem);
    }))
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_BELIEF FAIL missing settlement data"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int32 Hz=FMath::Max(1,FMath::RoundToInt(1.f/Seconds));
    const int32 Phase=(Frame-1)%(3*Hz), Index=(Frame-1)/(3*Hz);
    if (Index>=S.Towns.Num())
    {
        // The range census must not create faith or count a held or deceased villager.
        FVillageSimulation Sample;
        Sample.Towns.AddDefaulted();
        Sample.ReactionMetres[int32(EBeliefEvent::Drop)]=S.ReactionMetres[int32(EBeliefEvent::Drop)];
        for (int32 I=0;I<5;++I)
        {
            FVillager& P=Sample.People.AddDefaulted_GetRef();
            P.Id=I; P.Town=0; P.bAlive=I!=2; P.bHeld=I==3;
            P.Position=FVector(I==1 ? 1001. : 1000.,0.,0.);
        }
        Sample.Observe(EBeliefEvent::Drop,FVector::ZeroVector,0,4);
        Ok&=Sample.Towns[0].Observation.InRange==1 && Sample.Towns[0].Belief.Values.IsEmpty();
        for (const EBeliefEvent Event:{EBeliefEvent::Spell,EBeliefEvent::Creature})
        {
            const double Meters=Event==EBeliefEvent::Spell ? 60. : 55.;
            Sample.ReactionMetres[int32(Event)]=S.ReactionMetres[int32(Event)];
            Sample.People[0].Position.X=Meters*100.;
            Sample.People[1].Position.X=Meters*100.+1.;
            Sample.Observe(Event,FVector::ZeroVector,0,4);
            Ok&=Sample.Towns[0].Observation.InRange==1 && Sample.Towns[0].Observation.RadiusMetres==Meters;
        }
        UE_LOG(LogTemp,Display,TEXT("EDEN_BELIEF %s hz=%d towns=%d nearby=%d"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,S.Towns.Num(),Sample.Towns[0].Observation.InRange);
        FPlatformMisc::RequestExit(false);
        return;
    }
    const FVillageTown& T=S.Towns[Index];
    const auto& B=T.Belief;
    if (Phase==0)
    {
        const auto& Item=Island->Items[B.AgoraItem];
        Focus=DesiredFocus=Island->Grid.SourceXY(Item.Original.GetLocation());
        Arm=DesiredArm=48.;
        Tilt=DesiredTilt=53.;
        Lift=0;
        UpdatePose(0);
        Pointer=Screen*.5;
        Ok&=Index==0 ? T.MapId==0 && B.Values.FindRef(TEXT("PLAYER_ONE"))==TEXT("9.238012") :
            T.MapId==4 && !B.Values.Contains(TEXT("PLAYER_ONE")) && B.Values.FindRef(TEXT("NEUTRAL"))==TEXT("0.300000");
        Ok&=B.Display(TEXT("PLAYER_ONE"))==(Index==0 ? TEXT("9,238 / 10") : TEXT("0,000 / 10"));
    }
    TickVillage(Seconds);
    TracePointer();
    TraceAgora(Phase==3*Hz-1);
    if (Index==1 && Phase==2*Hz+Hz/2)
    {
        S.bDebug=true;
        FScreenshotRequest::RequestScreenshot(TEXT("BeliefDebug.png"),false,false);
    }
    DrawVillage();
    DrawHand(Seconds);
    if (Phase==0 || Phase==2*Hz-1 || Phase==2*Hz || Phase==3*Hz-1)
    {
        const bool Expected=Phase==2*Hz;
        Ok&=S.ShowBelief()==Expected && S.AgoraHover==(Phase==3*Hz-1 ? INDEX_NONE : Index);
        UE_LOG(LogTemp,Display,TEXT("EDEN_AGORA map=%d phase=%d hover=%d shown=%d elapsed=%.6f ok=%d"),
            T.MapId,Phase,S.AgoraHover,S.ShowBelief(),S.Time+S.Accumulator-S.AgoraSince,Ok);
        if (Expected) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Belief%d.png"),T.MapId),false,false);
    }
}
