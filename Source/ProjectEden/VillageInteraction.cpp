#include "EdenCamera.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "TreeRoots.h"
#include "Components/ShapeComponent.h"

void FVillageSimulation::Pickup(int32 Id)
{
    if (Held>=0 || !People.IsValidIndex(Id) || !People[Id].bAlive || People[Id].bHeld) return;
    auto& P=People[Id];
    Cancel(P);
    Held=Id;
    P.State=EVillageState::Held;
    P.bHeld=true;
    Observe(EBeliefEvent::Pickup,P.Position,0,Id);
    P.Reaction=1.f;
    P.Reason=TEXT("hand");
}

int32 FVillageSimulation::TaskSiteAt(FVector Position,int32 Town) const
{
    double Best=1.;
    int32 Target=-1;
    for (int32 I:Towns[Town].Sites)
    {
        const auto& S=Sites[I];
        if (S.bRemoved) continue;
        const double Reach=S.Task==EVillageTask::Fish ? 1050. : S.Task==EVillageTask::Harvest ? 900. : 710.;
        const double D=FMath::Min(FVector::Dist2D(Position,S.Point),FVector::Dist2D(Position,S.Source))/Reach;
        if (D<Best) { Best=D; Target=I; }
    }
    return Target;
}

EVillageJob FVillageSimulation::RoleAt(FVector Position,int32 Person) const
{
    using Job=EVillageJob;
    if (!People.IsValidIndex(Person)) return Job::General;
    const auto& P=People[Person];
    if (!P.bAlive || P.Life==EVillageLife::Child || !Towns.IsValidIndex(P.Town)) return Job::General;
    FVector Foot;
    if (!Nav.Project(Position,Foot,2300) || FVector::Dist2D(Foot,Towns[P.Town].Store)>32000)
        return Job::General;
    if (P.Life==EVillageLife::Adult)
        for (const auto& Q:People)
            if (Q.Id!=Person && Q.Town==P.Town && Q.bAlive && !Q.bHeld && Q.Life==EVillageLife::Adult &&
                Q.bFemale!=P.bFemale && FVector::DistSquared2D(Q.Position,Position)<FMath::Square(220.))
                return Job::Family;
    if (StorageAt(Position)==P.Town) return Job::Porter;
    const int32 Target=TaskSiteAt(Position,P.Town);
    if (Target<0) return Job::General;
    switch (Sites[Target].Task)
    {
    case EVillageTask::Fish: return Job::Fish;
    case EVillageTask::Chop: return Job::Wood;
    case EVillageTask::Harvest: return Job::Farm;
    default: return Job::General;
    }
}

bool FVillageSimulation::Drop(FVector Position,bool Family)
{
    if (!People.IsValidIndex(Held)) return false;
    auto& P=People[Held];
    const bool Prayer=!Family && (IsWorshipSite(Position) || FVector::Dist2D(Position,TempleCenter)<1700.);
    if (Prayer && !IsWorshipSite(Position)) Position=WorshipCenter+FVector(-680,0,0);
    FVector Foot;
    if (!Nav.Project(Position,Foot,2300) || FVector::Dist2D(Foot,Towns[P.Town].Store)>32000)
    {
        Report(TEXT("Wybierz ląd w pobliżu tej osady"));
        return false;
    }
    const EVillageJob Role=Family && P.Life==EVillageLife::Adult ? EVillageJob::Family : RoleAt(Position,P.Id);
    Held=-1;
    P.bHeld=false;
    P.Position=P.Previous=Foot;
    Observe(EBeliefEvent::Drop,Foot,0,P.Id);
    Cancel(P,.65f);
    P.Reaction=.7f;
    if (Prayer)
    {
        if (AssignPrayer(P.Id,true))
            Report(P.Amount ? TEXT("Najpierw dostarczy ładunek, potem wróci do chramu") : TEXT("Przydzielono do modlitwy"));
        else Report(TEXT("Wybierz dorosłego z własnej wioski i sprawdź wolne miejsca"));
        return true;
    }
    if (P.bWorshipper) AssignPrayer(P.Id,false);
    if (P.Life==EVillageLife::Child) return true;
    if (Role!=EVillageJob::General)
    {
        P.Job=Role;
        P.bAssigned=true;
        P.AssignedAt=Time;
        P.DecideAt=Time;
        if (Role==EVillageJob::Family) P.LastFamilyTry=Time-60.;
        static const TCHAR* Labels[]={TEXT(""),TEXT("Drwal"),TEXT("Rolnik"),TEXT("Rybak"),TEXT("Tragarz"),TEXT("Rozpłodnik")};
        Report(FString::Printf(TEXT("Przydzielono: %s"),Labels[int32(Role)]));
        return true;
    }
    // Ordinary relocation preserves the assigned profession.
    for (const auto& H:Homes)
    {
        if (H.Town!=P.Town || FVector::Dist2D(H.Base,Position)>900) continue;
        if (!P.Amount && Start(P,EVillageTask::Home,Homes[P.Home].Door))
        {
            P.Reason=TEXT("return home");
            Report(TEXT("Powrót do domu"));
        }
        break;
    }
    return true;
}

