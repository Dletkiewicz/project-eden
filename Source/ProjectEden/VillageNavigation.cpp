#include "VillageNavigation.h"
#include "WorshipCourt.h"
#include "CitadelModel.h"
#include "EdenIsland.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

int32 FVillageNavigation::Index(FVector Point) const
{
    const int32 X=FMath::RoundToInt((Point.X-Origin.X)/Cell);
    const int32 Y=FMath::RoundToInt((Point.Y-Origin.Y)/Cell);
    return X>=0 && X<Width && Y>=0 && Y<Height ? X+Y*Width : INDEX_NONE;
}

FVector FVillageNavigation::Center(int32 I) const
{
    return Origin+FVector((I%Width)*Cell,(I/Width)*Cell,0.);
}

float FVillageNavigation::Ground(FVector Point) const
{
    const FVector2D XY=FIslandGrid::SourceXY(Point);
    return Terrain ? Terrain->Ground(XY.X,XY.Y)*100.f : 0.f;
}

bool FVillageNavigation::Walkable(FVector Point) const
{
    const int32 I=Index(Point);
    return I!=INDEX_NONE && Cells[I]==Reachable;
}

// A dynamic obstacle can settle over a stationary animal. Only the starting
// cell can be traversed while occupied. Never step into water, a wall or
// another blocked cell. The retreat remains subject to ordinary locomotion.
bool FVillageNavigation::LeavingOccupiedCell(FVector Feet,FVector Next) const
{
    const int32 At=Index(Feet);
    return At>=0 && Cells[At]==Occupied && At==Index(Next);
}

bool FVillageNavigation::EscapeStep(FVector Feet,FVector& Result) const
{
    const int32 At=Index(Feet);
    if (At<0 || Cells[At]!=Occupied) return false;
    double Best=MAX_dbl;
    for (int32 J:{At-1,At+1,At-Width,At+Width})
    {
        if (Cells[J]!=Reachable) continue;
        const double Distance=FVector::DistSquared2D(Feet,Center(J));
        if (Distance>=Best) continue;
        Result=Center(J);
        Result.Z=Ground(Result);
        Best=Distance;
    }
    return Best<MAX_dbl;
}

void FVillageNavigation::Init(const AEdenIsland& Island,const TArray<FVector>& Centers,bool ForCalf)
{
    *this=FVillageNavigation();
    bCalf=ForCalf;
    if (Centers.IsEmpty() || Island.Grid.Heights.IsEmpty()) return;
    Terrain=&Island.Grid;
    FBox Area(Centers);
    Area=Area.ExpandBy(34000.);
    if (bCalf)
    {
        for (const auto& Item:Island.Items)
            if (Item.AnchorItem>=0 && !Item.bTree) Area+=Item.Bounds.ExpandBy(8000.);
    }
    Origin=FVector(Area.Min.X,Area.Min.Y,0.);
    Width=FMath::CeilToInt(Area.GetSize().X/Cell)+1;
    Height=FMath::CeilToInt(Area.GetSize().Y/Cell)+1;
    Cells.SetNumZeroed(Width*Height);
    Parent.SetNumUninitialized(Cells.Num());
    Cost.Init(MAX_int32,Cells.Num());
    {
        const bool HasTemple=!Island.TempleCenter.IsZero();
        TArray<float> Z;
        Z.SetNumUninitialized(Cells.Num());
        for (int32 I=0; I<Z.Num(); ++I) Z[I]=Ground(Center(I));
        // A permanently blocked rim makes neighbour offsets safe even in A*.
        for (int32 Y=1; Y<Height-1; ++Y)
        for (int32 X=1; X<Width-1; ++X)
        {
            const int32 I=Y*Width+X;
            if (Z[I]<Terrain->Sea*100.f) { Cells[I]=Water; continue; }
            if (HasTemple)
            {
                const FVector Delta=Center(I)-Island.TempleCenter;
                if (Island.Citadel ? Island.Citadel->Blocks(Delta) : WorshipGround::Blocked(Delta)) continue;
            }
            const float DX=Z[I+1]-Z[I-1], DY=Z[I+Width]-Z[I-Width];
            if (DX*DX+DY*DY<=FMath::Square(2.f*Cell*.70f)) Cells[I]=Dry;
        }
    }
    Footprints(Island,false);

    // Keep only land connected to at least one granary. Flood without movable
    // obstacles so lifting a fence can open a passage without rebuilding terrain.
    TArray<int32> Queue;
    for (const FVector& Store:Centers)
    {
        const int32 Anchor=Index(Store);
        int32 Seed=INDEX_NONE;
        double Best=FMath::Square(3000.);
        for (int32 Y=-35; Y<=35; ++Y)
        for (int32 X=-35; X<=35; ++X)
        {
            const int32 I=Anchor+X+Width*Y;
            if (Cells[I]!=Dry) continue;
            const double D=FVector::DistSquared2D(Center(I),Store);
            if (D<Best) { Best=D; Seed=I; }
        }
        if (Seed!=INDEX_NONE) { Cells[Seed]=Reachable; Queue.Add(Seed); }
    }
    for (int32 K=0; K<Queue.Num(); ++K)
    {
        const int32 I=Queue[K];
        bool bCoast=false;
        for (int32 J:{I-1,I+1,I-Width,I+Width})
        {
            if (Cells[J]==Dry) { Cells[J]=Reachable; Queue.Add(J); }
            else if (Cells[J]==Water) bCoast=true;
        }
        if (bCoast) Coast.Add(I);
    }
    Refresh(Island);
    // Fences can isolate tiny pockets right outside a house. Use the complete
    // footprint map for initial placements, including door and spawn projection.
    for (int32 I:Queue) if (Cells[I]==Reachable) Cells[I]=Dry;
    Queue.Reset();
    for (const FVector& Store:Centers)
    {
        const int32 Anchor=Index(Store);
        for (int32 Y=-24;Y<=24;++Y)
        for (int32 X=-24;X<=24;++X)
        {
            const int32 I=Anchor+X+Width*Y;
            if (Cells[I]==Dry && X*X+Y*Y<=24*24) { Cells[I]=Reachable; Queue.Add(I); }
        }
    }
    for (int32 K=0;K<Queue.Num();++K)
    {
        const int32 I=Queue[K];
        for (int32 J:{I-1,I+1,I-Width,I+Width})
            if (Cells[J]==Dry) { Cells[J]=Reachable; Queue.Add(J); }
    }
    UE_LOG(LogTemp,Display,TEXT("EDEN_NAV cell=%d width=%d height=%d connected=%d coast=%d occupied=%d"),
        Cell,Width,Height,Queue.Num(),Coast.Num(),Overlay.Num());
}

