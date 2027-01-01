#include "EdenCamera.h"
#include "EdenIsland.h"
#include "EdenCalf.h"
#include "HandGoods.h"
#include "VillageLandscape.h"
#include "Components/ShapeComponent.h"
#include "VillageSimulation.h"

namespace
{
using ESupply=EVillageResource;
constexpr int32 HandLimit=FHandSupply::HandLimit;
constexpr int32 Portion=FHandSupply::Portion;

int32 NearbyGrain(const FHandSupply& Stock,FVector Point,int32 Incoming)
{
    int32 Found=INDEX_NONE;
    double Best=MAX_dbl;
    for (int32 I=0;I<Stock.Piles.Num();++I)
    {
        const auto& Pile=Stock.Piles[I];
        if (Pile.Kind!=ESupply::Food) continue;
        const double Distance=FVector::DistSquared(Pile.Point,Point);
        const double Limit=FHandSupply::GrainRadius(Pile.Count)+FHandSupply::GrainRadius(Incoming)*.65;
        if (Distance<Best && Distance<FMath::Square(Limit))
        {
            Best=Distance;
            Found=I;
        }
    }
    return Found;
}

FVector StockPoint(const AEdenIsland& Island,const FVillageTown& Town,ESupply Kind)
{
    return Island.Items[Town.StorageItem].Original.TransformPosition(Town.StockTop(Kind==ESupply::Wood));
}
}

int32 FHandSupply::AddPile(FVector Point,EVillageResource Resource,int32 Count)
{
    if (Resource==ESupply::None || Count<=0) return INDEX_NONE;
    if (Resource==ESupply::Food)
    {
        const int32 Match=NearbyGrain(*this,Point,Count);
        if (Match!=INDEX_NONE)
        {
            Piles[Match].Count+=Count;
            return Match;
        }
    }
    return Piles.Add(FSupplyPile{Point,Resource,Count});
}

void AEdenCamera::TraceSupply()
{
    auto& S=*Village;
    auto& H=S.Supply;
    if (bDrag || bChord) return;
    const double TerrainDepth=FVector::Dist(GetActorLocation(),DropPoint);
    if (!H.Busy())
    {
        // Intersect a low ellipsoid, limiting the front hit by visible terrain.
        // A small angular margin keeps single rations usable from the high camera.
        double Nearest=TerrainDepth+20.;
        for (int32 I=0;I<H.Piles.Num();++I)
        {
            const auto& P=H.Piles[I];
            const bool Grain=P.Kind==ESupply::Food;
            const double R=Grain ? FHandSupply::GrainRadius(P.Count) : 135.;
            const FVector D=P.Point+FVector(0,0,Grain ? R*.245 : 55.)-GetActorLocation();
            const double Depth=D|Ray;
            if (Depth<=0 || Depth>(Grain ? 53000. : 29000.)) continue;
            const double Pad=Grain ? FMath::Min(95.,Depth*.0026) : 0.;
            const FVector Extent=Grain ? FVector(R+Pad,R*.91+Pad,R*.36+Pad) : FVector(R);
            const FVector Direction=Ray/Extent,Delta=D/Extent;
            const double A=Direction.SizeSquared(),B=Direction|Delta;
            const double Disc=B*B-A*(Delta.SizeSquared()-1.);
            if (Disc<0.) continue;
            const double Front=(B-FMath::Sqrt(Disc))/A;
            if (Front>0. && Front<Nearest)
            {
                Nearest=Front;
                H.Pile=I;
                H.HoverKind=P.Kind;
            }
        }
        if (H.Pile>=0) { Contact=GetActorLocation()+Ray*Nearest; return; }
    }
    if (TerrainDepth>29000.) return;
    // Intersect each pile at its visible height, even at shallow camera angles.
    double Best=MAX_dbl;
    for (int32 I=0;I<S.Towns.Num();++I)
    {
        const auto& T=S.Towns[I];
        const auto& Pose=Island->Items[T.StorageItem].Original;
        for (ESupply Kind:{ESupply::Food,ESupply::Wood})
        {
            const FVector Center=StockPoint(*Island,T,Kind);
            const FVector Eye=GetActorLocation();
            const double D=Ray.Z<-.01 ? (Center.Z-Eye.Z)/Ray.Z : -1.;
            if (D<=0 || D>Best || D>FVector::Dist(Eye,DropPoint)+100.) continue;
            const FVector Local=Pose.InverseTransformPosition(Eye+D*Ray);
            const double X=Kind==ESupply::Wood ? -Local.X : Local.X;
            if (X<35 || X>1100 || FMath::Abs(Local.Y)>960) continue;
            Best=D;
            H.HoverKind=Kind;
            S.StoreHover=I;
        }
    }
    if (S.StoreHover>=0)
    {
        const auto& Pose=Island->Items[S.Towns[S.StoreHover].StorageItem].Original;
        const FVector Local=Pose.InverseTransformPosition(DropPoint);
        if (H.HoverKind==ESupply::None && FMath::Abs(Local.X)>45 && FMath::Abs(Local.X)<1100 && FMath::Abs(Local.Y)<1050)
            H.HoverKind=Local.X<0 ? ESupply::Wood : ESupply::Food;
        return;
    }
    // The stalks are non-colliding geometry. Intersect their upper surface,
    // including the near edge that projects in front of the soil at low pitch.
    for (int32 I=0;I<S.Sites.Num();++I)
    {
        const auto& Site=S.Sites[I];
        if (Site.Task!=EVillageTask::Harvest || Site.bRemoved) continue;
        const FVector Eye=GetActorLocation();
        const FVector D=Site.Source-Eye;
        if ((D|Ray)<0 || (D-Ray*(D|Ray)).SizeSquared()>FMath::Square(840.) || Ray.Z>=-.01) continue;
        const double Z=Site.Source.Z+Site.Growth*80.;
        const double Depth=(Z-Eye.Z)/Ray.Z;
        const FVector Delta=Eye+Ray*Depth-Site.Source;
        if (Depth>0 && Depth<=FVector::Dist(Eye,DropPoint)+140. &&
            FMath::Abs(Delta.X)<=470 && FMath::Abs(Delta.Y)<=470)
        {
            if (H.Busy()) return;
            H.Field=I;
            H.HoverKind=ESupply::Food;
            return;
        }
    }
}