void AEdenCamera::TraceVillage(double& Depth)
{
    auto& Sim=*Village;
    const FVector Eye=GetActorLocation();
    if (Sim.Held>=0)
    {
        auto& P=Sim.People[Sim.Held];
        // Grip the tunic beside the neck so the palm leaves the face visible.
        const double Size=P.Height*(P.Life==EVillageLife::Child ? .57+.023*P.Age : 1.);
        const double Height=124.*Size;
        const FVector Shoulder=GetActorRightVector()*(25.*Size);
        const double LiftCm=FMath::Clamp(Depth*.11,115.,270.);
        double L=Depth*.25,H=Depth;
        for (int32 I=0;I<16;++I)
        {
            const double M=(L+H)*.5;
            const FVector At=Eye+Ray*M;
            if (At.Z<Sim.Nav.Ground(At)+LiftCm+Height) H=M; else L=M;
        }
        Contact=Eye+Ray*H;
        P.Position=P.Previous=Contact-Shoulder-FVector(0,0,Height);
        return;
    }
    if (Held>=0 || bDrag || bChord) return;
    // The existing tree triangle test and ground trace already bound Depth.
    for (const auto& P:Sim.People)
    {
        if (!P.bAlive || P.bHeld) continue;
        const FVector Foot=FMath::Lerp(P.Previous,P.Position,Sim.Alpha());
        const double Size=P.Height*(P.Life==EVillageLife::Child ? .57+.023*P.Age : 1.);
        const double Distance=(Foot-Eye)|Ray;
        if (Distance>Size*23500 || Distance<-180 || Distance>Depth+200) continue;
        const bool Low=P.State==EVillageState::Working && (P.Task==EVillageTask::Sleep || P.Task==EVillageTask::Rest);
        for (int32 I=0;I<4;++I)
        {
            const FVector V=Foot+FVector(0,0,(29.+I*41.)*Size*(Low ? .57 : 1.))-Eye;
            const double D=V|Ray;
            const double R=Size*(I==3 ? 26. : 32.)+FMath::Clamp(D*.0026,1.,28.);
            const double Det=R*R-(V-Ray*D).SizeSquared();
            if (Det<0 || D<=0) continue;
            const double Hit=D-FMath::Sqrt(Det);
            if (Hit>=Depth) continue;
            Depth=Hit;
            Hover=-1;
            Sim.Hover=P.Id;
            Sim.StoreHover=-1;
        }
    }
    if (Sim.Time-LastReaction>.7 && MouseStep.Size()>Screen.Y*.019)
    {
        LastReaction=Sim.Time;
        for (auto& P:Sim.People)
            if (P.bAlive && FVector::Dist2D(P.Position,DropPoint)<470) P.Reaction=.65f;
    }
}

bool AEdenCamera::VillageInput(bool Family)
{
    if (!Village || Held>=0) return false;
    if (Village->Held>=0)
    {
        const int32 Id=Village->Held;
        if (!Family && TempleHit()) DropPoint=Village->TempleCenter;
        const EVillageJob AssignedJob=Family && Village->People[Id].Life==EVillageLife::Adult ?
            EVillageJob::Family : Village->RoleAt(DropPoint,Id);
        if (!Village->Drop(DropPoint,Family)) return false;
        if (Soundscape)
        {
            if (Village->People[Id].bWorshipper) Soundscape->Play(EEdenCue::Menu);
            else switch (AssignedJob)
            {
            case EVillageJob::Wood: Soundscape->Play(EEdenCue::RoleWood); break;
            case EVillageJob::Farm: Soundscape->Play(EEdenCue::RoleFarm); break;
            case EVillageJob::Fish: Soundscape->Play(EEdenCue::RoleFish); break;
            case EVillageJob::Family: Soundscape->Play(EEdenCue::RoleFamily); break;
            default: break;
            }
        }
        return true;
    }
    if (Village->Hover<0) return false;
    Village->Pickup(Village->Hover);
    if (Soundscape && Village->Held>=0)
    {
        const auto& Person=Village->People[Village->Held];
        Soundscape->Interrupt(Person.Id);
        Soundscape->Play(Person.Life==EVillageLife::Child ? EEdenCue::Child :
            Person.bFemale ? EEdenCue::Woman : EEdenCue::Man,Person.Position);
    }
    return Village->Held>=0;
}

bool AEdenCamera::GiveTree()
{
    const int32 Target=Village->StorageAt(DropPoint);
    if (Target<0 || !StoreTree(Held,Target)) return false;
    Held=INDEX_NONE;
    bSwing=false;
    Gesture=FVector2D::ZeroVector;
    return true;
}

bool AEdenCamera::StoreTree(int32 Item,int32 Target)
{
    auto* Body=Bodies.FindRef(Item).Get();
    if (!Body) return false;
    const int32 Value=Village->OfferTree(*Island,Item,Target);
    if (!Value) return false;
    auto& Cut=TimberCuts.AddDefaulted_GetRef();
    Cut.Item=Item;
    Cut.Town=Target;
    Cut.Value=Value;
    Cut.From=Body->GetComponentLocation();
    Cut.Rotation=Body->GetComponentQuat();
    TreeRoots::Clear(Island->Items[Item]);
    ClearSoil(Item);
    Bodies[Item]->DestroyComponent();
    Bodies.Remove(Item);
    if (Flying==Item) Flying=INDEX_NONE;
    return true;
}

void AEdenCamera::VillageView(int32 Person)
{
    if (!Village) return;
    CenterPointer();
    FVector Point;
    if (Village->People.IsValidIndex(Person))
    {
        const auto& P=Village->People[Person];
        Point=P.Position;
        TargetHeight=1.02;
        Arm=DesiredArm=5.1;
        Tilt=DesiredTilt=19;
        Azimuth=DesiredAzimuth=154-P.Yaw;
    }
    else
    {
        Point=Village->Towns[0].Store;
        TargetHeight=2.3;
        Arm=DesiredArm=48.;
        Tilt=DesiredTilt=38.;
        Azimuth=DesiredAzimuth=48.;
    }
    Focus=DesiredFocus=Island->Grid.SourceXY(Point);
    Lift=0;
    UpdatePose(0);
    SetPointer(FVector2D(.5,.5));
}
