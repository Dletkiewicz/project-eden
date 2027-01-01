#include "EdenCamera.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "EdenIsland.h"
#include "VillageSimulation.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace
{
bool ValidHitch(const AEdenIsland& Island,int32 Index)
{
    if (!Island.Items.IsValidIndex(Index)) return false;
    const auto& Item=Island.Items[Index];
    return Item.AnchorItem==Index && Item.Group.IsValid() && Item.Index<Item.Group->GetInstanceCount() &&
        !Item.bHarvested && !Item.bUprooted;
}

// Collar radius is subtracted from the horizontal distance to the neck axis.
double CordSpan(FVector Feet,FVector Knot)
{
    const double Across=FMath::Max(0.,FVector::Dist2D(Feet,Knot)-76.*FEdenCalf::Scale);
    return FMath::Sqrt(Across*Across+FMath::Square(Feet.Z+347.*FEdenCalf::Scale-Knot.Z));
}

// Confinement changes attention and the choice of a safe place to stand.
// The knot is felt, but neither a hidden resident nor a warehouse ledger is.
struct FHitchFocus
{
    FVector Point=FVector::ZeroVector;
    double Interest=0.,Standoff=0.;
};

FHitchFocus HitchFocus(const FEdenCalf& C,bool Granary)
{
    FHitchFocus Best;
    if (!C.Attached || C.Anchor<0 || C.Resting || C.Fatigue>=C.TiredThreshold) return Best;
    const auto& P=C.Perception;
    auto Consider=[&](FVector Point,double Interest,double Standoff)
    {
        const double Distance=FVector::Dist2D(C.Feet,Point);
        const double Value=Interest/(1.+Distance/4800.);
        if (Value>Best.Interest) Best={Point,Value,Standoff};
    };
    if (C.Mode==0 && P.HandSeen)
        Consider(P.HandPoint+FVector(0,0,180.),P.HandOffering ? 1.8 : 1.25,490.);
    if (C.Mode==2 && P.Heard && P.HeardUntil>C.Time) Consider(P.Sound,1.3,590.);
    for (const auto& Person:P.People)
    {
        if (!Person.Visible && (!Person.Known() || C.Time-Person.LastSeen>.8)) continue;
        const FVector Face=Person.Point+FVector(0,0,145.*Person.Height);
        if (C.Mode==0 && Person.Amount>0)
            Consider(Face,Granary && Person.PuttingDown ? 1.45 : .65,600.);
        else if (C.Mode==1 && Person.Health<1.)
            Consider(Face,.6+1.6*(1.-Person.Health)+.25*P.Affinity(Person.Id),480.);
        else if (C.Mode==2 && Person.Moving)
            Consider(Face,.65-.22*P.Affinity(Person.Id),670.);
    }
    if (Granary && C.Mode!=2)
    {
        for (const auto& Store:P.Stores)
            if (Store.Visible && FVector::Dist2D(Store.Point,C.Knot)<1900.)
                Consider(Store.Point+FVector(0,0,360.),.35+.55*FMath::Max(Store.FoodNeed,Store.WoodNeed),1900.);
    }
    return Best;
}

bool FindHitch(AEdenIsland& Island,FVillageNavigation& Nav,int32 Index,FVector Hit,FVector From,
               FVector& Outside,FVector& Knot,TArray<FVector>& Route)
{
    if (!ValidHitch(Island,Index)) return false;
    const auto& Item=Island.Items[Index];
    const FVector Origin=Item.Original.GetLocation();
    const bool Granary=Item.ModelName.EndsWith(TEXT("_STORAGE_PIT"));
    const FVector Pick=Item.bTree || !Item.Bounds.ExpandBy(50.).IsInsideOrOn(Hit) ? Origin : Hit;
    const FVector Axis=(From-Origin).GetSafeNormal2D(1.e-6,FVector::ForwardVector);
    FVector Mount=Pick;
    const double Height=FMath::Clamp((Item.Bounds.Max.Z-Origin.Z)*.47,50.,210.);
    Mount.Z=Origin.Z+Height;
    // Search near the indicated face first. The village grid already excludes
    // foundations, water, fence posts and the animal's lateral clearance.
    for (int32 I=0;I<12;++I)
    {
        const double Angle=(I%2 ? -1. : 1.)*((I+1)/2)*30.;
        const FVector Dir=FRotator(0,Angle,0).RotateVector(Axis);
        // The circular store is open on top. A ray through its courtyard
        // often selects a far post. Tie to the near outer wall instead.
        const FVector Probe=Granary ? Origin+Dir*1540. : Pick+Dir*(I==0 ? 180. : 540.);
        if (!Nav.Project(Probe,Outside,I==0 ? 3200.f : 1500.f)) continue;
        if (Item.bTree)
        {
            Knot=Mount+(Outside-Origin).GetSafeNormal2D()*FMath::Clamp(Item.PickExtent.Z*.04,8.,40.);
        }
        else
        {
            // Trace back from outside. Clipping a rooftop or an inner courtyard
            // still fastens the line to the outermost actual triangle.
            const FVector Start=Outside+FVector(0,0,Granary ? 145. : 180.);
            double Depth=0.;
            const FVector First=Granary ? Origin+FVector(0,0,145.) : Mount;
            for (const FVector& Aim:{First,Pick,Origin+FVector(0,0,Height),Item.Bounds.GetCenter()})
            {
                const FVector Direction=(Aim-Start).GetSafeNormal();
                Depth=FVector::Dist(Aim,Start)+600.;
                if (Island.TraceSurface(Item,Start,Direction,Depth))
                {
                    Knot=Start+Direction*(Depth-4.);
                    if (Knot.Z>Nav.Ground(Knot)+24. && (!Granary || Depth<1050.)) break;
                }
                Depth=0.;
            }
            if (Depth<=0.) continue;
        }
        if (Nav.Route(From,Outside,Route)) return true;
        // A failed long A* query means the connected region cannot be reached.
        if (FVector::Dist2D(From,Outside)>10000.) return false;
    }
    return false;
}

struct FLeadPick
{
    int32 Index=-1;
    FVector Point=FVector::ZeroVector;
    bool Line=false;
    double Length=0;
};

FLeadPick PickLead(const AEdenIsland& Island,const FEdenCalf& C,FVector Eye,FVector Ray,double Height)
{
    FLeadPick Pick;
    double Depth=250000.;
    const int32 Hit=Island.TraceScenery(Eye,Ray,Depth);
    if (Hit>=0) Pick.Index=Island.Items[Hit].AnchorItem;
    if (C.Anchor>=0 && C.Lead->Pick(Eye,Ray,Depth,8./Height,Pick.Point,Pick.Length) &&
        (Pick.Index!=C.Anchor || Pick.Length>55.))
    {
        Pick.Line=true;
        Depth=FVector::Dist(Eye,Pick.Point);
    }
    else if (ValidHitch(Island,Pick.Index)) Pick.Point=Eye+Ray*Depth;
    else return {};
    // The hand's physics ray stops on coarse boxes. Compare the exact contact
    // against terrain separately so a solid box never hides its own surface.
    const int32 Samples=FMath::Clamp(FMath::CeilToInt(Depth/120.),1,1500);
    for (int32 I=1;I<=Samples;++I)
    {
        const FVector P=Eye+Ray*(Depth*I/Samples);
        if (P.Z+3.<C.Lead->Nav.Ground(P)) return {};
    }
    return Pick;
}
}