void FVillageNavigation::Refresh(const AEdenIsland& Island,const FVector* Escape)
{
    if (!Terrain) return;
    TArray<int32> Freed=MoveTemp(Overlay);
    for (const int32 I:Freed) Cells[I]=Reachable;
    Overlay.Reserve(Freed.Num());
    Footprints(Island,true,Escape);
    // Flood newly opened pockets after moving a fence. Existing routes will
    // check the overlay again at each step when a passage closes.
    for (int32 K=0;K<Freed.Num();++K)
    {
        const int32 I=Freed[K];
        if (Cells[I]!=Reachable) continue;
        for (int32 J:{I-1,I+1,I-Width,I+Width})
            if (Cells[J]==Dry) { Cells[J]=Reachable; Freed.Add(J); }
    }
}

void FVillageNavigation::Footprints(const AEdenIsland& Island,bool bMovable,const FVector* Escape)
{
    const int32 At=bCalf && bMovable && Escape ? Index(*Escape) : INDEX_NONE;
    for (const FSceneItem& Item:Island.Items)
    {
        if (Item.bLoose!=bMovable || Item.bHarvested || Item.bCarriedByCalf || !Item.Group.IsValid()) continue;
        const FString& Name=Item.ModelName;
        if (!bMovable && !Name.StartsWith(TEXT("MSH_B_")) && !Name.Contains(TEXT("PILAR")) &&
            !Name.Contains(TEXT("ROCK")) && !Name.Contains(TEXT("TOTEM"))) continue;
        if (Item.Bounds.Min.Z>Ground(Item.Bounds.GetCenter())+185.) continue;
        FTransform Pose=Item.Original;
        if (bMovable && (!Item.bTree || Item.bUprooted) &&
            !Item.Group->GetInstanceTransform(Item.Index,Pose)) continue;
        const bool bStore=!bMovable && Name.EndsWith(TEXT("STORAGE_PIT"));
        FVector P=Pose.GetLocation();
        FVector Axis=Pose.GetUnitAxis(EAxis::X).GetSafeNormal2D();
        if (Axis.IsNearlyZero()) Axis=FVector::ForwardVector;
        FVector Side(-Axis.Y,Axis.X,0.);
        double U,V;
        if (Item.bTree)
        {
            // The canopy never blocks a villager. A felled trunk has a long
            // footprint in the projected direction of its local vertical.
            const FVector Trunk=Pose.GetUnitAxis(EAxis::Z)*Item.PickExtent.Z;
            P+=Trunk;
            if (Trunk.SizeSquared2D()>1.) Axis=Trunk.GetSafeNormal2D();
            Side=FVector(-Axis.Y,Axis.X,0.);
            V=FMath::Clamp(Item.PickExtent.Z*.046,12.,52.);
            U=V+Trunk.Size2D();
        }
        else if (bStore) U=V=1320.;
        else
        {
            const FBox Mesh=Item.Group->GetStaticMesh()->GetBoundingBox();
            P=Pose.TransformPosition(Mesh.GetCenter());
            const FVector D=Mesh.GetExtent()*Pose.GetScale3D().GetAbs();
            auto Span=[&](FVector Direction) { return D|Pose.GetRotation().UnrotateVector(Direction).GetAbs(); };
            U=Span(Axis);
            V=Span(Side);
        }
        // Clearance includes the character's half-width and raster sampling.
        double Pad=bCalf ? 180. : 62.;
        if (At!=INDEX_NONE && (Item.bRock || Name.StartsWith(TEXT("MSH_O_TOY_"))))
        {
            // A released object may be closer than the normal walking clearance.
            // Leave room to step away, without opening the actual mesh footprint.
            const FVector Offset=Center(At)-P;
            const double Gap=FMath::Max(FMath::Abs(Offset|Axis)-U,FMath::Abs(Offset|Side)-V);
            // One passable cell is not enough to leave the release site.
            // Permit a full orthogonal step while always preserving the solid core.
            Pad=FMath::Clamp(Gap-Cell-1.,0.,Pad);
        }
        U+=Pad;
        V+=Pad;
        const double Radius=bStore ? 1920.+(Pad-62.) : FMath::Sqrt(U*U+V*V);
        const int32 X0=FMath::Max(1,FMath::CeilToInt((P.X-Radius-Origin.X)/Cell));
        const int32 X1=FMath::Min(Width-2,FMath::FloorToInt((P.X+Radius-Origin.X)/Cell));
        const int32 Y0=FMath::Max(1,FMath::CeilToInt((P.Y-Radius-Origin.Y)/Cell));
        const int32 Y1=FMath::Min(Height-2,FMath::FloorToInt((P.Y+Radius-Origin.Y)/Cell));
        for (int32 Y=Y0; Y<=Y1; ++Y)
        for (int32 X=X0; X<=X1; ++X)
        {
            const int32 I=Y*Width+X;
            if (Cells[I]!=(bMovable ? Reachable : Dry)) continue;
            const FVector Delta=Center(I)-P;
            const double A=FMath::Abs(Delta|Axis), B=Delta|Side;
            // Keep the outside of the circular silo accessible from every
            // direction except its projecting gatehouse on local +Y.
            if (bStore ? (A*A+B*B>U*U && !(A<373.+Pad && B>0. && B<1758.+Pad)) :
                (A>U || FMath::Abs(B)>V)) continue;
            Cells[I]=bMovable ? Occupied : Blocked;
            if (bMovable) Overlay.Add(I);
        }
    }
}

