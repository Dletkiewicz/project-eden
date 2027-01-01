#include "VillageSimulation.h"
#include "EdenIsland.h"
#include "Serialization/JsonSerializer.h"

void FVillageSimulation::NamePerson(FVillager& P) const
{
    static const TCHAR* Female[]={TEXT("Ida"),TEXT("Maja"),TEXT("Freja"),TEXT("Eira"),TEXT("Alma"),TEXT("Nora"),TEXT("Liv"),TEXT("Tora"),TEXT("Astrid"),TEXT("Inga"),TEXT("Una"),TEXT("Runa"),TEXT("Vera"),TEXT("Ylva"),TEXT("Lena"),TEXT("Kaja")};
    static const TCHAR* Male[]={TEXT("Ivar"),TEXT("Arne"),TEXT("Sten"),TEXT("Milan"),TEXT("Rolf"),TEXT("Otto"),TEXT("Erik"),TEXT("Einar"),TEXT("Tage"),TEXT("Asger"),TEXT("Viggo"),TEXT("Rune"),TEXT("Leif"),TEXT("Axel"),TEXT("Sven"),TEXT("Oskar")};
    static const TCHAR* Family[]={TEXT("Lind"),TEXT("Berg"),TEXT("Strand"),TEXT("Falk"),TEXT("Dahl"),TEXT("Moen"),TEXT("Holm"),TEXT("Sol"),TEXT("Lund"),TEXT("Asp"),TEXT("Ravn"),TEXT("Fjord"),TEXT("Nes")};
    P.Name=FString(P.bFemale ? Female[P.Id%16] : Male[P.Id%16])+TEXT(" ")+Family[P.Home%13];
}