bool CheckCalfLeashIntent()
{
    FEdenCalf C;
    C.Attached=true;
    C.Anchor=2;
    C.Time=2.;
    auto& P=C.Perception;
    P.HandSeen=P.Heard=true;
    P.HeardUntil=3.;
    P.HandPoint=FVector(860.,0.,0.);
    P.Sound=FVector(-650.,480.,130.);
    auto& Friend=P.People.AddDefaulted_GetRef();
    Friend.Id=0;
    Friend.Health=.45;
    Friend.Point=FVector(0.,840.,0.);
    Friend.Visible=true;
    Friend.LastSeen=C.Time;
    Friend.Confidence=1.;
    C.Mode=0;
    const bool Study=FVector::Dist2D(HitchFocus(C,true).Point,P.HandPoint)<1.;
    C.Mode=1;
    const bool Care=FVector::Dist2D(HitchFocus(C,true).Point,Friend.Point)<1.;
    C.Mode=2;
    const bool Guard=HitchFocus(C,true).Point.Equals(P.Sound);
    C.Time+=2.;
    Friend.Visible=false;
    bool Stale=HitchFocus(C,true).Interest==0.;
    C.Mode=1;
    Stale&=HitchFocus(C,true).Interest==0.;
    C.Mode=0;
    P.HandSeen=false;
    auto& Store=P.Stores.AddDefaulted_GetRef();
    Store.Visible=true;
    Store.Point=FVector(0.,1600.,0.);
    Store.FoodNeed=1.;
    const bool Context=HitchFocus(C,true).Interest>0. && HitchFocus(C,false).Interest==0.;
    C.Attached=false;
    const bool Released=HitchFocus(C,true).Interest==0. && C.Experience.Model.LastRatedId()==0 &&
        C.Lessons.Mentor.DeliveryBias(true,1.)==0. && !C.Lessons.Food.Points && !C.Lessons.Heal.Points;
    const bool Pass=Study && Care && Guard && Stale && Context && Released;
    UE_LOG(LogTemp,Display,TEXT("EDEN_LEASH_INTENT %s study=%d care=%d guard=%d stale=%d context=%d released=%d"),
        Pass ? TEXT("PASS") : TEXT("FAIL"),Study,Care,Guard,Stale,Context,Released);
    return Pass;
}

