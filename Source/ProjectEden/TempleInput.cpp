#include "EdenCamera.h"
#include "EdenIsland.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"
#include "TempleArt.h"
#include "WorshipCourt.h"
#include "CitadelModel.h"
#include "MiracleArt.h"

void AEdenCamera::DrawTemple()
{
    const auto& S=*Village;
    const auto& M=S.Magic;
    const double Now=S.Time+S.Accumulator;
    if (!TempleArt) TempleArt=MakeShared<FTempleArt>();
    if (!MiracleArt) MiracleArt=MakeShared<FMiracleArt>();
    TempleArt->Draw(*Island,S.TempleCenter,FMath::Min(1.,M.Mana/M.Capacity(S.Praying)),Now,S.Praying);
    if (!Court) Court=MakeShared<FWorshipCourt>();
    Court->Draw(*Island,S,GetActorLocation(),Now);
    const bool Aiming=M.Aiming() && M.Hot==INDEX_NONE && !M.Dragging;
    const bool Food=(Aiming ? M.Selected : M.Effect)==EMiracle::Food;
    const double Elapsed=Now-M.CastAt;
    FVector Target=Aiming ? M.Aim : M.Origin;
    const int32 Store=Aiming ? S.StoreHover : M.Delivery;
    const bool Granary=Food && S.Towns.IsValidIndex(Store);
    if (Granary)
    {
        const auto& T=S.Towns[Store];
        Target=Island->Items[T.StorageItem].Original.TransformPosition(T.StockTop(false));
    }
    // The local archive supplies the shower and the healing shell. Keep the
    // terrain reticle; the generic impact meshes only serve legacy bundles.
    const bool Imported=Island->Citadel && Island->Citadel->HasCasting();
    MiracleArt->Draw(*Island,Target,Food,Aiming,
        !Imported && Elapsed<(Food ? 4.6 : 2.) ? Elapsed : -1.,Food ? (Granary ? 350. : 150.) : M.Radius,Now);
    // Keep the creature's impact independent of the player's in-hand spell.
    if (Calf && !Imported)
    {
        const auto& L=Calf->Lessons;
        const double ImpactAge=Calf->Time-L.CastAt;
        const bool Grain=L.LastCast==EMiracle::Food;
        const bool Show=L.LastCast!=EMiracle::None && ImpactAge<(Grain ? 4.6 : 2.);
        if (Show && !CalfMiracleArt) CalfMiracleArt=MakeShared<FMiracleArt>();
        if (CalfMiracleArt) CalfMiracleArt->Draw(*Island,L.Target,Grain,false,Show ? ImpactAge : -1.,Grain ? 230. : M.Radius,Now);
    }
}

void AEdenCamera::AgoraView()
{
    CenterPointer();
    Focus=DesiredFocus=Island->Grid.SourceXY(Village->Magic.PoleBase);
    Lift=0;
    Arm=DesiredArm=57;
    Tilt=DesiredTilt=32;
    TargetHeight=8.;
    Azimuth=DesiredAzimuth=13;
    UpdatePose(0);
    SetPointer(FVector2D(.5,.5));
}

void AEdenCamera::TempleView()
{
    CenterPointer();
    if (Island->Citadel)
    {
        Focus=DesiredFocus=Island->Grid.SourceXY(Island->Citadel->Point(FVector(-1700,-600,0)));
        Lift=0;
        Arm=DesiredArm=78;
        Tilt=DesiredTilt=35;
        TargetHeight=6.;
        Azimuth=DesiredAzimuth=-55.-Island->Citadel->Orientation.Rotator().Yaw;
        UpdatePose(0);
        SetPointer(FVector2D(.5,.5));
        return;
    }
    Focus=DesiredFocus=Island->Grid.SourceXY(Village->TempleCenter-FVector(1870,0,0));
    Lift=0;
    Arm=DesiredArm=93;
    Tilt=DesiredTilt=30;
    TargetHeight=9.;
    Azimuth=DesiredAzimuth=24;
    UpdatePose(0);
    SetPointer(FVector2D(.5,.5));
}

bool AEdenCamera::TempleHit() const
{
    if (!Village) return false;
    const FVector Eye=GetActorLocation(),Base=Village->TempleCenter;
    if (Island->Citadel) return Island->Citadel->Hit(Eye,DropPoint);
    auto Intersects=[&](double Radius,double Bottom,double Top)
    {
        const FBox Bounds(Base+FVector(-Radius,-Radius,Bottom),Base+FVector(Radius,Radius,Top));
        return FMath::LineBoxIntersection(Bounds,Eye,DropPoint,DropPoint-Eye);
    };
    return Intersects(1530.,0.,1040.) || Intersects(1340.,1040.,1675.) ||
        Intersects(1050.,1675.,2425.) || Intersects(800.,2425.,3070.) || Intersects(480.,3070.,3711.);
}