bool FVillageSimulation::Init(AEdenIsland& Island,int32 StressCount)
{
    FString Text;
    TSharedPtr<FJsonObject> Root;
    if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Local/Village.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root || Root->GetIntegerField(TEXT("version"))!=1)
        return false;
    if (!Root->HasTypedField<EJson::Object>(TEXT("villageRules"))) return false;
    const auto& Data=*Root->GetObjectField(TEXT("villageRules"));
    Rules.AdultAge=Data.GetIntegerField(TEXT("adultAge"));
    Rules.ElderAge=Data.GetIntegerField(TEXT("elderAge"));
    Rules.DeathAge=Data.GetIntegerField(TEXT("deathAge"));
    Rules.YearSeconds=1500*Step;
    Rules.SleepSeconds=Data.GetIntegerField(TEXT("sleepTurns"))*Step;
    Rules.FoodLoad=Data.GetIntegerField(TEXT("foodLoad"));
    Rules.WoodLoad=Data.GetIntegerField(TEXT("woodLoad"));
    Rules.FoodLoss=Data.GetNumberField(TEXT("foodLoss"));
    Rules.Hungry=Data.GetNumberField(TEXT("hungry"));
    Rules.Starving=Data.GetNumberField(TEXT("starving"));
    Rules.FoodWorkSpeed=Data.GetNumberField(TEXT("foodWorkSpeed"));
    Rules.WoodWorkSpeed=Data.GetNumberField(TEXT("woodWorkSpeed"));
    Rules.CropSeconds=Data.GetIntegerField(TEXT("cropTurns"))*Step;
    const int32 FieldStock=Data.GetIntegerField(TEXT("fieldStock"));
    const float WoodBuildings=Data.GetNumberField(TEXT("woodBuildings"));
    const auto& Timber=Data.GetArrayField(TEXT("treeWood"));
    if (Timber.Num()!=int32(UE_ARRAY_COUNT(Rules.TreeWood)) || Rules.WoodLoad<=0 || Rules.FoodLoad<=0 ||
        Rules.CropSeconds<=0 || FieldStock<=0 || Rules.Hungry>=Rules.Starving || WoodBuildings<=0) return false;
    for (int32 I=0;I<Timber.Num();++I) Rules.TreeWood[I]=int32(Timber[I]->AsNumber());
    auto Point=[&](const FJsonObject& Row,bool Door=false)
    {
        const double X=Row.GetNumberField(Door ? TEXT("doorX") : TEXT("x"));
        const double Y=Row.GetNumberField(Door ? TEXT("doorY") : TEXT("y"));
        return FIslandGrid::World(X,Y,Island.Grid.Ground(X,Y));
    };
    TArray<FVector> Centers;
    for (const auto& Value:Root->GetArrayField(TEXT("towns")))
    {
        const auto& Row=*Value->AsObject();
        auto& T=Towns.AddDefaulted_GetRef();
        T.MapId=Row.GetIntegerField(TEXT("id"));
        T.InitialFood=T.Food=Row.GetIntegerField(TEXT("food"));
        T.InitialWood=T.Wood=Row.GetIntegerField(TEXT("wood"));
        T.FoodDisplay=Data.GetIntegerField(TEXT("foodDisplay"));
        T.WoodDisplay=Data.GetIntegerField(TEXT("woodDisplay"));
        T.MealFemale=Row.GetIntegerField(TEXT("mealFemale"));
        T.MealMale=Row.GetIntegerField(TEXT("mealMale"));
        T.FoodFactor=Data.GetNumberField(TEXT("foodFactor"));
        const float BuildingScale=FMath::Max(1.f,Row.GetIntegerField(TEXT("buildings"))/WoodBuildings);
        T.WoodLow=Data.GetNumberField(TEXT("woodLow"))*BuildingScale;
        T.WoodHigh=Data.GetNumberField(TEXT("woodHigh"))*BuildingScale;
        if (T.FoodDisplay<=0 || T.WoodDisplay<=0 || T.MealFemale<=0 || T.MealMale<=0 ||
            T.FoodFactor<=0 || T.WoodLow<=0 || T.WoodHigh<T.WoodLow ||
            T.Food<0 || T.Wood<0 || T.Food>T.MaxFood || T.Wood>T.MaxWood) return false;
        T.Store=T.Nursery=Point(Row);
        Centers.Add(T.Store);
        T.StorageItem=Island.Items.IndexOfByPredicate([&](const FSceneItem& Item)
        {
            return Item.ModelName.Contains(TEXT("STORAGE_PIT")) && FVector::Dist2D(T.Store,Item.Original.GetLocation())<5;
        });
        if (T.StorageItem<0) return false;
    }
    if (!Centers.Num() || !InitBelief(*Root,Island) || !InitTemple(*Root,Island)) return false;
    Nav.Init(Island,Centers);
    for (auto& T:Towns)
    {
        for (int32 I=0;I<32;++I)
        {
            const FVector Offset=FRotator(0,I*11.25,0).Vector()*1550;
            FVector DockPoint;
            if (Nav.Project(T.Store+Offset,DockPoint,480) &&
                !T.Docks.ContainsByPredicate([&](FVector D){return FVector::Dist2D(D,DockPoint)<120;}))
                T.Docks.Add(DockPoint);
        }
        if (T.Docks.IsEmpty()) return false;
        T.Owners.Init(-1,T.Docks.Num());
    }
    auto TownIndex=[&](const FJsonObject& Row)
    {
        const int32 Id=Row.GetIntegerField(TEXT("town"));
        return Towns.IndexOfByPredicate([&](const FVillageTown& T){return T.MapId==Id;});
    };
    for (const auto& Value:Root->GetArrayField(TEXT("homes")))
    {
        const auto& Row=*Value->AsObject();
        auto& H=Homes.AddDefaulted_GetRef();
        H.Town=TownIndex(Row);
        H.Base=Point(Row);
        H.Capacity=Row.GetIntegerField(TEXT("capacity"));
        if (H.Town<0 || !Nav.Project(Point(Row,true),H.Door,3000)) return false;
        Towns[H.Town].Capacity+=H.Capacity;
    }
    for (const auto& Value:Root->GetArrayField(TEXT("nurseries")))
    {
        const auto& Row=*Value->AsObject();
        const int32 Town=TownIndex(Row);
        if (Town<0 || !Nav.Project(Point(Row),Towns[Town].Nursery,3000)) return false;
    }
    for (bool Fish:{false,true})
    for (const auto& Value:Root->GetArrayField(Fish ? TEXT("fish") : TEXT("fields")))
    {
        const auto& Row=*Value->AsObject();
        FVillageSite Site;
        Site.Source=Point(Row);
        Site.Town=TownIndex(Row);
        if (Site.Town<0) return false;
        Site.Task=Fish ? EVillageTask::Fish : EVillageTask::Harvest;
        Site.FullStock=Site.Stock=Fish ? Rules.FoodLoad : FieldStock;
        Site.Yield=FMath::Min(Rules.FoodLoad,Site.Stock);
        if (!(Fish ? Nav.Shore(Site.Source,Site.Point) : Nav.Project(Site.Source,Site.Point,540)))
        {
            UE_LOG(LogTemp,Warning,TEXT("EDEN_SITE unavailable fish=%d town=%d"),Fish,Site.Town);
            continue;
        }
        if (Fish)
        {
            double Low=MAX_dbl;
            for (int32 I=0;I<16;++I)
            {
                const FVector Probe=Site.Point+FRotator(0,I*22.5,0).Vector()*430;
                const double Z=Nav.Ground(Probe);
                if (Z<Low) { Low=Z; Site.Source=Probe; }
            }
        }
        Towns[Site.Town].Sites.Add(Sites.Add(Site));
    }
    for (int32 I=0;I<Island.Items.Num();++I)
    {
        const auto& Item=Island.Items[I];
        if (!Item.bTree || Item.PickExtent.Z<210) continue;
        FVillageSite Site;
        Site.Task=EVillageTask::Chop;
        Site.Item=I;
        Site.Source=Item.Original.GetLocation();
        Site.FullStock=Site.Stock=Rules.Timber(Item);
        if (Site.Stock<=0) continue;
        Site.Yield=FMath::Min(Rules.WoodLoad,Site.Stock);
        double Best=29000;
        for (int32 K=0;K<Towns.Num();++K)
        {
            const double D=FVector::Dist2D(Towns[K].Store,Site.Source);
            if (D<Best) { Best=D; Site.Town=K; }
        }
        if (Site.Town<0 || !Nav.Project(Site.Source+(Towns[Site.Town].Store-Site.Source).GetSafeNormal2D()*95,Site.Point,165)) continue;
        const int32 Index=Sites.Add(Site);
        Towns[Site.Town].Sites.Add(Index);
        TreeSites.Add(I,Index);
    }
    const auto& Records=Root->GetArrayField(TEXT("people"));
    if (Records.IsEmpty()) return false;
    const int32 Count=StressCount>0 ? StressCount : Records.Num();
    for (int32 I=0;I<Count;++I)
    {
        const auto& Row=*Records[I%Records.Num()]->AsObject();
        auto& P=People.AddDefaulted_GetRef();
        P.Id=I;
        P.Town=TownIndex(Row);
        P.Home=Row.GetIntegerField(TEXT("home"));
        if (P.Town<0 || !Homes.IsValidIndex(P.Home) || Homes[P.Home].Town!=P.Town) return false;
        auto& T=Towns[P.Town];
        auto& H=Homes[P.Home];
        ++T.Population;
        if (++H.Residents>H.Capacity)
        {
            if (!StressCount) return false;
            ++H.Capacity; ++T.Capacity;
        }
        P.Age=Row.GetNumberField(TEXT("age"));
        if (P.Age>=Rules.AdultAge) P.Age=FMath::Max(18.f,P.Age);
        P.bFemale=Row.GetBoolField(TEXT("female"));
        T.MealBudget+=T.Meal(P);
        P.Life=Stage(P.Age);
        P.Job=EVillageJob(Row.GetIntegerField(TEXT("job")));
        P.Style=Random.RandRange(0,100000);
        P.Phase=Random.FRand();
        P.Skin=Random.FRandRange(.05f,.75f)+P.Town*.19f;
        P.Hair=Random.FRand();
        P.Height=Random.FRandRange(.95f,1.05f);
        P.Build=Random.FRandRange(.89f,1.15f);
        P.Social=Random.FRand();
        P.Industry=Random.FRand();
        P.Leisure=Random.FRand();
        P.Hunger=FMath::Max(0.f,Rules.Hungry-Random.FRandRange(0.f,.6f));
        P.Energy=Random.FRandRange(.66f,1.f);
        P.Yaw=Random.FRand()*360;
        P.DecideAt=.1+P.Phase*2;
        NamePerson(P);
        P.Position=H.Door;
        // Spread identical script spawns over the adjacent walkable cells.
        for (int32 J=0;J<18;++J)
        {
            const FVector Delta=FRotator(0,P.Yaw+J*137.5,0).Vector()*J*64;
            if (Nav.Project(Point(Row)+Delta,P.Position,2400) && !People.ContainsByPredicate([&](const FVillager& Other){
                return Other.Id!=I && FVector::DistSquared2D(P.Position,Other.Position)<6400;
            })) break;
        }
        P.Previous=P.Goal=P.Position;
    }
    SeedFamilies();
    for (const auto& T:Towns)
        UE_LOG(LogTemp,Display,TEXT("EDEN_TOWN id=%d people=%d beds=%d docks=%d sites=%d food=%d wood=%d"),
            T.MapId,T.Population,T.Capacity,T.Docks.Num(),T.Sites.Num(),T.Food,T.Wood);
    return true;
}

