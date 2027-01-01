#pragma once
#include "CoreMinimal.h"
#include "VillageNavigation.h"
#include "Miracles.h"

enum class EVillageLife : uint8 { Child, Adult, Elder };
enum class EVillageJob : uint8 { General, Wood, Farm, Fish, Porter, Family };
enum class EVillageTask : uint8 { Idle, Eat, Rest, Sleep, Chop, Harvest, Fish, Deliver, Home, Social, Family, Care, Wander, Pray };
inline constexpr int32 VillageTaskCount=int32(EVillageTask::Pray)+1;
enum class EVillageState : uint8 { Idle, Moving, Working, Pickup, Putdown, Held };
enum class EVillageResource : uint8 { None, Food, Wood };

// These are authored declarations. An absent value must remain distinguishable from zero.
struct FVillageBelief
{
    FString Owner,Tribe;
    TMap<FString,FString> Values,Limits;
    int32 AgoraItem=INDEX_NONE;
    FString Display(const TCHAR* Player) const;
};

enum class EBeliefEvent : uint8 { Food, Wood, Pickup, Store, Drop, Spell, Creature, Count };
struct FBeliefObservation
{
    EBeliefEvent Event=EBeliefEvent::Count;
    int32 InRange=0,Units=0;
    double RadiusMetres=0;
};

// Persistent IDs are append-only indices. Towns additionally retain their map ID.
// All spatial values in the simulation use UE world centimetres, times are seconds.
struct FVillager
{
    int32 Id=-1,Town=-1,Home=-1,Style=0;
    FString Name;
    bool bAlive=true,bFemale=false,bHeld=false;
    float Age=0,Height=1,Build=1,Hair=.5f,Skin=.5f,Phase=0;
    float Yaw=0,Speed=0,Travel=0,Reaction=0,Remaining=0;
    FVector Position=FVector::ZeroVector,Previous=FVector::ZeroVector,Goal=FVector::ZeroVector;
    EVillageLife Life=EVillageLife::Adult;
    EVillageJob Job=EVillageJob::General;
    bool bAssigned=false;
    bool bWorshipper=false,bPraying=false,bSiteMeal=false,bLeavingWorship=false;
    bool FitForPrayer() const;
    double AssignedAt=-1000.;
    EVillageTask Task=EVillageTask::Idle;
    EVillageState State=EVillageState::Idle;
    EVillageResource Cargo=EVillageResource::None;
    int32 Amount=0,Site=-1,Slot=-1,FriendId=-1;
    bool bMeal=false,bCatch=false;
    EVillageTask LastTask=EVillageTask::Idle;
    double LastFamilyTry=-60;
    float Hunger=0,Energy=1,Health=1,Happiness=1,Industry=.5f,Social=.5f,Leisure=.5f;
    int32 Mother=-1,Father=-1,Partner=-1,FamilyHome=-1;
    double NextBirth=0,Due=0,DecideAt=0,Started=0;
    TArray<FVector> Path;
    int32 Waypoint=0,Retries=0;
    float Stuck=0;
    TMap<int32,double> Avoid;
    float Scores[VillageTaskCount]={};
    FString Reason;
};

struct FVillageSite
{
    int32 Town=-1,Item=-1,Owner=-1;
    EVillageTask Task=EVillageTask::Idle;
    FVector Source=FVector::ZeroVector,Point=FVector::ZeroVector;
    int32 Yield=0,Stock=0,FullStock=0;
    int32 HandYield() const { return Stock; }
    float Growth=1;
    bool bRemoved=false;
};