void AEdenCamera::CalfLeash(int32 Mode,bool Attach,bool GestureHit)
{
    auto& C=*Calf;
    CancelExperiment();
    C.Mind.Stop(C,1.);
    if (!Attach || !C.Attached || (C.Anchor<0 && !GestureHit))
    {
        C.Anchor=-1;
        C.Tension=C.RestLength=C.ReelSpeed=0.;
        C.Path.Reset();
        C.Lead->Returning=false;
        C.Lead->Curve.Reset();
        C.NextIdle=C.Time+9.;
        if (!Attach) C.Home=C.Feet;
    }
    C.Mode=Mode;
    C.Switch=1.;
    C.Attached=Attach;
    C.LastOrder=-1.;
    C.Cancel();
    CalfSound(GestureHit ? 7+Mode : Attach ? 4 : 6);
    Village->Report(Attach ? C.Name(Mode) : TEXT("Smycz odpięta"));
}

void AEdenCamera::CalfOrder()
{
    auto& C=*Calf;
    auto& L=*C.Lead;
    // Only a hitch needs a second click. Ground orders go straight to routing.
    const bool Twice=C.TargetItem>=0 && C.Time-C.LastOrder<.38 && C.TargetItem==C.LastItem &&
        (C.Down-C.LastClick).Size()<Screen.Y*.035;
    C.LastItem=C.TargetItem;
    C.LastClick=C.Down;
    C.LastOrder=Twice || C.TargetItem<0 ? -1. : C.Time;
    if (C.Anchor>=0)
    {
        if (Twice && C.Anchor==C.TargetItem)
        {
            C.Anchor=-1;
            CalfLeash(C.Mode,true);
        }
        return;
    }
    TArray<FVector> Path;
    FVector To,Knot;
    if (C.TargetItem>=0)
    {
        if (!Twice) return;
        if (!FindHitch(*Island,L.Nav,C.TargetItem,C.Target,C.Feet,To,Knot,Path))
        {
            Village->Report(TEXT("Brak dostępnego miejsca przy tym obiekcie"));
            return;
        }
        C.Anchor=C.TargetItem;
        C.Knot=Knot;
        L.Approach=To;
        L.Minimum=CordSpan(To,Knot)+24.;
        C.RestLength=FMath::Max(960.,L.Minimum+490.);
        L.Length=FMath::Max(C.RestLength,CordSpan(C.Feet,Knot));
        L.Returning=true;
        L.NextRoute=C.Time+.55;
        L.Curve.Reset();
        Village->Report(Island->Items[C.Anchor].bTree ? TEXT("Smycz przywiązana do drzewa") :
            TEXT("Smycz przywiązana do budynku"));
    }
    else if (!L.Nav.Project(C.Target,To,400.f) || !L.Nav.Route(C.Feet,To,Path))
    {
        Village->Report(TEXT("Krowa nie może tam dojść"));
        return;
    }
    C.Path=MoveTemp(Path);
    C.Waypoint=0;
    if (C.Anchor>=0) CalfSound(4);
    else
    {
        // Mark the point the calf can actually reach after terrain projection.
        C.OrderMark=To;
        C.OrderStamp=C.Time;
        CalfSound(FEdenAudio::CalfPoint);
    }
}