void FVillageSimulation::Advance(AEdenIsland& Island,double Seconds,int32 HandTree)
{
    Accumulator+=Seconds;
    while (Accumulator+1.e-8>=Step)
    {
        Accumulator-=Step;
        Time=++Steps*Step;
        if (Steps%10==0)
        {
            const double Begin=FPlatformTime::Seconds();
            Nav.Refresh(Island);
            NavSeconds+=FPlatformTime::Seconds()-Begin;
            Families(1);
            RefreshWorship();
        }
        Resources(Island,HandTree);
        Nearby.Reset();
        for (const auto& P:People)
            if (P.bAlive && !P.bHeld) Nearby.Add(Cell(P.Position),P.Id);
        for (auto& P:People)
        {
            if (!P.bAlive || P.bHeld) continue;
            P.Previous=P.Position;
            P.Reaction=FMath::Max(0.f,P.Reaction-.1f);
            if ((Steps+P.Id)%3==0) Needs(P,.3f);
            if (P.State==EVillageState::Idle && P.DecideAt<=Time)
            {
                const double Begin=FPlatformTime::Seconds(),Before=NavSeconds;
                Choose(P);
                AISeconds+=FPlatformTime::Seconds()-Begin-(NavSeconds-Before);
            }
            if (P.State==EVillageState::Moving) Move(P);
            else if (!P.bPraying && P.State!=EVillageState::Idle && (P.Remaining-=.1f)<=0)
            {
                const int32 Site=P.Site;
                Finish(P);
                if (Site>=0 && Sites[Site].Item>=0 && Sites[Site].Growth==0)
                    SetTree(Island,Sites[Site].Item,true);
            }
        }
        TickPrayerPower(Step);
    }
}