struct FVillageTown
{
    FVillageBelief Belief;
    FBeliefObservation Observation;
    int32 MapId=-1,StorageItem=-1;
    FVector Store=FVector::ZeroVector,Nursery=FVector::ZeroVector;
    TArray<FVector> Docks;
    TArray<int32> Owners,Sites;
    int32 Population=0,Capacity=0,Expected=0;
    // Raw resource units. Pile appearance saturates before storage does.
    int32 Food=0,Wood=0,MaxFood=1000000000,MaxWood=1000000000,Meals=0,IncomingFood=0,IncomingWood=0;
    int32 MealFemale=90,MealMale=95,FoodDisplay=15000,WoodDisplay=25000;
    int32 MealBudget=0;
    float FoodFactor=5,WoodLow=500,WoodHigh=5000;
    float FoodNeed() const;
    float WoodNeed() const;
    int32 Meal(const FVillager& P) const { return P.bFemale ? MealFemale : MealMale; }
    int32 Appetite(const FVillager& P) const
    {
        const float Full=FMath::Clamp(1.f-P.Hunger,0.f,1.f);
        return P.Hunger<=0 ? 0 : FMath::Max(1,FMath::FloorToInt(Meal(P)*(1.f-Full*Full*Full)));
    }
    double FoodFill() const { return FMath::Min(1.,double(Food)/FoodDisplay); }
    double WoodFill() const { return FMath::Min(1.,double(Wood)/WoodDisplay); }
    // In the storage pit's local space sockets 0..4 are timber, 5 is grain.
    FVector StockTop(bool Timber,int32 Incoming=0) const
    {
        if (Timber) return FVector(-548.,0.,40.+270.*FMath::Sqrt(FMath::Min(1.,double(Wood+Incoming)/WoodDisplay)));
        return FVector(550.,0.,65.+550.*FoodFill());
    }
    int32 InitialFood=0,InitialWood=0,Consumed=0,Chopped=0,Farmed=0,Fished=0,Gifted=0;
    int32 PendingTimber=0;
    int32 CollectedWood=0,CollectedFood=0;
    // Signed store deltas from hand transfers, separate from worker deliveries.
    int32 HandFoodDelta=0,HandWoodDelta=0;
    int32 Working[VillageTaskCount]={};
    double LastBirth=-10,LastDelivery=-10;
    FVector BirthPoint=FVector::ZeroVector;
};

struct FVillageHome
{
    int32 Town=-1,Capacity=0,Residents=0,Expected=0;
    FVector Base=FVector::ZeroVector,Door=FVector::ZeroVector;
};

struct FVillageRules
{
    int32 FoodLoad=150,WoodLoad=250;
    int32 TreeWood[23]={};
    int32 Timber(const struct FSceneItem& Item) const;
    float CropSeconds=454.f,SleepSeconds=10.f,FoodWorkSpeed=.85f,WoodWorkSpeed=.75f;
    float FoodLoss=.00009f,Hungry=.5f,Starving=.75f;
    float AdultAge=13,ElderAge=60,DeathAge=100,YearSeconds=150,Gestation=95,BirthInterval=280;
};

struct FSupplyPile
{
    FVector Point;
    EVillageResource Kind;
    int32 Count;
};

struct FHandSupply
{
    EVillageResource Kind=EVillageResource::None,HoverKind=EVillageResource::None;
    int32 Amount=0,Moving=0,Field=-1,Harvest=-1,Pile=-1,TargetTown=-1,RepeatTown=-1;
    FVector Endpoint=FVector::ZeroVector,ReleasePoint=FVector::ZeroVector;
    double Elapsed=0,Duration=1;
    bool bGiving=false,bFeeding=false;
    TArray<FSupplyPile> Piles;
    static constexpr int32 Portion=1500,HandLimit=6*Portion;
    static double GrainRadius(double Units) { return FMath::Clamp(144.*FMath::Pow(Units/1000.,1./3.),30.,365.); }
    int32 AddPile(FVector Point,EVillageResource Resource,int32 Count);
    bool Busy() const { return Moving>0 || Amount>0; }
    double Progress() const { return FMath::Clamp(Elapsed/Duration,0.,1.); }
};