FVector AEdenCamera::SupplyGrip() const
{
    const auto& H=Village->Supply;
    if (H.bGiving) return H.ReleasePoint;
    const FVector Eye=GetActorLocation();
    const double Depth=FVector::Dist(Eye,DropPoint);
    // Keep the hand above the roofline without moving the projected pointer.
    double Pull=FMath::Clamp(Depth*.21,130.,1350.);
    if (Village->StoreHover>=0)
    {
        const FVector Top=StockPoint(*Island,Village->Towns[Village->StoreHover],H.Kind);
        Pull=FMath::Max(Pull,(Top.Z+270.-DropPoint.Z)/FMath::Max(.25,-Ray.Z));
    }
    const double Range=FMath::Max(Depth*.38,Depth-Pull);
    return Eye+Ray*Range+GetActorUpVector()*(Range*.075);
}

bool AEdenCamera::SupplyInput()
{
    auto& S=*Village;
    auto& H=S.Supply;
    if (H.Moving) return true;
    if (VillageArt) VillageArt->Invalidate();
    H.Elapsed=0;
    H.RepeatTown=-1;
    if (H.Amount>0)
    {
        H.TargetTown=S.StoreHover;
        H.Moving=H.Amount;
        if (H.TargetTown>=0)
        {
            const auto& T=S.Towns[H.TargetTown];
            const int32 Free=H.Kind==ESupply::Food ? T.MaxFood-T.Food-T.IncomingFood : T.MaxWood-T.Wood-T.IncomingWood;
            H.Moving=FMath::Clamp(Free,0,H.Amount);
            if (!H.Moving) { S.Report(TEXT("Spichlerz jest pełny")); return true; }
            H.Endpoint=StockPoint(*Island,T,H.Kind);
        }
        else
        {
            if (H.Kind==ESupply::Food && S.IsWorshipSite(DropPoint) && FVector::Dist2D(DropPoint,S.WorshipCenter)<600.)
                DropPoint=S.WorshipCenter+FVector(-660.,0.,0.);
            const auto XY=Island->Grid.SourceXY(DropPoint);
            if (Island->Grid.Ground(XY.X,XY.Y)<=Island->Grid.Sea || FVector::Dist(GetActorLocation(),DropPoint)>29000.)
            {
                H.Moving=0;
                S.Report(TEXT("Wybierz ląd lub spichlerz"));
                return true;
            }
            H.Endpoint=FVector(DropPoint.X,DropPoint.Y,100.*Island->Grid.Ground(XY.X,XY.Y)+55.);
        }
        H.ReleasePoint=SupplyGrip();
        H.bGiving=true;
        H.Duration=H.Kind==ESupply::Food ? 1.05 : .76;
        H.Amount-=H.Moving;
    }
    else
    {
        if (H.HoverKind==ESupply::None) return false;
        H.Kind=H.HoverKind;
        if (H.Piles.IsValidIndex(H.Pile))
        {
            auto& P=H.Piles[H.Pile];
            H.Endpoint=P.Point+FVector(0,0,P.Kind==ESupply::Food ? FHandSupply::GrainRadius(P.Count)*.46 : 55.);
            H.Moving=FMath::Min(HandLimit,P.Count);
            P.Count-=H.Moving;
            if (!P.Count) H.Piles.RemoveAtSwap(H.Pile);
            H.Pile=-1;
        }
        else if (H.Field>=0)
        {
            H.Endpoint=S.Sites[H.Field].Source+FVector(0,0,95);
            H.Moving=S.TakeCrop(H.Field);
            if (H.Moving) H.Harvest=H.Field;
            if (!H.Moving) { S.Report(TEXT("Zboże jeszcze dojrzewa")); return true; }
        }
        else if (S.StoreHover>=0)
        {
            H.Endpoint=StockPoint(*Island,S.Towns[S.StoreHover],H.Kind);
            H.Moving=S.TakeStock(S.StoreHover,H.Kind,Portion);
            if (!H.Moving) { S.Report(TEXT("Brak wolnych zapasów")); return true; }
            H.RepeatTown=S.StoreHover;
        }
        else return false;
        H.Duration=H.Harvest>=0 ? 2.4 : (H.Kind==ESupply::Food ? .68 : .58);
        if (Soundscape) Soundscape->Play(EEdenCue::Lift,H.Endpoint,.68f);
    }
    if (Soundscape && H.Kind==ESupply::Food) Soundscape->Play(EEdenCue::Food,H.Endpoint);
    return true;
}