bool FVillageNavigation::Project(FVector Point,FVector& Result,float Radius) const
{
    if (Walkable(Point))
    {
        Result=Point;
        Result.Z=Ground(Point);
        return true;
    }
    if (!Terrain || Radius<=0.f) return false;
    const int32 X0=FMath::Max(1,FMath::CeilToInt((Point.X-Radius-Origin.X)/Cell));
    const int32 X1=FMath::Min(Width-2,FMath::FloorToInt((Point.X+Radius-Origin.X)/Cell));
    const int32 Y0=FMath::Max(1,FMath::CeilToInt((Point.Y-Radius-Origin.Y)/Cell));
    const int32 Y1=FMath::Min(Height-2,FMath::FloorToInt((Point.Y+Radius-Origin.Y)/Cell));
    double Best=FMath::Square(double(Radius));
    int32 Found=INDEX_NONE;
    for (int32 Y=Y0; Y<=Y1; ++Y)
    for (int32 X=X0; X<=X1; ++X)
    {
        const int32 I=Y*Width+X;
        if (Cells[I]!=Reachable) continue;
        const double D=FVector::DistSquared2D(Center(I),Point);
        if (D<=Best) { Best=D; Found=I; }
    }
    if (Found==INDEX_NONE) return false;
    Result=Center(Found);
    Result.Z=Ground(Result);
    return true;
}