struct FVillageSimulation
{
    FHandSupply Supply;
    FVillageNavigation Nav;
    FVillageRules Rules;
    FVector TempleCenter=FVector::ZeroVector,WorshipCenter=FVector::ZeroVector;
    int32 TempleTown=INDEX_NONE,PrayerTarget=0,Praying=0;
    static constexpr double PrayerRadius=950.,PrayerTolerance=150.,WorshipRadius=1470.;
    int32 WorshipPercent=0,WorshipMeals=0;
    bool bPercentDuty=false;
    bool IsWorshipSite(FVector Point) const;
    bool WorshipVisible(FVector Eye,FVector Point) const;
    int32 WorshipFood() const;
    int32 WorshipHungry() const;
    int32 WorshipResting() const;
    void SetWorshipPercent(int32 Percent);
    int32 RotateWorshippers(bool TiredOnly=false);
    void RefreshWorship();
    void FillWorship(int32 Count);
    void ChangeDuty(FVillager& P,bool Enable);
    bool StartSiteMeal(FVillager& P);
    bool EatAtSite(FVillager& P);
    FTempleMagic Magic;
    bool InitTemple(const class FJsonObject& Root,AEdenIsland& Island);
    void TickPrayerPower(double Dt);
    void SelectMiracle(EMiracle Choice);
    bool CastMiracle(FVector Position,int32 Storage,struct FEdenCalf* CalfTarget=nullptr);
    int32 ApplyHealing(FVector Position,struct FEdenCalf* CalfTarget);
    void DeliverMiracleFood(FVector Position,int32 Storage,int32 Amount);
    bool PourFood(FVector Position,int32 Storage,double Seconds);
    void SetPrayerTarget(int32 Count);
    bool AssignPrayer(int32 Person,bool Enable);
    bool StartPrayer(FVillager& P);
    TArray<FVillager> People;
    TArray<FVillageTown> Towns;
    TArray<FVillageHome> Homes;
    TArray<FVillageSite> Sites;
    TMap<int32,int32> TreeSites;
    TMultiMap<FIntPoint,int32> Nearby;
    static FIntPoint Cell(FVector P) { return FIntPoint(FMath::FloorToInt(P.X/180.),FMath::FloorToInt(P.Y/180.)); }
    bool Validate(const AEdenIsland& Island) const;
    bool CheckScenarios(AEdenIsland& Island,bool Population);
    FRandomStream Random{7529};
    double Time=0,Accumulator=0,AISeconds=0,NavSeconds=0;
    int32 Steps=0,Births=0,Deaths=0,AdultsGrown=0,Failures=0,Blocked=0;
    // The hand and the calf are independent owners. A flying passenger stays
    // reserved until landing, so neither the hand nor a job can move them.
    int32 Held=-1,CalfHeld=-1,Hover=-1,StoreHover=-1;
    int32 AgoraHover=INDEX_NONE;
    double AgoraSince=0;
    double ReactionMetres[int32(EBeliefEvent::Count)]={};
    bool InitBelief(const class FJsonObject& Root,const AEdenIsland& Island);
    void FocusAgora(int32 Town);
    bool ShowBelief() const;
    void Observe(EBeliefEvent Event,FVector Origin,int32 Units=0,int32 Subject=INDEX_NONE);
    FVector DropPointPreview=FVector::ZeroVector;
    bool bDebug=false;
    FString Notice;
    double NoticeEnd=0;
    static constexpr double Step=.1;
    bool Init(AEdenIsland& Island,int32 StressCount=0);
    void Advance(AEdenIsland& Island,double Seconds,int32 HandTree=-1);
    void Move(FVillager& P);
    bool Start(FVillager& P,EVillageTask Task,FVector Goal,int32 Site=-1,bool SiteMeal=false);
    void Cancel(FVillager& P,float Delay=.3f);
    void Choose(FVillager& P);
    void Needs(FVillager& P,float Dt);
    void Arrive(FVillager& P);
    void Finish(FVillager& P);
    void Resources(AEdenIsland& Island,int32 HandTree);
    void SetTree(AEdenIsland& Island,int32 Item,bool Removed);
    int32 OfferTree(AEdenIsland& Island,int32 Item,int32 Town);
    int32 TakeCrop(int32 Site);
    int32 TakeStock(int32 Town,EVillageResource Kind,int32 Count);
    int32 PutStock(int32 Town,EVillageResource Kind,int32 Count);
    void LoseTree(int32 Item);
    int32 Dock(const FVillager& P) const;
    void Families(float Dt);
    void SeedFamilies();
    bool TryFamily(FVillager& P);
    void BreakMeeting(FVillager& P);
    void NamePerson(FVillager& P) const;
    EVillageLife Stage(float Age) const;
    void Pickup(int32 Id);
    bool Drop(FVector Position,bool Family);
    EVillageJob RoleAt(FVector Position,int32 Person) const;
    int32 TaskSiteAt(FVector Position,int32 Town) const;
    int32 StorageAt(FVector Point) const;
    void Report(const FString& Message) { Notice=Message; NoticeEnd=Time+2.6; }
    float Alpha() const { return float(Accumulator/Step); }
};