void AEdenCamera::TickSupply(float Seconds,bool Down)
{
    if (!Village) return;
    auto& S=*Village;
    auto& H=S.Supply;
    if (Calf && H.Busy() && !H.bFeeding)
    {
        const bool Landing=H.bGiving && H.Progress()>.26;
        const FVector Point=Landing ? H.Endpoint : SupplyGrip();
        Calf->Lessons.TrackHand(*Calf,S,*Island,Point,Landing ? H.TargetTown : INDEX_NONE,H.Kind==ESupply::Wood);
    }
    if (!H.Moving) return;
    if (!Down || H.RepeatTown!=S.StoreHover || H.Kind!=H.HoverKind) H.RepeatTown=-1;
    H.Elapsed+=Seconds;
    if (H.Harvest>=0 && VillageArt) VillageArt->Invalidate();
    if (H.Elapsed+1.e-6<H.Duration) return;
    H.Harvest=-1;
    if (VillageArt) VillageArt->Invalidate();
    const int32 Count=H.Moving;
    H.Moving=0;
    if (Soundscape && H.Kind==ESupply::Wood) Soundscape->Play(EEdenCue::Wood,H.Endpoint);
    if (H.bGiving)
    {
        if (H.bFeeding)
        {
            H.bFeeding=false;
            if (Calf) FeedCalf(Count);
            else H.Amount+=Count;
        }
        else if (H.TargetTown>=0)
        {
            const bool Wood=H.Kind==ESupply::Wood;
            const auto Before=Calf ? Calf->Lessons.Witness(*Calf,S,*Island,EMiracle::None,
                H.Endpoint,H.TargetTown,Wood) : FCalfWitness{};
            const int32 Accepted=S.PutStock(H.TargetTown,H.Kind,Count);
            H.Amount+=Count-Accepted;
            if (Accepted>0 && Calf)
                Calf->Lessons.Delivery(*Calf,S,*Island,H.Endpoint,H.TargetTown,Wood,Before);
            if (Accepted>0) S.Observe(EBeliefEvent::Store,H.Endpoint,Accepted);
            if (Accepted>0 && Soundscape && H.Kind==ESupply::Food) Soundscape->Play(EEdenCue::Food,H.Endpoint,.68f);
            if (H.Amount>0) S.Report(TEXT("Brak miejsca na resztę zapasów"));
        }
        else
        {
            H.AddPile(H.Endpoint-FVector(0,0,55),H.Kind,Count);
            ShowSupplyUse(H.Kind==ESupply::Food,false,H.Endpoint);
            S.Observe(H.Kind==ESupply::Food ? EBeliefEvent::Food : EBeliefEvent::Wood,H.Endpoint,Count);
        }
        H.bGiving=false;
        H.TargetTown=-1;
    }
    else
    {
        H.Amount+=Count;
        if (H.RepeatTown>=0 && H.Amount<HandLimit)
        {
            H.Endpoint=StockPoint(*Island,S.Towns[H.RepeatTown],H.Kind);
            H.Moving=S.TakeStock(H.RepeatTown,H.Kind,FMath::Min(Portion,HandLimit-H.Amount));
            H.Elapsed-=H.Duration;
            if (H.Moving && H.Kind==ESupply::Food && Soundscape) Soundscape->Play(EEdenCue::Food,H.Endpoint);
        }
    }
    if (!H.Moving) H.RepeatTown=-1;
    if (!H.Busy()) H.Kind=ESupply::None;
}