bool AEdenCamera::LeadInput(bool Pressed,bool Released,double Seconds)
{
    auto& C=*Calf;
    auto& L=*C.Lead;
    using E=FEdenCalf::EInput;
    if (!C.Attached) return false;
    if (Pressed)
    {
        const FVector Eye=GetActorLocation();
        const FLeadPick Pick=PickLead(*Island,C,Eye,Ray,Screen.Y);
        C.Down=Pointer;
        if (Pick.Line)
        {
            C.Input=E::Reel;
            C.LastOrder=-1.;
            L.StartLength=C.RestLength;
            L.DragDepth=FVector::Dist(Pick.Point,Eye);
            L.DragStart=Pick.Point;
            L.DragAxis=(Pick.Point-C.Knot).GetSafeNormal();
            L.DragAxis-=GetActorForwardVector()*(L.DragAxis|GetActorForwardVector());
            L.DragAxis=L.DragAxis.GetSafeNormal(1.e-6,GetActorUpVector());
            L.Dragged=false;
            L.ClickLength=FMath::Clamp(Pick.Length,L.Minimum,C.RestLength);
        }
        else
        {
            if (C.Anchor>=0 && Pick.Index!=C.Anchor) return false;
            C.Input=E::Order;
            C.TargetItem=Pick.Index;
            C.Target=Pick.Index>=0 ? Pick.Point : DropPoint;
        }
    }
    const double Travel=(C.Down-Pointer).Size()/Screen.Y;
    if (C.Input==E::Reel)
    {
        L.Dragged|=Travel>.008;
        if (L.Dragged || Released)
        {
            const FVector Delta=GetActorLocation()+Ray*L.DragDepth-L.DragStart;
            const double Wanted=L.StartLength+(Delta|L.DragAxis)*1.65;
            const double Old=C.RestLength;
            C.RestLength=L.Dragged ? FMath::Clamp(Wanted,L.Minimum,L.Minimum+3400.) : L.ClickLength;
            C.ReelSpeed=FMath::Abs(C.RestLength-Old)/FMath::Max(.001,Seconds);
            if (C.RestLength>Old+1.) C.NextIdle=C.Time+.18;
        }
        if (Released)
        {
            C.Input=E::Idle;
            C.ShowHint=2.;
            Village->Report(FString::Printf(TEXT("Długość smyczy   %.1f m"),C.RestLength*.01));
        }
    }
    else if (C.Input==E::Order && Released)
    {
        C.Input=E::Idle;
        if (Travel<.04) CalfOrder();
    }
    return true;
}

bool AEdenCamera::CanStepCalf(FVector Next) const
{
    const auto& C=*Calf;
    if (C.Anchor<0 || C.Lead->Returning) return true;
    Next.Z=C.Lead->Nav.Ground(Next);
    const double Span=CordSpan(Next,C.Knot);
    return Span<=C.RestLength+FMath::Min(55.,C.RestLength*.05) || Span<CordSpan(C.Feet,C.Knot);
}