void AEdenCamera::TempleCommand(int32 Command,bool ByGesture)
{
    if (!Village || (Calf && Calf->Close)) return;
    auto& S=*Village;
    auto& M=S.Magic;
    const EMiracle Previous=M.Selected;
    const bool Picking=Calf && Calf->SpellUntil>0.;
    const double HeldScale=M.Aiming() ? .72+.28*M.Remaining() : 0.;
    switch (Command)
    {
    case TemplePanel::Focus:
        TempleView();
        S.Report(S.Held>=0 ? TEXT("PPM na świątyni przydzieli dorosłego") : TEXT("2   Agora i totem     •     PPM na symbolu cudu"));
        break;
    case TemplePanel::Less:
    case TemplePanel::More:
    {
        const int32 Before=S.PrayerTarget;
        S.SetPrayerTarget(Before+(Command==TemplePanel::More ? 1 : -1));
        if (S.PrayerTarget==Before) S.Report(Before ? TEXT("Brak wolnych miejsc lub dorosłych") : TEXT("Nikt nie jest przydzielony"));
        break;
    }
    case TemplePanel::Heal:
    case TemplePanel::Food:
    {
        if (Held>=0 || S.Held>=0 || S.Supply.Busy() || TapRock>=0)
        {
            S.Report(TEXT("Najpierw opróżnij dłoń"));
            return;
        }
        if (Calf) Calf->Cancel();
        const int32 Slot=Command==TemplePanel::Heal ? 0 : 1;
        M.Source=M.Hot>=0 && M.Hot%2==Slot ? M.Hot : Slot;
        const EMiracle Requested=Command==TemplePanel::Heal ? EMiracle::Heal : EMiracle::Food;
        S.SelectMiracle(M.Selected==Requested ? EMiracle::None : Requested);
        break;
    }
    case TemplePanel::Cancel:
        if (!Picking && Previous==EMiracle::None) return;
        if (Calf) Calf->Cancel();
        S.SelectMiracle(EMiracle::None);
        break;
    case TemplePanel::Fold:
        M.Collapsed=!M.Collapsed;
        break;
    default: return;
    }
    if (Command==TemplePanel::Heal || Command==TemplePanel::Food || Command==TemplePanel::Cancel)
    {
        if (M.Selected==EMiracle::None)
        {
            M.DismissAge=0.;
            M.Dismissed=Previous;
            M.DismissScale=HeldScale;
            if (Calf) Calf->MagicStamp=-10.;
        }
        else M.DismissAge=1.;
        if (Soundscape) Soundscape->SelectSpell(M.Selected,ByGesture);
    }
    else if (Soundscape) Soundscape->Play(EEdenCue::Menu);
}