void AEdenCamera::DrawSupply()
{
    const auto& H=Village->Supply;
    const FVector Right=GetActorRightVector().GetSafeNormal2D();
    const FVector Forward=Right^FVector::UpVector;
    const FVector Grip=SupplyGrip();
    const double Size=FMath::Clamp(FVector::Dist(GetActorLocation(),Grip)*.039,48.,310.);
    const FVector At=Grip-FVector::UpVector*(Size*.6)-GetActorUpVector()*(Size*(H.Kind==ESupply::Food ? .055 : .32));
    // Hand transfers settle on arrival. Spell doses already exist as real piles.
    struct FPour { FVector Point; double Units; int32 Match; };
    TArray<FPour,TInlineAllocator<2>> Pouring;
    if (H.bGiving && !H.bFeeding && H.TargetTown<0 && H.Kind==ESupply::Food && H.Progress()>.36)
    {
        const FVector Point=H.Endpoint-FVector(0,0,55);
        Pouring.Add(FPour{Point,H.Moving*FMath::SmoothStep(.36,.99,H.Progress()),NearbyGrain(H,Point,H.Moving)});
    }
    while (SupplyMeshes.Num()<=H.Piles.Num()+Pouring.Num()) SupplyMeshes.Add(MakeShared<FHandGoods>());
    SupplyMeshes[0]->Draw(*Island,H.Kind==ESupply::Wood,H.Amount,At,Size,
        H.bGiving ? At : H.Endpoint,H.bGiving ? H.Endpoint : At,H.Progress(),H.Moving,Right,Forward,H.Harvest>=0);
    int32 Slot=1;
    auto Mound=[&](FVector Point,double Units)
    {
        SupplyMeshes[Slot++]->Draw(*Island,false,1,Point,FHandSupply::GrainRadius(Units),Point,Point,0,0,
            FVector::RightVector,FVector::ForwardVector,false,&Island->Grid);
    };
    for (int32 I=0;I<H.Piles.Num();++I)
    {
        const auto& P=H.Piles[I];
        if (P.Kind==ESupply::Food)
        {
            double Units=P.Count;
            for (const auto& Stream:Pouring) if (Stream.Match==I) Units+=Stream.Units;
            Mound(P.Point,Units);
        }
        else SupplyMeshes[Slot++]->Draw(*Island,true,P.Count,P.Point+FVector(0,0,55),105.,
            P.Point,P.Point,0,0,FVector::RightVector,FVector::ForwardVector);
    }
    for (const auto& Stream:Pouring) if (Stream.Match<0) Mound(Stream.Point,Stream.Units);
    for (;Slot<SupplyMeshes.Num();++Slot)
        SupplyMeshes[Slot]->Draw(*Island,false,0,At,0,At,At,0,0,Right,Forward);
}