bool FVillageNavigation::Shore(FVector Point,FVector& Result) const
{
    double Best=FMath::Square(10000.);
    int32 Found=INDEX_NONE;
    for (int32 I:Coast)
    {
        if (Cells[I]!=Reachable) continue;
        const double D=FVector::DistSquared2D(Center(I),Point);
        if (D<Best) { Best=D; Found=I; }
    }
    if (Found==INDEX_NONE) return false;
    Result=Center(Found);
    Result.Z=Ground(Result);
    return true;
}

// Traverse all grid cells the segment intersects, including both sides at a
// corner. This is also the shortcut test, so smoothing cannot cut a fence.
bool FVillageNavigation::Clear(FVector Start,FVector End) const
{
    int32 I=Index(Start);
    const int32 Target=Index(End);
    const int32 SX=End.X>Start.X ? 1 : -1;
    const int32 SY=End.Y>Start.Y ? Width : -Width;
    const double DX=FMath::Abs(End.X-Start.X), DY=FMath::Abs(End.Y-Start.Y);
    const FVector Offset=Center(I)-Start;
    double X=(Cell*.5+Offset.X*SX)*DY, Y=(Cell*.5+Offset.Y*(SY>0 ? 1 : -1))*DX;
    while (I!=Target)
    {
        if (I%Width==Target%Width || (I/Width!=Target/Width && X>Y))
        {
            I+=SY;
            Y+=Cell*DX;
        }
        else
        {
            if (X==Y && I/Width!=Target/Width && Cells[I+SY]!=Reachable) return false;
            I+=SX;
            X+=Cell*DY;
        }
        if (Cells[I]!=Reachable) return false;
    }
    return true;
}

bool FVillageNavigation::Route(FVector From,FVector To,TArray<FVector>& Path)
{
    Path.Reset();
    FVector Start,End;
    if (!Project(From,Start,250.f) || !Project(To,End,250.f)) return false;
    const int32 A=Index(Start), B=Index(End);
    // Direct routes must not inherit waypoints from the previous A* query.
    Reverse.Reset();
    if (!Clear(Start,End))
    {
        for (int32 I:Touched) Cost[I]=MAX_int32;
        Touched.Reset();
        Open.Reset();
        Touched.Add(A);
        Cost[A]=0;
        Open.HeapPush(FFrontier{A,0,0});
        // A single calf can cross Land1. The villagers' per-job budget
        // is not a suitable distance limit for a player-issued command.
        int32 Budget=bCalf ? Cells.Num() : 42000;
        while (!Open.IsEmpty() && Budget>0)
        {
            FFrontier Node;
            Open.HeapPop(Node,EAllowShrinking::No);
            const int32 I=Node.Index;
            if (Cost[I]!=Node.Cost) continue;
            if (I==B)
            {
                for (int32 J=B; J!=A; J=Parent[J]) Reverse.Add(J);
                break;
            }
            // A weighted heuristic can reopen the same cell thousands of times.
            // Negative cost closes a popped node until the next search.
            Cost[I]=-1;
            --Budget;
            for (int32 Y=-Width; Y<=Width; Y+=Width)
            for (int32 X=-1; X<=1; ++X)
            {
                const int32 J=I+X+Y;
                if (J==I || Cells[J]!=Reachable) continue;
                if (X && Y && (Cells[I+X]!=Reachable || Cells[I+Y]!=Reachable)) continue;
                const int32 G=Node.Cost+(X && Y ? 14 : 10);
                if (G>=Cost[J]) continue;
                if (Cost[J]==MAX_int32) Touched.Add(J);
                Cost[J]=G;
                Parent[J]=I;
                // Slightly weighted octile heuristic favours prompt decisions
                // over exact shortest paths in large open meadows.
                const int32 DX=FMath::Abs(J%Width-B%Width), DY=FMath::Abs(J/Width-B/Width);
                const int32 H=(bCalf ? 24 : 15)*FMath::Max(DX,DY)+(bCalf ? 10 : 6)*FMath::Min(DX,DY);
                Open.HeapPush(FFrontier{J,G,G+H});
            }
        }
        if (Reverse.IsEmpty()) return false;
    }
    if (Index(From)!=A) Path.Add(Start);
    // String-pull to straight walking segments. The first and last positions
    // are exact projected locations rather than rounded grid coordinates.
    FVector Anchor=Start;
    for (int32 K=Reverse.Num()-1; K>=0;)
    {
        int32 Far=K;
        while (Far>0 && Clear(Anchor,Far==1 ? End : Center(Reverse[Far-1]))) --Far;
        if (Far==0) break;
        Anchor=Center(Reverse[Far]);
        Anchor.Z=Ground(Anchor);
        Path.Add(Anchor);
        K=Far-1;
    }
    Path.Add(End);
    return true;
}