void AEdenCamera::TickLead(double Seconds)
{
    auto& C=*Calf;
    auto& L=*C.Lead;
    C.LeadHover=-1;
    C.OnLine=false;
    if (C.Input!=FEdenCalf::EInput::Reel) C.ReelSpeed=0.;
    if (C.Time>=L.NextRefresh)
    {
        L.Nav.Refresh(*Island,&C.Feet);
        L.NextRefresh=C.Time+.75;
    }
    if (!C.Attached || C.Anchor<0) return;
    if (!ValidHitch(*Island,C.Anchor))
    {
        CalfLeash(C.Mode,false);
        return;
    }
    const double Span=CordSpan(C.Feet,C.Knot);
    // Reeling changes the desired radius immediately. The paid-out rope
    // follows the animal's safe return, never teleporting or stretching it.
    L.Length=FMath::Max(Span-FMath::Min(55.,Span*.045),
        FMath::FInterpConstantTo(L.Length,C.RestLength,Seconds,1100.));
    const double Load=FMath::SmoothStep(.80,1.04,Span/FMath::Max(1.,L.Length));
    C.Tension=FMath::Lerp(C.Tension,Load,1.-FMath::Exp(-9.*Seconds));
    if (C.Close || Village->Supply.bFeeding || C.Input==FEdenCalf::EInput::Feed) return;
    const bool Moving=C.Path.IsValidIndex(C.Waypoint);
    if (L.Returning && Moving) return;
    if (L.Returning && FVector::Dist2D(C.Feet,L.Approach)<20.)
    {
        L.Returning=false;
        C.NextIdle=C.Time+1.;
    }
    if (L.Returning || Span>C.RestLength+8.)
    {
        if (C.Time<L.NextRoute) return;
        C.Waypoint=0;
        L.Returning=true;
        L.NextRoute=C.Time+.6;
        if (!L.Nav.Route(C.Feet,L.Approach,C.Path))
        {
            CalfLeash(C.Mode,false);
            Village->Report(TEXT("Droga do uwięzi zablokowana"));
        }
        return;
    }
    if (C.Input!=FEdenCalf::EInput::Idle || C.Lessons.Focusing(C.Time) || C.Resting || C.Fatigue>=C.TiredThreshold) return;
    const bool Granary=Island->Items[C.Anchor].ModelName.EndsWith(TEXT("_STORAGE_PIT"));
    const auto FocusAt=HitchFocus(C,Granary);
    if (FocusAt.Interest>0.)
    {
        C.Mind.Interest=FocusAt.Point;
        C.Mind.InterestUntil=C.Time+.35;
        C.Mind.Excitement=FMath::Min(1.,FocusAt.Interest);
    }
    if (Moving || C.Time<C.NextIdle) return;
    C.NextIdle=C.Time+2.6;
    const FVector Out=(L.Approach-C.Knot).GetSafeNormal2D(1.e-6,FVector::ForwardVector);
    double Best=MAX_dbl;
    FVector Next=FVector::ZeroVector;
    // Pick a walkable point on the accessible side. Both the line of sight
    // from the hitch and the full next leg must stay clear of obstacles.
    for (int32 I=0;I<16;++I)
    {
        const double Angle=FMath::Sin(C.Time*1.7+I*3.71)*68.;
        const double Radius=(C.RestLength-L.Minimum)*(1.-(I%4)*.23);
        FVector Goal=L.Approach+FRotator(0,Angle,0).RotateVector(Out)*Radius;
        Goal.Z=L.Nav.Ground(Goal);
        if (FVector::Dist2D(C.Feet,Goal)<70. || CordSpan(Goal,C.Knot)>C.RestLength+6. ||
            !L.Nav.Walkable(Goal) || !L.Nav.Walkable(C.Feet) || !L.Nav.Walkable(L.Approach) ||
            !L.Nav.Clear(L.Approach,Goal) || !L.Nav.Clear(C.Feet,Goal)) continue;
        const double Distance=FVector::Dist2D(Goal,FocusAt.Point);
        const double Watch=FocusAt.Interest*FMath::Abs(Distance-FocusAt.Standoff);
        const double Patrol=C.Mode==2 ? .4*(C.RestLength-CordSpan(Goal,C.Knot)) : 0.;
        const double Cost=Watch+Patrol+.08*FVector::Dist2D(C.Feet,Goal)+I*9.;
        if (Cost<Best) { Best=Cost; Next=Goal; }
        if (FocusAt.Interest==0. && C.Mode!=2) break;
    }
    if (Best<MAX_dbl)
    {
        C.Path={Next};
        C.Waypoint=0;
    }
}