bool AEdenCamera::HandleMiracles(float Seconds,bool Pressed,bool Released,bool Down)
{
    if (!Village) return false;
    auto& S=*Village;
    auto& M=S.Magic;
    M.Hot=INDEX_NONE;
    M.TotemHover=false;
    const bool ContinuePour=M.Pouring() && Down && !Released && !bDrag && !bChord;
    if (!ContinuePour) M.Flowing=false;
    if (M.ConsumeRelease)
    {
        M.ConsumeRelease=Down && !Released;
        if (!Pressed) return true;
    }
    if (Held>=0 || S.Held>=0 || S.Supply.Busy() || TapRock>=0) return false;
    const bool Free=!bDrag && !bChord && !(Calf && (Calf->Hovered || Calf->Holding() ||
        Calf->Input!=FEdenCalf::EInput::Idle)) && S.Hover<0 && Hover<0;
    const FVector Eye=GetActorLocation();
    const double Depth=FVector::Distance(Eye,DropPoint);
    auto Hit=[&](FVector Point,double R)
    {
        const double D=(Point-Eye)|Ray;
        if (D<=0 || D>Depth+R || D>28000.) return false;
        return FVector::DistSquared(Eye+D*Ray,Point)<FMath::Square(FMath::Max(R,.012*D));
    };
    if (!M.Dragging && !bDrag && !bChord && !ContinuePour)
    {
        for (int32 I=0;I<4;++I)
        {
            const FVector Point=M.Symbols[I]+FVector(0,0,16.*FMath::Sin((S.Time+S.Accumulator)*2.+I));
            const double R=I<2 ? 238. : 186.;
            bool Reached=Hit(Point,R);
            // The agora's coarse physics box encloses the palm. Check its
            // actual mesh before letting a box hit hide a visible symbol.
            if (!Reached && I>=2 && Island->Citadel && Island->Citadel->HasSpells())
            {
                const double D=(Point-Eye)|Ray;
                const int32 Agora=S.Towns[S.TempleTown].Belief.AgoraItem;
                if (D>Depth+R && D<28000. && Island->Items.IsValidIndex(Agora) &&
                    Island->Items[Agora].Bounds.ExpandBy(15.).IsInsideOrOn(DropPoint) &&
                    FVector::DistSquared(Eye+D*Ray,Point)<FMath::Square(FMath::Max(R,.012*D)))
                {
                    double Limit=D-R;
                    Reached=Island->TraceScenery(Eye,Ray,Limit)==INDEX_NONE;
                }
            }
            if (Reached && S.WorshipVisible(Eye,Point)) { M.Hot=I; break; }
        }
        if (M.Hot>=0 && (!Calf || !Calf->Holding() || Calf->Mode==0))
        {
            Contact=M.Symbols[M.Hot];
            Hover=INDEX_NONE;
            // Passing over an icon mid-stroke must not break the trace.
            if (Calf && !Pressed && !Released && !Calf->BlockDrawing &&
                M.Selected==EMiracle::None && Calf->Input==FEdenCalf::EInput::Idle)
                DrawGesture(Seconds);
            if (Pressed)
            {
                TempleCommand(M.Hot%2 ? TemplePanel::Food : TemplePanel::Heal);
                M.ConsumeRelease=Down && !Released;
            }
            return true;
        }
        const FVector Head=M.TotemHead(S.WorshipPercent);
        const FVector Top(125.,125.,0.);
        M.TotemHover=Hit(Head,222.) || FMath::LineBoxIntersection(
            FBox(M.PoleBase-Top,Head+Top),Eye,DropPoint,DropPoint-Eye);
        if (M.TotemHover && Free) Contact=Head;
    }
    if (Pressed && Free && (M.TotemHover || (S.AgoraHover==S.TempleTown && !M.Aiming())))
    {
        M.Dragging=true;
        M.StartTarget=S.WorshipPercent;
        M.StartY=Pointer.Y;
    }
    if (M.Dragging)
    {
        const int32 Delta=FMath::RoundToInt((M.StartY-Pointer.Y)*100./(Screen.Y*.35));
        if (FMath::Abs(Delta)>=2 || S.WorshipPercent!=M.StartTarget)
            S.SetWorshipPercent(M.StartTarget+Delta);
        Contact=M.TotemHead(S.WorshipPercent);
        if (Released || !Down)
        {
            if (FMath::Abs(Delta)<2)
            {
                const int32 Changed=S.RotateWorshippers();
                S.Report(!S.WorshipPercent ? TEXT("Przeciągnij totem w górę z wciśniętym PPM") :
                    Changed ? FString::Printf(TEXT("Zmieniono wiernych  ·  %d"),Changed) :
                    TEXT("Nie ma teraz wypoczętych zastępców"));
            }
            if (Soundscape) Soundscape->Play(EEdenCue::Menu);
            M.Dragging=false;
        }
        return true;
    }
    if (M.Selected==EMiracle::None) return false;
    if (Calf)
    {
        Calf->BlockDrawing=true;
        if (!Calf->Stroke.IsEmpty()) Calf->ClearGesture();
    }
    const bool Food=M.Selected==EMiracle::Food;
    M.Aim=DropPoint;
    const FVector Bowl=S.WorshipCenter+FVector(0,0,M.BowlHeight*.78);
    if (Food && Hit(Bowl,256.) && S.WorshipVisible(Eye,Bowl)) M.Aim=S.WorshipCenter+FVector(-564,0,0);
    if (Food && S.Towns.IsValidIndex(S.StoreHover)) M.Aim=S.Towns[S.StoreHover].Store;
    if (!Food && S.People.IsValidIndex(S.Hover)) M.Aim=S.People[S.Hover].Position;
    if (!Food && Calf && Calf->Hovered) M.Aim=Calf->Feet;
    Hover=INDEX_NONE;
    Contact=M.Aim;
    if ((Pressed || ContinuePour) && !bDrag && !bChord)
    {
        // Only the first successful delivery of a horn is a demonstration,
        // even if the player pauses and resumes pouring several times.
        const bool Demonstration=Calf && (!Food || !M.OpenHorn());
        const bool Self=!Food && Calf && Calf->Damage>0. && FVector::Dist(Calf->Feet,M.Aim)<=M.Radius+90.;
        const auto Before=Demonstration ? Calf->Lessons.Witness(*Calf,S,*Island,M.Selected,M.Aim,
            Food ? S.StoreHover : INDEX_NONE) : FCalfWitness{};
        const bool Success=M.Aiming() && (Food ?
            S.PourFood(M.Aim,S.StoreHover,Down && !Released ? Seconds : 0.) :
            S.CastMiracle(M.Aim,INDEX_NONE,Calf.Get()));
        if (!Success)
        {
            if (!M.Aiming()) S.Report(S.PrayerTarget ? TEXT("Poczekaj na naładowanie cudu") : TEXT("Naciśnij 2 i podnieś totem prawym przyciskiem"));
            if (Soundscape) Soundscape->Play(EEdenCue::MiracleFail);
        }
        else
        {
            if (Demonstration)
                Calf->Lessons.Observe(*Calf,S,*Island,M.Effect,M.Origin,Food ? M.Delivery : INDEX_NONE,Self,&Before);
            if (!Down || Released) M.Flowing=false;
            M.ConsumeRelease=M.Selected==EMiracle::None && Down && !Released;
            if (Pressed && Soundscape) Soundscape->Play(Food ? EEdenCue::MiracleFood : EEdenCue::MiracleHeal,M.Origin);
        }
    }
    return true;
}