void AEdenCamera::TestSupply(float Seconds)
{
    auto& S=*Village;
    auto& H=S.Supply;
    auto& T=S.Towns[0];
    const int32 Field=S.Sites.IndexOfByPredicate([](const auto& Site){
        return Site.Town==0 && Site.Task==EVillageTask::Harvest;
    });
    if (Field<0) { UE_LOG(LogTemp,Error,TEXT("EDEN_SUPPLY FAIL no field")); FPlatformMisc::RequestExit(false); return; }
    const auto& Crop=S.Sites[Field];
    // Scale scripted input with the fixed QA rate so held time stays constant.
    const int32 Hz=FMath::Clamp(FMath::RoundToInt(1./FMath::Max(.001f,Seconds)),30,120);
    const int32 Frames=Hz*3;
    const int32 Step=TestPhase/Frames,Frame=TestPhase%Frames;
    if (!TestPhase) bTestOK=true;
    if (Step>=8) { SyncBodies(); TickSoil(Seconds); }
    if (Step==9)
    {
        if (Frame==0)
        {
            const FVector Base=S.WorshipCenter-FVector(695,0,0);
            TestOrigin=Base;
            TestOrigin.Z=S.Nav.Ground(Base);
            bTestOK&=H.AddPile(TestOrigin,ESupply::Food,200)==0;
        }
        if (Frame==Hz/2)
            bTestOK&=H.AddPile(TestOrigin+FVector(75,0,0),ESupply::Food,500)==0 &&
                H.Piles.Num()==1 && H.Piles[0].Count==700;
        const bool Wide=Frame>=Hz/2;
        Focus=DesiredFocus=Island->Grid.SourceXY(TestOrigin);
        Arm=DesiredArm=Wide ? 91. : 9.;
        Tilt=DesiredTilt=Wide ? 68. : 26.;
        Azimuth=DesiredAzimuth=0.;
        Lift=0;
        TargetHeight=.46;
        UpdatePose(0);
        Pointer=Screen*.5;
        TracePointer();
        if (Frame==0 || Frame==Hz/2)
        {
            UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY_MOUND wide=%d pile=%d"),int32(Wide),H.Pile);
            bTestOK&=H.Pile==0 && H.HoverKind==ESupply::Food;
        }
        if (Frame==Hz) RockInput(true,true,Seconds);
        if (Frame<Hz)
        {
            Pointer=Screen*FVector2D(.19,.79);
            TracePointer();
        }
        TickSupply(Seconds,false);
        DrawVillage();
        DrawHand(Seconds);
        if (Hz==60 && (Frame==20 || Frame==50))
            FScreenshotRequest::RequestScreenshot(Wide ? TEXT("SupplyMoundWide.png") : TEXT("SupplyMound.png"),false,false);
        ++TestPhase;
        if (Frame>=2*Hz)
        {
            bTestOK&=H.Piles.IsEmpty() && H.Amount==700 && !H.Moving && H.Kind==ESupply::Food && S.Validate(*Island);
            UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY %s"),bTestOK ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const bool Ground=Step==5 || Step==6;
    if (Frame==0)
    {
        if (Step==0 || Ground)
        {
            Focus=DesiredFocus=Island->Grid.SourceXY(Crop.Source);
            Arm=DesiredArm=23.;
            Tilt=DesiredTilt=52.;
            TargetHeight=1.;
            UpdatePose(0);
        }
        else VillageView();
    }
    const FVector Target=Step==0 || Ground ? Crop.Source :
        StockPoint(*Island,T,Step<4 ? ESupply::Food : ESupply::Wood);
    const FVector D=Target-GetActorLocation();
    const double Scale=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.))*(D|GetActorForwardVector()));
    Pointer=Screen*.5+FVector2D(D|GetActorRightVector(),-(D|GetActorUpVector()))*Scale;
    TracePointer();
    const bool Down=Step==2 && Frame<74*Hz/60;
    if (Step<8 && Frame==10*Hz/60)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY_RAY cursor=%s target=%s hit=%s eye=%s"),*Pointer.ToString(),*Target.ToString(),*DropPoint.ToString(),*GetActorLocation().ToString());
        UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY_AIM step=%d site=%d store=%d kind=%d pile=%d person=%d object=%d"),Step,H.Field,S.StoreHover,int32(H.HoverKind),H.Pile,S.Hover,Hover);
        RockInput(true,!Down,Seconds);
    }
    TickSupply(Seconds,Down);
    DrawVillage();
    DrawHand(Seconds);
    if (Hz==60 && (Frame==23 || Frame==31 || Frame==76 || Frame==158 || (Step==8 && Frame%10==0)))
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Supply%d-%d.png"),Step,Frame),false,false);
    if (Step<8 && Frame==Frames-1)
    {
        const int32 Expected[]={Crop.FullStock,0,2*Portion,0,Portion,0,Portion,0};
        if (Step==1 || Step==3 || Step==5 || Step==7)
        {
            const auto& O=T.Observation;
            bTestOK&=O.Event==(Step==5 ? EBeliefEvent::Wood : EBeliefEvent::Store) &&
                O.RadiusMetres==35. && O.Units==Expected[Step-1] &&
                T.Belief.Values.FindRef(TEXT("PLAYER_ONE"))==TEXT("9.238012");
            UE_LOG(LogTemp,Display,TEXT("EDEN_OBSERVATION step=%d units=%d range=%g nearby=%d"),
                Step,O.Units,O.RadiusMetres,O.InRange);
        }
        const bool Ok=H.Amount==Expected[Step] && !H.Moving && H.Piles.Num()==int32(Step==5) &&
            T.Food==T.InitialFood+(Step==0 ? 0 : Crop.FullStock)-(Step==2 ? 2*Portion : 0) &&
            T.Wood==T.InitialWood-(Step>=4 && Step<=6 ? Portion : 0) && Crop.Growth==0 && S.Validate(*Island);
        bTestOK&=Ok;
        UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY_STEP step=%d ok=%d hand=%d food=%d wood=%d"),Step,Ok,H.Amount,T.Food,T.Wood);
    }
    if (++TestPhase==8*Frames)
    {
        const auto* Tree=S.Sites.FindByPredicate([](const auto& Site){return Site.Town==0 && Site.Item>=0 && !Site.bRemoved;});
        if (Tree)
        {
            const int32 Index=Tree->Item;
            Grab(Index);
            if (Held==Index)
            {
                const FVector Start=T.Store+FVector(-2050,0,630);
                PullTree(.36f,Start);
                Bodies[Index]->SetWorldLocation(Start,false,nullptr,ETeleportType::TeleportPhysics);
                Gesture=FVector2D(12,0);
                Release(false,false);
                bTestOK&=ThrownTrees.Contains(Index);
            }
            else bTestOK=false;
        }
        else bTestOK=false;
    }
    if (TestPhase==8*Frames+Hz*3)
    {
        UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY_THROW gifted=%d wood=%d"),T.Gifted,T.Wood);
        bTestOK&=T.PendingTimber==0 && TimberCuts.IsEmpty() && T.Gifted>0 && T.Wood==T.InitialWood+T.Gifted && S.Validate(*Island);
        bTestOK&=T.Observation.Event==EBeliefEvent::Wood && T.Observation.Units==T.Gifted;
        if (Soundscape && Soundscape->Ready())
        {
            const int32 Food=Soundscape->Plays(EEdenCue::Food),Wood=Soundscape->Plays(EEdenCue::Wood);
            UE_LOG(LogTemp,Display,TEXT("EDEN_SUPPLY_SOUND food=%d wood=%d chop=%d gift=%d"),Food,Wood,Soundscape->Plays(EEdenCue::Chop),Soundscape->Plays(EEdenCue::Gift));
            bTestOK&=Food>=4 && Wood>=4 && Soundscape->Plays(EEdenCue::Chop)>=2 && Soundscape->Plays(EEdenCue::Gift)==1;
        }
    }
}