void AEdenCamera::DrawLead()
{
    auto& C=*Calf;
    const FVector Eye=GetActorLocation();
    if (C.Attached && !C.Close && !C.Hovered && Held<0 && Village->Held<0 && !Village->Supply.Busy())
    {
        const FLeadPick Pick=PickLead(*Island,C,Eye,Ray,Screen.Y);
        C.LeadHover=Pick.Index;
        C.OnLine=Pick.Line;
        if (Pick.Line || (C.Holding() && Pick.Index>=0)) Contact=Pick.Point;
    }
    if (C.Holding() && !C.Close)
    {
        const double Depth=FMath::Min(FVector::Dist(Eye,Contact),FVector::Dist(Eye,C.Feet)+1200.);
        Contact=Eye+Ray*FMath::Max(95.,Depth*.82);
    }
    C.Lead->Draw(*Island,C,C.Anchor>=0 ? C.Knot : Contact);
}
bool AEdenCamera::CheckCalfAnchors()
{
    auto& C=*Calf;
    const FEdenCalf Previous=C;
    const FTransform Pose=GetActorTransform();
    const auto OldPointer=Pointer;
    const FVector OldRay=Ray,OldDrop=DropPoint,OldContact=Contact;
    const FString Notice=Village->Notice;
    const double NoticeEnd=Village->NoticeEnd;
    // Keep this rapid batch of queries out of the game's audible test track.
    TGuardValue<TSharedPtr<FEdenAudio>> Muted(Soundscape,TSharedPtr<FEdenAudio>());
    C.Cancel();
    C.Hovered=false;
    C.Close=false;
    C.Anchor=-1;
    C.Attached=true;
    auto& L=*C.Lead;
    TArray<FCalfFixture> Cases;
    Cases.SetNum(4);
    for (auto& F:Cases) F.Item=-1;
    const double Focal=Screen.Y*8./(9.*FMath::Tan(FMath::DegreesToRadians(35.)));
    auto PixelFor=[&](FVector Point)
    {
        const FVector Delta=Point-GetActorLocation();
        const double Scale=Focal/FMath::Max(1.,Delta|GetActorForwardVector());
        return Screen*.5+FVector2D(Delta|GetActorRightVector(),-(Delta|GetActorUpVector()))*Scale;
    };
    auto Sample=[&](FVector2D Pixel,bool Press,bool Release)
    {
        C.Time+=1./60.;
        Pointer=Pixel;
        Ray=PointerRay(Pixel);
        return CalfInput(Press,Release,1./60.,false);
    };
    auto Click=[&](FVector2D Pixel)
    {
        Sample(Pixel,true,false);
        Sample(Pixel,false,true);
        Sample(Pixel,false,false);
    };
    int32 Parts=0,Hits=0,Routes=0,Compound=0,Enclosed=0;
    TSet<FString> Types,Picked,Reached;
    for (int32 I=0;I<Island->Items.Num();++I)
    {
        const auto& Item=Island->Items[I];
        if (Item.AnchorItem<0) continue;
        const FVector Origin=Item.Original.GetLocation();
        const double Radius=Item.Bounds.GetExtent().Size2D();
        if (Item.bTree && (Cases[0].Item>=0 || FVector::Dist2D(C.Feet,Origin)>9500. ||
            Item.PickExtent.Z<220. || Item.PickExtent.Z>650.)) continue;
        if (!Item.bTree)
        {
            ++Parts;
            Types.Add(Item.ModelName);
            if (Item.AnchorItem!=I) ++Compound;
        }
        // Shoot from above and then the side, varying the offset for doorways
        // and open courtyards. Do not equate box containment with selection.
        FLeadPick Pick;
        const double H=FMath::Max(100.,Item.Bounds.Max.Z-Origin.Z);
        for (int32 J=0;J<24;++J)
        {
            const FVector Side=FRotator(0,137.5*J,0).Vector();
            const FVector Eye=Origin+Side*(Radius+800.)+FVector(0,0,H+930.);
            const FVector Aim=Origin+Side*(J%5*.12*Radius)+FVector(0,0,H*.42);
            const FVector Direction=(Aim-Eye).GetSafeNormal();
            double Depth=16000.;
            if (Island->TraceScenery(Eye,Direction,Depth)!=I) continue;
            Pick=PickLead(*Island,C,Eye,Direction,Screen.Y);
            if (Pick.Index==Item.AnchorItem) break;
        }
        const bool Direct=Pick.Index==Item.AnchorItem;
        // One freestanding totem model is placed entirely inside a Norse
        // house. An exterior ray must hit the house first, and both must
        // resolve to the very same hitch. Count this separately.
        if (!Direct && Item.AnchorItem!=I)
        {
            const FVector Eye=Origin+FVector(0,0,H+1200.);
            const FVector Direction=(Item.Bounds.GetCenter()-Eye).GetSafeNormal();
            double Depth=3000.;
            if (Island->TraceSurface(Item,Eye,Direction,Depth) &&
                Island->TraceScenery(Eye,Direction,Depth)==Item.AnchorItem)
                Pick=PickLead(*Island,C,Eye,Direction,Screen.Y);
        }
        if (!Item.bTree && Pick.Index==Item.AnchorItem)
        {
            if (Direct) ++Hits;
            else ++Enclosed;
            Picked.Add(Item.ModelName);
        }
        FVector Outside,Knot;
        TArray<FVector> Path;
        const bool Routed=FindHitch(*Island,L.Nav,Item.AnchorItem,Pick.Index>=0 ? Pick.Point : Origin,C.Feet,Outside,Knot,Path);
        if (!Item.bTree)
        {
            if (Routed) { ++Routes; Reached.Add(Item.ModelName); }
            UE_LOG(LogTemp,Display,TEXT("EDEN_HITCH type=%s id=%d owner=%d visible=%d route=%d"),
                *Item.ModelName,I,Item.AnchorItem,Direct,Routed);
        }
        const int32 Slot=Item.bTree ? 0 : Item.ModelName==TEXT("MSH_B_NORS_1") ? 1 :
            Item.ModelName==TEXT("MSH_B_NORS_STORAGE_PIT") ? 2 : Item.ModelName==TEXT("MSH_B_NORS_CRECHE") ? 3 : -1;
        if (!Routed || Slot<0 || Cases[Slot].Item>=0 || Pick.Index!=Item.AnchorItem) continue;
        // Save a reproducible view containing the animal, clasp and front wall.
        const FVector Out=(Outside-Knot).GetSafeNormal2D();
        for (int32 J=0;J<36;++J)
        {
            const FVector Dir=FRotator(0,FMath::Sin(2.4*J)*57.,0).RotateVector(Out);
            FVector Feet=Outside+Dir*(700.-(J%3)*130.);
            Feet.Z=L.Nav.Ground(Feet);
            if (!L.Nav.Walkable(Feet) || !L.Nav.Clear(Outside,Feet)) continue;
            const FVector Aim=(Feet+Knot)*.5+FVector(0,0,180.);
            const FVector Eye=Aim+FRotator(0,(J%2 ? -1. : 1.)*(50.+J%4*10.),0).RotateVector(Dir)*1840.+FVector(0,0,1200.);
            bool Clear=true;
            for (double Height:{110.,345.,540.})
            for (double Side:{-120.,0.,120.})
            {
                const FVector D=Feet+FVector(0,0,Height)+((Aim-Eye)^FVector::UpVector).GetSafeNormal()*Side-Eye;
                double Depth=D.Size();
                if (Island->TraceScenery(Eye,D.GetSafeNormal(),Depth)>=0) Clear=false;
            }
            if (!Clear) continue;
            SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
            const FVector2D Pixel=PixelFor(Origin+FVector(0,0,H*.54));
            const FLeadPick Actual=PickLead(*Island,C,Eye,PointerRay(Pixel),Screen.Y);
            if (Actual.Index!=I || Pixel.X<0 || Pixel.X>Screen.X || Pixel.Y<0 || Pixel.Y>Screen.Y) continue;
            FVector To,Pin;
            if (!FindHitch(*Island,L.Nav,I,Actual.Point,Feet,To,Pin,Path)) continue;
            Cases[Slot]={Eye,Aim,Pixel,Feet,I};
            break;
        }
    }

    // Land1 has 41 buildings plus 9 statues and 4 totem parts.
    bool OK=Parts==54 && Types.Num()==28 && Picked.Num()==Types.Num() && Hits+Enclosed==Parts && Routes==Parts;
    const int32 Food=Village->Towns[0].Food,Wood=Village->Towns[0].Wood;
    bool ReelOK=false;
    for (int32 Slot=0;Slot<Cases.Num();++Slot)
    {
        const auto& F=Cases[Slot];
        if (F.Item<0)
        {
            UE_LOG(LogTemp,Warning,TEXT("EDEN_HITCH_MISSING slot=%d"),Slot);
            OK=false;
            continue;
        }
        C.Anchor=-1;
        CalfLeash(0,true);
        SetActorLocationAndRotation(F.Eye,(F.Target-F.Eye).Rotation());
        C.Feet=F.Feet;
        C.Yaw=(F.Target-F.Feet).Rotation().Yaw;
        const double LastMark=C.OrderStamp;
        Click(F.Pixel);
        OK&=C.Holding() && C.Path.IsEmpty() && C.OrderStamp==LastMark;
        Click(F.Pixel);
        const bool Tied=C.Anchor==F.Item && C.OrderStamp==LastMark;
        OK&=Tied;
        if (!Tied) continue;
        const FVector Pin=C.Knot;
        const double Initial=C.RestLength;
        CalfLeash(2,true,true);
        OK&=C.Anchor==F.Item && C.Mode==2 && C.Knot.Equals(Pin) && C.RestLength==Initial;
        DrawLead();
        if (!ReelOK)
        {
            for (int32 J=L.Curve.Num()/2;J<L.Curve.Num()-5;J+=4)
            {
                const FVector2D P=PixelFor(L.Curve[J]);
                if (!PickLead(*Island,C,F.Eye,PointerRay(P),Screen.Y).Line) continue;
                Click(P);
                const double Short=C.RestLength;
                Sample(P,true,false);
                const FVector2D Away=PixelFor(L.DragStart+L.DragAxis*420.);
                Sample(Away,false,false);
                Sample(Away,false,true);
                ReelOK=Short<Initial && C.RestLength>Short+20. && C.Knot.Equals(Pin) && C.Input==FEdenCalf::EInput::Idle;
                UE_LOG(LogTemp,Display,TEXT("EDEN_REEL before=%.1f short=%.1f extended=%.1f ok=%d"),Initial,Short,C.RestLength,ReelOK);
                if (ReelOK) break;
            }
        }
        Click(F.Pixel);
        Click(F.Pixel);
        const bool Retaken=C.Holding();
        OK&=Retaken;
        UE_LOG(LogTemp,Display,TEXT("EDEN_HITCH_INPUT slot=%d id=%d tied=%d retaken=%d"),Slot,F.Item,Tied,Retaken);
        if (Slot==0)
        {
            Click(F.Pixel);
            Click(F.Pixel);
            OK&=C.Anchor==F.Item;
            TGuardValue<bool> Removed(Island->Items[F.Item].bUprooted,true);
            TickLead(1./60.);
            OK&=!C.Attached && C.Anchor<0;
        }
    }
    OK&=ReelOK && Village->Towns[0].Food==Food && Village->Towns[0].Wood==Wood;
    UE_LOG(LogTemp,Display,TEXT("EDEN_HITCH_TEST %s types=%d seen=%d routed=%d parts=%d hits=%d enclosed=%d paths=%d compound=%d"),
        OK ? TEXT("PASS") : TEXT("FAIL"),Types.Num(),Picked.Num(),Reached.Num(),Parts,Hits,Enclosed,Routes,Compound);
    SetActorTransform(Pose);
    Pointer=OldPointer;
    Ray=OldRay;
    DropPoint=OldDrop;
    Contact=OldContact;
    Village->Notice=Notice;
    Village->NoticeEnd=NoticeEnd;
    C=Previous;
    if (!C.Attached) { L.Curve.Reset(); L.Returning=false; }
    C.Fixtures=MoveTemp(Cases);
    return OK;
}
