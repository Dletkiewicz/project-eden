#include "EdenMenu.h"
#include "EdenCamera.h"
#include "ProceduralMeshComponent.h"
#include "TempleArt.h"
#include "CitadelModel.h"
#include "EdenIsland.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

namespace VillageHUD
{
const FLinearColor Ink(.007f,.028f,.036f,.9f),Gold(.98f,.69f,.28f),Ivory(1.f,.947f,.8f),
    Muted(.61f,.77f,.7f),Amber(1.f,.29f,.08f);

const TCHAR* JobName(EVillageJob Role,bool Female)
{
    static const TCHAR* Male[]={TEXT("Mieszkaniec"),TEXT("Drwal"),TEXT("Rolnik"),TEXT("Rybak"),TEXT("Tragarz"),TEXT("Rozpłodnik")};
    static const TCHAR* Women[]={TEXT("Mieszkanka"),TEXT("Drwalka"),TEXT("Rolniczka"),TEXT("Rybaczka"),TEXT("Tragarka"),TEXT("Rozpłodniczka")};
    return (Female ? Women : Male)[int32(Role)];
}

const TCHAR* Job(const FVillager& P)
{
    return P.Life==EVillageLife::Child ? TEXT("Dziecko") : JobName(P.Job,P.bFemale);
}

const TCHAR* Action(const FVillager& P)
{
    switch (P.State)
    {
    case EVillageState::Held: return TEXT("W dłoni");
    case EVillageState::Pickup: return TEXT("Podnosi ładunek");
    case EVillageState::Putdown: return TEXT("Rozładowuje zapasy");
    default: break;
    }
    if (P.Task==EVillageTask::Deliver)
        return P.Cargo==EVillageResource::Wood ? TEXT("Niesie drewno") : TEXT("Niesie żywność");
    static const TCHAR* Walking[]={TEXT("Idzie"),TEXT("Idzie po posiłek"),TEXT("Szuka miejsca na odpoczynek"),
        TEXT("Wraca na noc"),TEXT("Idzie po drewno"),TEXT("Idzie na pole"),TEXT("Idzie nad wodę"),
        TEXT("Idzie do spichlerza"),TEXT("Wraca do domu"),TEXT("Idzie na spotkanie"),
        TEXT("Idzie do partnera"),TEXT("Idzie do dziecka"),TEXT("Spaceruje"),TEXT("Idzie do świątyni")};
    static const TCHAR* Working[]={TEXT("Rozgląda się"),TEXT("Je posiłek"),TEXT("Odpoczywa"),TEXT("Śpi"),
        TEXT("Ścina drzewo"),TEXT("Zbiera plony"),TEXT("Łowi ryby"),TEXT("Dostarcza zapasy"),
        TEXT("Jest w domu"),TEXT("Rozmawia"),TEXT("Zakłada rodzinę"),TEXT("Opiekuje się dzieckiem"),TEXT("Rozgląda się"),TEXT("Modli się")};
    return (P.State==EVillageState::Moving ? Walking : Working)[int32(P.Task)];
}

const TCHAR* Need(const FVillager& P)
{
    const float Highest=FMath::Max(FMath::Max(P.Hunger,1-P.Energy),FMath::Max(1-P.Health,1-P.Happiness));
    if (Highest<.42f) return TEXT("Wszystko w porządku");
    if (Highest==P.Hunger) return TEXT("Potrzebuje posiłku");
    if (Highest==1-P.Health) return TEXT("Potrzebuje opieki");
    if (Highest==1-P.Happiness) return TEXT("Potrzebuje towarzystwa");
    return P.Energy<.2f ? TEXT("Potrzebuje snu") : TEXT("Potrzebuje odpoczynku");
}

struct FShortages
{
    float Values[4];
    explicit FShortages(const FVillageTown& T)
    {
        const float Beds=FMath::Max(1,T.Capacity),People=T.Population+T.Expected;
        Values[0]=T.FoodNeed();
        Values[1]=T.WoodNeed();
        Values[2]=1.f-(Beds-People)/(.15f*Beds);
        Values[3]=1.f-People/(.65f*Beds);
        for (auto& V:Values) V=FMath::Clamp(V,0.f,1.f);
    }
    const TCHAR* MostUrgent() const
    {
        static const TCHAR* Hints[]={TEXT("Brakuje żywności"),TEXT("Brakuje drewna"),TEXT("Mało miejsc w domach"),TEXT("Osada potrzebuje rodzin")};
        int32 Best=0;
        for (int32 I=1;I<4;++I) if (Values[I]>Values[Best]) Best=I;
        return Values[Best]>.03f ? Hints[Best] : TEXT("Potrzeby osady zaspokojone");
    }
};

struct FLabel : FCanvasTextItem
{
    using FCanvasTextItem::FCanvasTextItem;
    void Fit(float Width)
    {
        const double Pixels=GetTextSize(1.f).X;
        if (Pixels>Width) Scale=FVector2D(Width/Pixels);
    }
};

struct FOverlay
{
    AHUD& Hud;
    UCanvas& Surface;
    float Scale;

    void Text(float X,float Y,const FString& Title,FLinearColor Color,int32 Size=13,bool Bold=false,float Width=0) const
    {
        FLabel Item(FVector2D(X*Scale,Y*Scale),FText::FromString(Title),GEngine->GetLargeFont(),Color);
        Item.SlateFontInfo=FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",FMath::Max(8,FMath::RoundToInt(Size*Scale)));
        if (Width>0) Item.Fit(Width*Scale);
        Surface.DrawItem(Item);
    }

    void Box(float X,float Y,float W,float H,FLinearColor Color=Ink) const
    {
        Hud.DrawRect(Color,X*Scale,Y*Scale,W*Scale,H*Scale);
    }

    void Segment(float X,float Y,float U,float V,FLinearColor Color,float Size=1.8f) const
    {
        Hud.DrawLine(X*Scale,Y*Scale,U*Scale,V*Scale,Color,Size*Scale);
    }

    void Lesson(const FEdenCalf& Pet,APlayerController& Viewer,FVector Eye,FRotator View,float W,float H) const
    {
        const auto& L=Pet.Lessons;
        const double Age=Pet.Time-L.FlashAt;
        if (L.Flash==EMiracle::None || Age<0. || Age>=3.) return;
        const bool Food=L.Flash==EMiracle::Food;
        const int32 Percent=Food ? L.Food.Percent() : L.Heal.Percent();
        const bool Known=Percent==100;
        const float Fade=FMath::SmoothStep(0.,.09,Age)*(1.-FMath::SmoothStep(2.28,3.,Age));
        const FLinearColor Light(1.f,.8f,.14f,Fade),Paper=Ivory.CopyWithNewOpacity(Fade);
        const FLinearColor Tint=Known ? FLinearColor(.35f,1.f,.64f,Fade) : Light;
        // Keep the momentary confirmation visible even if the player pans
        // away or zooms in on the target while the creature is watching.
        const FVector Head=Pet.Feet+FVector(0,0,550.*Pet.Scale);
        FVector2D At;
        if (Viewer.ProjectWorldLocationToScreen(Head,At,true)) At/=Scale;
        else At=FVector2D(View.UnrotateVector(Head-Eye).Y>0 ? W : 0.f,H*.5f);
        const float X=FMath::Clamp(float(At.X),102.f,W-102.f);
        const float Rise=12.f*FMath::SmoothStep(0.,.32,Age)+3.f*Age;
        const float Y=FMath::Clamp(float(At.Y)-35.f-Rise,40.f,H-(X>W-305.f ? 220.f : 151.f));
        auto Disc=[&](float U,float V,float R,FLinearColor Color)
        {
            FCanvasNGonItem D(FVector2D(U,V)*Scale,FVector2D(R*Scale),24,Color);
            D.BlendMode=SE_BLEND_Translucent;
            Surface.DrawItem(D);
        };
        const FLinearColor Back=Ink.CopyWithNewOpacity(.88f*Fade);
        Box(X-88,Y-19,176,38,Back);
        if (Known) Box(X-88,Y-19,3,38,Tint);
        Text(X-44,Y-11,Food ? TEXT("Jedzenie") : TEXT("Leczenie"),Paper,14,true,76);
        Text(X+36,Y-11,FString::Printf(TEXT("%d%%"),Percent),Tint,14,true,48);
        Box(X-44,Y+13,122,2,Muted.CopyWithNewOpacity(.32f*Fade));
        Box(X-44,Y+13,1.22f*Percent,2,Tint);
        // A warm glass bulb with a glint, metal base and a short burst of light.
        const float U=X-66,V=Y-4;
        const float Pulse=FMath::Sin(UE_DOUBLE_PI*Age*1.35)*.5+.5;
        Disc(U,V,14.f+Pulse*2.f,Light.CopyWithNewOpacity(.12f*Fade));
        Disc(U,V,9.5f,Gold.CopyWithNewOpacity(Fade));
        Disc(U,V-1,8.5f,Light);
        Disc(U-3,V-4,2.7f,Paper);
        Box(U-5,V+5,10,5,Light);
        Box(U-5,V+11,10,2,Paper);
        Box(U-3,V+14,6,2,Tint);
        for (int32 I=-2;I<=2;++I)
        {
            const FVector2D Offset=FVector2D(0,-14.-2.*Pulse).GetRotated(I*42.);
            Disc(U+Offset.X,V+Offset.Y,1.25f+Pulse*.55f,Known ? Tint : Light);
        }
    }

    void CastLight(const FEdenCalf& Pet,APlayerController& Viewer,const FCitadelModel& Shrine,FVector Eye) const
    {
        const auto& L=Pet.Lessons;
        const bool Preparing=L.Casting!=EMiracle::None;
        const EMiracle Kind=Preparing ? L.Casting : L.LastCast;
        const double Age=Pet.Time-(Preparing ? L.CastStart : L.CastAt);
        const FVector Origin=Preparing ? L.CastHand : L.ReleaseHand;
        if (Kind==EMiracle::None || Age<0. || (!Preparing && Age>.46) || Origin.IsNearlyZero()) return;
        const double Range=FVector::Distance(Origin,Eye);
        if (Range>29000.) return;
        const bool Food=Kind==EMiracle::Food;
        const FLinearColor Hue=Food ? FLinearColor(1.f,.63f,.12f) : FLinearColor(.45f,1.f,.86f);
        const double Size=FMath::Clamp(152000./FMath::Max(1.,Range),14.,62.)*Scale;
        auto Sprite=[&](FVector2D At,double Diameter,int32 Cell,float Alpha)
        {
            Hud.DrawTexture(Shrine.SpriteSheet.Get(),At.X-Diameter*.5,At.Y-Diameter*.5,Diameter,Diameter,
                (Cell%8*32+.5)/256.,(Cell/8*32+.5)/256.,31./256.,31./256.,
                // The glints have white RGB right up to the corners. The
                // silhouette and falloff are carried only by the alpha plane.
                Hue.CopyWithNewOpacity(Alpha),BLEND_Translucent);
        };
        if (Preparing)
        {
            FVector2D Hand;
            if (!Viewer.ProjectWorldLocationToScreen(Origin,Hand,true)) return;
            const double Charge=FMath::SmoothStep(0.,L.Windup,Age);
            Sprite(Hand,Size*(.65+Charge),Food ? 59 : 63,.78*Charge);
            for (int32 I=0;I<5;++I)
            {
                const FVector2D Orbit=FVector2D(Size*(1.-.84*Charge),0).GetRotated(I*72.+Age*228.);
                Sprite(Hand+Orbit,Size*.61,48+(I+int32(Age*Shrine.Fx.SparkFPS))%8,.75*Charge);
            }
        }
        else
        {
            // The cast starts at the last wrist pose. Reproject its short
            // trail every frame so it stays in place if the camera turns.
            const double Arc=FMath::Min(350.,FVector::Distance(Origin,L.Target)*.21);
            for (int32 I=22;I>=0;--I)
            {
                const double U=(Age-.006*I)/.32;
                if (U<0. || U>1.) continue;
                const FVector P=FMath::Lerp(Origin,L.Target,U)+FVector(0,0,4.*Arc*U*(1.-U));
                FVector2D At;
                if (!Viewer.ProjectWorldLocationToScreen(P,At,true)) continue;
                const double Strength=(1.-I/23.)*(1.-FMath::SmoothStep(.84,1.,U));
                Sprite(At,Size*(.28+Strength),Food ? 59 : 63,I==0 ? .98*Strength : .42*Strength);
                if (I%4==0)
                {
                    At.Y+=I*Scale*.7*FMath::Sin(2.4*I+9.*Age);
                    Sprite(At,Size*(.33+.36*Strength),48+(I/4+int32(Age*Shrine.Fx.SparkFPS))%8,.88*Strength);
                }
            }
        }
    }

    void GestureHint(UTexture2D* Brush,int32 Shape,const TCHAR* Caption,float X,float Y,double Age) const
    {
        const auto& P=FEdenCalf::Symbol(Shape);
        const FVector2D At(X,Y);
        const double Trace=FMath::Min(1.,FMath::Frac(Age/2.5)*1.48)*(P.Num()-1);
        auto Dab=[&](FVector2D Pos,double Radius,FLinearColor Color)
        {
            Hud.DrawTexture(Brush,(Pos.X-Radius)*Scale,(Pos.Y-Radius)*Scale,2.*Radius*Scale,2.*Radius*Scale,
                0,0,1,1,Color,BLEND_Translucent);
        };
        // Use the same soft brush as the successful gesture. A moving ember
        // shows which direction to follow, without tracing the live input.
        for (int32 Layer=0;Layer<2;++Layer)
        {
            double Next=0.;
            for (int32 J=1;J<P.Num();++J)
            {
                const auto A=At+P[J-1]*42.,D=(P[J]-P[J-1])*42.;
                const double Length=D.Size();
                for (;Next<Length;Next+=1.35)
                    Dab(A+D*(Next/Length),Layer ? 3.2 : 5.4,Layer ?
                        FLinearColor(1.f,.024f,.008f,.88f) : FLinearColor(.07f,.002f,.002f,.62f));
                Next-=Length;
            }
        }
        if (Trace<P.Num()-1)
        {
            const int32 J=int32(Trace);
            const auto Tip=At+FMath::Lerp(P[J],P[J+1],Trace-J)*42.;
            Dab(Tip,8.,FLinearColor(1.f,.4f,.03f,.64f));
            Dab(Tip,4.6,Ivory);
        }
        FLabel Label(FVector2D((X+21)*Scale,(Y+47)*Scale),FText::FromString(Caption),GEngine->GetLargeFont(),Ivory);
        Label.SlateFontInfo=FCoreStyle::GetDefaultFontStyle("Bold",FMath::RoundToInt(12*Scale));
        Label.bCentreX=true;
        Label.EnableShadow(Ink,FVector2D(1.,1.));
        Surface.DrawItem(Label);
    }

    void Temple(const FVillageSimulation& Sim,float W,FVector2D Cursor) const
    {
        const auto& M=Sim.Magic;
        if (M.Collapsed) return;
        const float X=W-TemplePanel::Width-TemplePanel::Margin,Y=TemplePanel::Top;
        const auto Hot=TemplePanel::Hit(Cursor,W,M.Collapsed);
        const FLinearColor Mint(.34f,1.f,.72f),Dim(.045f,.095f,.099f,.96f);
        const double Goal=M.Cost()>0. ? M.Cost() : M.Capacity(Sim.Praying);
        const double Shown=M.OpenHorn() ? M.Reserved() : M.Mana;
        Box(X,Y,284,167);
        Box(X,Y,284,2,Gold);
        Text(X+12,Y+9,TEXT("T   Świątynia"),Hot==TemplePanel::Focus ? Ivory : Gold,13,true);
        Text(X+140,Y+10,FString::Printf(TEXT("%.0f / %.0f"),FMath::FloorToDouble(Shown),Goal),Ivory,12,true,102);
        Text(X+258,Y+9,M.Collapsed ? TEXT("+") : TEXT("−"),Hot==TemplePanel::Fold ? Ivory : Gold,14,true);
        Text(X+12,Y+44,FString::Printf(TEXT("Modli się   %d z %d"),Sim.Praying,Sim.PrayerTarget),Ivory,14,true,169);
        for (int32 I=0;I<2;++I)
        {
            const float U=X+189+I*44;
            const bool On=Hot==(I ? TemplePanel::More : TemplePanel::Less);
            Box(U,Y+38,39,32,On ? Gold : Dim);
            Text(U+6,Y+45,I ? TEXT("X +") : TEXT("Z −"),On ? Ink : Gold,12,true);
        }
        Box(X+12,Y+79,260,5,Dim);
        Box(X+12,Y+79,260*FMath::Min(1.,Shown/Goal),5,M.Aiming() ? Mint : Gold);
        for (int32 I=0;I<2;++I)
        {
            const bool Food=I==1;
            const bool Chosen=M.Selected==(Food ? EMiracle::Food : EMiracle::Heal);
            const bool On=Hot==(Food ? TemplePanel::Food : TemplePanel::Heal);
            const float U=X+12+I*133,V=Y+92;
            const auto Shade=Food ? Gold : Mint;
            Box(U,V,127,44,Chosen || On ? Shade.CopyWithNewOpacity(.24f) : Dim);
            if (Chosen) Box(U,V+42,127,2,Shade);
            if (Food)
            {
                Segment(U+16,V+11,U+16,V+33,Shade);
                for (int32 K=0;K<3;++K)
                    for (int32 D : {-1,1}) Segment(U+16+6*D,V+11+5*K,U+16,V+16+5*K,Shade);
            }
            else
            {
                Box(U+7,V+20,18,4,Shade);
                Box(U+14,V+13,4,18,Shade);
            }
            Text(U+32,V+3,Food ? TEXT("G  Jedzenie") : TEXT("H  Leczenie"),Ivory,12,true,91);
            Text(U+32,V+22,FString::Printf(TEXT("%.0f"),Food ? M.FoodCost : M.HealCost),Shade,11,true);
        }
        const TCHAR* Help=M.Pouring() ? TEXT("Trwa zrzut zboża") :
            M.Aiming() ? (M.Selected==EMiracle::Food ? TEXT("Trzymaj PPM, aby sypać  ·  Esc") :
                TEXT("PPM na rannym celu  ·  Esc anuluje")) :
            !Sim.PrayerTarget ? TEXT("X  Przydziel dorosłego do modlitwy") :
            !Sim.Praying ? TEXT("Wierni w drodze lub na odpoczynku") :
            M.Selected!=EMiracle::None ? TEXT("Trwa ładowanie  ·  Esc anuluje") : TEXT("Wybierz cud, aby ładować go szybciej");
        Text(X+12,Y+142,Help,M.Aiming() ? Mint : Muted,11,false,260);
    }

    // The four signs share the same baseline. Its filled length indicates urgency.
    void Signs(float X,float Y,const FShortages& Shortages) const
    {
        int32 Count=0;
        for (float V:Shortages.Values) if (V>.03f) ++Count;
        if (!Count) return;
        X-=Count*16;
        Box(X,Y,Count*32,33,Ink.CopyWithNewOpacity(.81f));
        for (int32 I=0;I<4;++I)
        {
            const float V=Shortages.Values[I];
            if (V<=.03f) continue;
            const FLinearColor Color=FMath::Lerp(Gold,Amber,V*V);
            auto Stroke=[&](float A,float B,float C,float D){Segment(X+A,Y+B,X+C,Y+D,Color);};
            if (I==0)
            {
                Stroke(16,5,16,24);
                for (int32 K=0;K<3;++K)
                {
                    Stroke(10,6+5*K,16,11+5*K);
                    Stroke(22,6+5*K,16,11+5*K);
                }
            }
            else if (I==1)
            {
                Stroke(16,4,8,14); Stroke(16,4,24,14);
                Stroke(8,14,12,14); Stroke(20,14,24,14);
                Stroke(12,14,7,20); Stroke(20,14,25,20);
                Stroke(7,20,25,20); Stroke(16,20,16,25);
            }
            else if (I==2)
            {
                Stroke(6,14,16,5); Stroke(16,5,26,14);
                Stroke(9,12,9,23); Stroke(23,12,23,23);
                Stroke(9,23,23,23); Stroke(16,23,16,17);
            }
            else
            {
                Stroke(8,10,12,6); Stroke(12,6,16,10); Stroke(16,10,12,14); Stroke(12,14,8,10);
                Stroke(5,23,7,17); Stroke(7,17,17,17); Stroke(17,17,19,23);
                Stroke(19,12,27,12); Stroke(23,8,23,16);
            }
            Box(X+4,Y+28,24,2,Muted.CopyWithNewOpacity(.25f));
            Box(X+4,Y+28,24*V,2,Color);
            X+=32;
        }
    }

    void Debug(const FVillageSimulation& Sim,const FVillager* Person,double CpuMs) const
    {
        int32 Life[3]={},Jobs[6]={};
        for (const auto& P:Sim.People)
        {
            if (!P.bAlive) continue;
            ++Life[int32(P.Life)];
            if (P.Life!=EVillageLife::Child) ++Jobs[int32(P.Job)];
        }
        const float Height=4*23+Sim.Towns.Num()*115+23*3+(Person ? 23*11 : 0);
        Box(18,18,448,Height+22);
        Box(18,18,3,Height+22,Gold);
        float Y=28;
        auto Row=[&](const FString& Value,FLinearColor Color=Ivory,bool Bold=false)
        {
            Text(34,Y,Value,Color,13,Bold,416);
            Y+=23;
        };
        Row(FString::Printf(TEXT("F3   •   Osady     %.1f s     CPU %.3f ms"),Sim.Time,CpuMs),Gold,true);
        Row(FString::Printf(TEXT("Razem %d     Dorośli %d     Dzieci %d     Seniorzy %d"),Life[0]+Life[1]+Life[2],Life[1],Life[0],Life[2]));
        Row(FString::Printf(TEXT("Narodziny %d     Zgony %d     Dorosło %d"),Sim.Births,Sim.Deaths,Sim.AdultsGrown));
        Row(FString::Printf(TEXT("Zablokowane zadania %d     Nieudane trasy %d"),Sim.Blocked,Sim.Failures));
        for (const auto& T:Sim.Towns)
        {
            Row(FString::Printf(TEXT("Osada %d     Ludność %d     Wolne miejsca %d / %d"),T.MapId,T.Population,
                T.Capacity-T.Population-T.Expected,T.Capacity),Gold,true);
            Row(FString::Printf(TEXT("Żywność %d    Pola +%d    Połów +%d    Spożycie −%d"),T.Food,T.Farmed,T.Fished,T.Consumed));
            Row(FString::Printf(TEXT("Drewno %d    Wyrąb +%d    Dary +%d    Na posiłki %d"),T.Wood,T.Chopped,T.Gifted,T.Meals));
            Row(FString::Printf(TEXT("Wiara w ciebie  %s     Neutralna  %s"),
                *T.Belief.Display(TEXT("PLAYER_ONE")),*T.Belief.Display(TEXT("NEUTRAL"))),Gold);
            const auto& O=T.Observation;
            if (O.Event==EBeliefEvent::Count) Row(TEXT("Oczekiwanie na zdarzenie w zasięgu mieszkańców"),Muted);
            else
            {
                static const TCHAR* Names[]={TEXT("Żywność"),TEXT("Drewno"),TEXT("Podniesienie"),TEXT("Spichlerz"),TEXT("Odłożenie"),TEXT("Cud"),TEXT("Chowaniec")};
                static_assert(UE_ARRAY_COUNT(Names)==int32(EBeliefEvent::Count));
                const FString Quantity=O.Units ? FString::Printf(TEXT("  +%d"),O.Units) : FString();
                Row(FString::Printf(TEXT("%s%s     W promieniu %g m    %d osób"),Names[int32(O.Event)],*Quantity,
                    O.RadiusMetres,O.InRange),Muted);
            }
        }
        Row(FString::Printf(TEXT("Drwale %d    Rolnicy %d    Rybacy %d    Transport %d"),Jobs[1],Jobs[2],Jobs[3],Jobs[4]));
        Row(FString::Printf(TEXT("Rozpłodnicy %d    Bez specjalizacji %d"),Jobs[5],Jobs[0]));
        if (!Person)
        {
            Row(TEXT("Wskaż mieszkańca, aby sprawdzić jego decyzję."),Muted);
            return;
        }
        const auto& P=*Person;
        static const TCHAR* States[]={TEXT("czeka"),TEXT("w ruchu"),TEXT("działa"),TEXT("podnosi"),TEXT("odkłada"),TEXT("w dłoni")};
        Row(FString::Printf(TEXT("#%d    %s    Dom %d    %s"),P.Id,*P.Name,P.Home,States[int32(P.State)]),Gold,true);
        Row(FString::Printf(TEXT("%s    Cel (%.1f, %.1f) m    Dystans %.1f m"),Action(P),P.Goal.X*.01,P.Goal.Y*.01,FVector::Dist2D(P.Position,P.Goal)*.01));
        Row(FString::Printf(TEXT("Głód %.0f%%    Energia %.0f%%    Zdrowie %.0f%%    Nastrój %.0f%%"),
            100*P.Hunger,100*P.Energy,100*P.Health,100*P.Happiness));
        Row(FString::Printf(TEXT("Stanowisko %d    Wejście %d    Posiłek %d    Ładunek %d"),P.Site,P.Slot,int32(P.bMeal),P.Amount));
        Row(FString::Printf(TEXT("Rodzice %d, %d    Partner %d    Spotkanie %d"),P.Mother,P.Father,P.Partner,P.FriendId));
        Row(FString::Printf(TEXT("Decyzja    %s"),*P.Reason),Gold);
        static const TCHAR* Tasks[]={TEXT("Pauza"),TEXT("Posiłek"),TEXT("Odpoczynek"),TEXT("Sen"),TEXT("Drewno"),
            TEXT("Plony"),TEXT("Ryby"),TEXT("Dostawa"),TEXT("Dom"),TEXT("Rozmowa"),TEXT("Rodzina"),TEXT("Opieka"),TEXT("Spacer"),TEXT("Modlitwa")};
        for (int32 I=0;I<VillageTaskCount;++I)
        {
            Text(34+(I%3)*140,Y+(I/3)*23,FString::Printf(TEXT("%s %.2f"),Tasks[I],P.Scores[I]),
                int32(P.Task)==I ? Gold : Muted,12,false,136);
        }
    }
};
}

void AEdenMenu::DrawVillage(const FVillageSimulation& Sim,FVector2D Cursor,double CpuMs)
{
    using namespace VillageHUD;
    if (!Canvas || !PlayerOwner || Sim.Towns.IsEmpty()) return;
    const float S=FMath::Min(1.45f,FMath::Min(Canvas->SizeY/860.f,Canvas->SizeX/1100.f));
    if (S<=0) return;
    const float W=Canvas->SizeX/S,H=Canvas->SizeY/S;
    const FOverlay UI{*this,*Canvas,S};
#if !UE_BUILD_SHIPPING
    if (const auto* Pet=Camera->Calf.Get(); Pet && Pet->Experience.Debug)
    {
        const auto& M=Pet->Experience;
        const auto& P=Pet->Perception;
        const auto& Plan=Pet->Planner;
        float Y=28.f;
        const float X=W-605.f;
        UI.Box(X-14,Y-10,601.f,683.f,Ink.CopyWithNewOpacity(.95f));
        auto Row=[&](const FString& Text,FLinearColor Color=Ivory)
        {
            UI.Text(X,Y,Text,Color,12,false,570.f);
            Y+=20.f;
        };
        Row(FString::Printf(TEXT("UMYSŁ   %.1f s   %s   ×%.0f     %s     %s"),Pet->Time,
            Pet->DebugPaused ? TEXT("pauza") : TEXT("gra"),Pet->DebugSpeed,Pet->Mind.State(*Pet),
            M.Model.Frozen ? TEXT("bez nauki") : TEXT("")),Gold);
        Row(TEXT("F4 zamknij    F5 pauza    F6 krok 0,1 s    F7 tempo    F8 eksport"));
        Row(FString::Printf(TEXT("Głód %.2f   zmęczenie %.2f   więź %.2f   lęk %.2f   radość %.2f   smycz %s"),
            Pet->Hunger,Pet->Fatigue,Pet->Bond,M.Fear,M.Joy,Pet->Attached ? FEdenCalf::Name(Pet->Mode) : TEXT("—")));
        int32 Seen=0,Remembered=0;
        double Confidence=0.;
        auto Count=[&](const auto& Items)
        {
            for (const auto& V:Items)
                if (V.Visible) ++Seen;
                else if (V.Known()) { ++Remembered; Confidence+=V.Confidence; }
        };
        Count(P.People); Count(P.Places); Count(P.Stores);
        Row(FString::Printf(TEXT("Widzi %d   pamięta %d (średnio %.2f)   ręka %d   dźwięk %d   epizody %d"),
            Seen,Remembered,Confidence/FMath::Max(1,Remembered),P.HandSeen,P.Heard,P.Episodes.Num()));
        FString Sites;
        for (const auto& V:P.Places)
        {
            if (Sites.Len()>75) break;
            if (V.Known()) Sites+=FString::Printf(TEXT("%s %d #%d (%.2f)    "),
                V.Visible ? TEXT("oko") : TEXT("ślad"),int32(V.Object.Kind),V.Object.Index,V.Confidence);
        }
        Row(Sites,Muted);
        Row(Pet->Lessons.Mentor.Describe());
        Row(FString::Printf(TEXT("Decyzja %llu   ocena %llu   skutek %llu   GOAP %d/%d   wyszukiwania %d   przerwane %d"),
            M.Plan.Id,Pet->Rated ? 0ull : M.Pin.Id,M.Outcome.Id,Plan.Cursor,Plan.Steps.Num(),Plan.Searches,Plan.Aborted),Gold);
        Row(M.Describe());
        Row(TEXT("Metoda i cel       napęd      wartość      koszt       opinia      suma     powód"),Gold);
        static const TCHAR* Names[]={TEXT("Chwyt"),TEXT("Odłóż"),TEXT("Rzut"),TEXT("Przynieś"),TEXT("Dostarcz"),
            TEXT("Jedz"),TEXT("Odwiedź"),TEXT("Zbadaj"),TEXT("Poproś"),TEXT("Cud"),TEXT("Śpij"),TEXT("Uciekaj"),TEXT("Pilnuj"),TEXT("Szarża"),TEXT("—")};
        for (const auto& A:M.Selected)
        {
            UI.Text(X,Y,FString::Printf(TEXT("%s #%d"),Names[int32(A.Use)],A.Subject),Ivory,12,false,108);
            const double Parts[]={A.Drive,A.Value,A.Cost,A.Opinion,A.Score};
            for (int32 I=0;I<5;++I) UI.Text(X+115+I*73,Y,FString::Printf(TEXT("%.3f"),Parts[I]),I==4 ? Gold : Ivory,12);
            UI.Text(X+477,Y,A.Reason,Muted,12,false,93);
            Y+=20.f;
        }
        Row(TEXT("Ostatnie zdarzenia    ·    F9 głód i F10 zmęczenie w slocie testowym"),Gold);
        for (int32 I=FMath::Max(0,M.Trace.Num()-12);I<M.Trace.Num();++I) Row(M.Trace[I],Muted);
    }
#endif
    if (const auto* Pet=Camera->Calf.Get(); Pet && Pet->Close)
    {
        if (Pet->Blend<.72) return;
        const auto& L=Pet->Lessons;
        const float X=34.f,Y=H*.5f-207.f;
        const FLinearColor Mint(.41f,.84f,.65f);
        UI.Box(X,Y,238,414);
        UI.Box(X,Y,238,3,Gold);
        UI.Text(X+18,Y+15,TEXT("Krowa"),Ivory,22,true);
        const auto& Memory=Pet->Experience;
        if (Pet->Memory.Failed()) UI.Text(X+113,Y+23,TEXT("Brak zapisu"),Amber,12,true,108);
        else if (Memory.Total()>0)
            UI.Text(X+118,Y+23,FString::Printf(TEXT("Oceny  %d"),Memory.Total()),Muted,12,true,102);
        auto Gauge=[&](float Top,const TCHAR* Caption,double Value)
        {
            UI.Text(X+18,Top,Caption,Ivory,14,false);
            UI.Text(X+168,Top,FString::Printf(TEXT("%.0f%%"),100.*Value),Gold,14,true,54);
            UI.Box(X+18,Top+26,202,4,Muted.CopyWithNewOpacity(.28f));
            UI.Box(X+18,Top+26,202*Value,4,Value>.72 ? Amber : Gold);
        };
        Gauge(Y+61,TEXT("Obrażenia"),Pet->Damage);
        Gauge(Y+109,TEXT("Głód"),Pet->Hunger);
        Gauge(Y+157,TEXT("Zmęczenie"),Pet->Fatigue);
        UI.Text(X+18,Y+203,L.Classic ? TEXT("Nauka cudów") : TEXT("Nauka cudów  ·  szybka"),Gold,13,true);
        auto Knowledge=[&](float Top,const TCHAR* Title,int32 Percent)
        {
            UI.Text(X+18,Top,Title,Ivory,13);
            UI.Text(X+168,Top,FString::Printf(TEXT("%d%%"),Percent),Percent==100 ? Mint : Gold,13,true,54);
        };
        Knowledge(Y+229,TEXT("Jedzenie"),L.Food.Percent());
        Knowledge(Y+255,TEXT("Leczenie"),L.Heal.Percent());
        Knowledge(Y+281,TEXT("Moc krowy"),FMath::FloorToInt32(100.*L.Power));
        const bool Recent=Pet->Feedback==FEdenCalf::EContactSubject::Spell;
        const TCHAR* RatingText=Pet->Rated ? TEXT("Kontakt") : Pet->Feedback==FEdenCalf::EContactSubject::None ? TEXT("Pogłaszcz krowę") : Pet->PendingMeal ? TEXT("Oceń posiłek") : !Recent ? Pet->Mind.Rating() :
            L.LastCast==EMiracle::Food ? TEXT("Oceń cud jedzenia") : TEXT("Oceń leczenie");
        if (Memory.InContact)
        {
            const bool Rated=Memory.LastUse==ECalfUse::Count;
            const FString Title=Rated ? TEXT("Zapamiętano") : Memory.Label();
            UI.Text(X+18,Y+329,Title,Rated ? Mint : Gold,14,true,Rated ? 139 : 202);
        }
        else UI.Text(X+18,Y+329,RatingText,Gold,14,true,139);
        if (Pet->Appraisal!=0.)
            UI.Text(X+162,Y+329,FString::Printf(TEXT("%+.0f%%"),Pet->Appraisal*100.),
                Pet->Appraisal>0 ? Mint : Amber,15,true,62);
        const float Mid=X+119,Marker=Mid+100*Pet->Appraisal;
        UI.Box(Mid-101,Y+365,202,5,Muted.CopyWithNewOpacity(.28f));
        UI.Box(FMath::Min(Mid,Marker),Y+365,FMath::Abs(Marker-Mid),5,Marker<Mid ? Amber : Mint);
        UI.Box(Mid-1,Y+361,2,13,Ivory);
        UI.Box(Marker-3,Y+359,6,17,Marker==Mid ? Ivory : Marker<Mid ? Amber : Mint);
        UI.Text(X+18,Y+380,TEXT("Kara"),Amber,12,true);
        UI.Text(X+146,Y+380,TEXT("Nagroda"),Mint,12,true,78);
        const float Hint=W-295.f;
        UI.Box(Hint,H-180,261,146);
        UI.Box(Hint,H-180,3,146,Gold);
        const bool Responding=Pet->FeedbackEnd>Pet->Time;
        const bool Ready=Pet->Pettable && Pet->Released && Pet->Blend>=1.;
        const auto Tone=Responding ? (Pet->Praised ? Mint : Amber) : Ready ? Mint : Gold;
        const TCHAR* Tip=Responding ? (Pet->Praised ? TEXT("Nagroda!") : TEXT("Skarcenie")) :
            !Pet->Released ? TEXT("Puść PPM") : !Ready ? TEXT("Wskaż głowę lub brzuch") :
            Pet->PetProgress>=.5 ? TEXT("Teraz wróć dłonią") : TEXT("Pogłaszcz krowę");
        UI.Text(Hint+16,H-168,Tip,Tone,16,true,230);
        UI.Text(Hint+16,H-141,TEXT("Tam i z powrotem, bez klikania."),Ivory,13,false,230);
        UI.Box(Hint+16,H-111,229,4,Muted.CopyWithNewOpacity(.28f));
        UI.Box(Hint+16,H-111,229*(Responding ? 1. : Pet->PetProgress),4,Tone);
        UI.Text(Hint+16,H-94,TEXT("Skarcenie   •   Szybko w bok"),Gold,13,true,230);
        UI.Text(Hint+16,H-64,TEXT("PPM lub Esc   •   Powrót"),Muted,13,false,230);
        if (Sim.NoticeEnd>Sim.Time && Sim.Notice.Contains(TEXT("zje zboże")))
        {
            UI.Box(X,Y+389,238,36);
            UI.Text(X+12,Y+396,Sim.Notice,Gold,13,true,214);
        }
        return;
    }
    const FCitadelModel* Shrine=Camera->Island ? Camera->Island->Citadel.Get() : nullptr;
    const bool Imported=Shrine && Shrine->HasSpells();
    if (!Imported && Camera->TempleArt) Camera->TempleArt->DrawBeacon(*this,*PlayerOwner);
    Cursor/=S;
    FVector Eye;
    FRotator Rotation;
    PlayerOwner->GetPlayerViewPoint(Eye,Rotation);
    auto ProjectPoint=[&](FVector Point,FVector2D& Screen)
    {
        if (FVector::DistSquared(Eye,Point)>FMath::Square(29000.) ||
            !PlayerOwner->ProjectWorldLocationToScreen(Point,Screen,true)) return false;
        Screen/=S;
        return Screen.X>=0 && Screen.X<W && Screen.Y>=0 && Screen.Y<H;
    };
    const double Now=Sim.Time+Sim.Accumulator;
    const auto& Magic=Sim.Magic;
    if (Camera->Calf && Imported && Shrine->HasCasting() && Shrine->SpriteSheet.IsValid())
        UI.CastLight(*Camera->Calf,*PlayerOwner,*Shrine,Eye);
    auto GrainStream=[&](FVector Spout,FVector Drop,double Since,double Until)
    {
        // SF_Food uses the first 32 cells with ordinary alpha, not additive light.
        // Project both ends separately so the stream begins at the tilted horn
        // in the hand pass and ends at the correct world-space depth.
        FVector2D Start,End;
        if (PlayerOwner->ProjectWorldLocationToScreen(Spout,Start,true) &&
            PlayerOwner->ProjectWorldLocationToScreen(Drop,End,true) && FVector2D::Distance(Start,End)<Canvas->SizeY*.8)
        {
            const auto& C=Shrine->Cast;
            const double Travel=FMath::Clamp(FMath::Sqrt(2.*C.Raise/C.Gravity)*.39,.24,.63);
            for (int32 I=0;I<int32(C.MaxGrain);++I)
            {
                const double U=FMath::Frac((Now-Since)/Travel+I/C.MaxGrain);
                const double Birth=Now-U*Travel;
                if (Birth<Since || Birth>Until) continue;
                const double Spread=FMath::Sin(U*UE_DOUBLE_PI);
                const FVector2D At=FMath::Lerp(Start,End,.36*U+.64*U*U)+
                    FVector2D((10.+12.*FMath::Sin(I*4.61))*Spread+U*FMath::Sin(I*2.39)*16.,-8.*Spread)*S;
                const double D=S*(34.+10.*FMath::Sin(I*1.78))*FMath::Lerp(C.SizeFrom,C.SizeTo,U);
                const int32 Cell=(I*5+FMath::FloorToInt32(U*Travel*C.GrainFPS))%32;
                const float Opacity=.95*FMath::SmoothStep(0.,.09,U)*(1.-FMath::SmoothStep(.82,1.,U));
                DrawTexture(Shrine->SpriteSheet.Get(),At.X-D*.5,At.Y-D*.5,D,D,
                    (Cell%8*32+.5)/256.,(Cell/8*32+.5)/256.,31./256.,31./256.,
                    FLinearColor(1.45f,1.08f,.52f,Opacity),BLEND_Translucent);
            }
        }
    };
    if (Imported && Shrine->HasCasting())
    {
        if (Magic.Effect==EMiracle::Food && Now-Magic.LastGrain<.65)
        {
            FVector Drop=Magic.Origin;
            if (Sim.Towns.IsValidIndex(Magic.Delivery))
            {
                const auto& T=Sim.Towns[Magic.Delivery];
                Drop=Camera->Island->Items[T.StorageItem].Original.TransformPosition(T.StockTop(false));
            }
            else Drop.Z+=FHandSupply::GrainRadius(Magic.Units)*.44;
            GrainStream(Magic.Pouring() ? Magic.Spout : Magic.LastSpout,Drop,
                Magic.StreamSince,Magic.Pouring() ? Now : Magic.LastGrain);
        }
        if (const auto* Pet=Camera->Calf.Get(); Pet && Pet->Lessons.LastCast==EMiracle::Food)
        {
            const auto& L=Pet->Lessons;
            const double After=Pet->Time-L.CastAt;
            if (After>=.27 && After<2.1)
                GrainStream(L.Target+FVector(0,0,490.),L.Target,Now-After+.27,Now-After+1.43);
        }
    }
    const bool InCourt=FVector::DistSquared(Eye,Sim.WorshipCenter)<FMath::Square(15500.);
    const bool OnTotem=Magic.Dragging || Magic.TotemHover || Sim.AgoraHover==Sim.TempleTown;
    auto Glow=[&](FVector2D At,double Diameter,FLinearColor C)
    {
        if (!Camera->TempleArt) return;
        DrawTexture(Camera->TempleArt->Aura(),(At.X-Diameter*.5)*S,(At.Y-Diameter*.5)*S,
            Diameter*S,Diameter*S,.5,0,.5,1,C,BLEND_Additive);
    };
    auto Ring=[&](FVector2D At,double Radius,double Fraction,FLinearColor C,float Line)
    {
        FVector2D Last=At+FVector2D(0,-Radius);
        for (int32 J=1;J<=36;++J)
        {
            const FVector2D Next=At+FVector2D(0,-Radius).GetRotated(J*10.*Fraction);
            UI.Segment(Last.X,Last.Y,Next.X,Next.Y,C,Line);
            Last=Next;
        }
    };
    auto Legend=[&](FVector2D At,const FString& Title,const FString& Hint)
    {
        const double X=FMath::Clamp(At.X-145.,8.,W-298.);
        const double Y=FMath::Clamp(At.Y-70.,8.,H-82.);
        UI.Box(X,Y,290,61,FLinearColor(.035f,.015f,.009f,.84f));
        UI.Box(X+10,Y+60,270,1,Gold.CopyWithNewOpacity(.69f));
        UI.Text(X+12,Y+5,Title,Ivory,14,true,266);
        UI.Text(X+12,Y+33,Hint,Gold,12,false,266);
    };
    // Follow the rendered palm even when the fingertip is touching a raised
    // object. The worship site's location has no part in this screen effect.
    const double Phase=Magic.ChargePhase;
    if (Phase>0. && Phase<1. && Camera->HandOverlay)
    {
        FVector2D Palm;
        if (PlayerOwner->ProjectWorldLocationToScreen(Camera->HandOverlay->Bounds.Origin,Palm,true))
        {
            const double Outer=Canvas->SizeY*(.041+.8*Camera->HandSize);
            const double Radius=FMath::Lerp(Outer,Canvas->SizeY*.004,Phase);
            const double Fade=FMath::SmoothStep(0.,.11,Phase)*(1.-FMath::SmoothStep(.72,.98,Phase));
            const FLinearColor Red(1.f,.012f,.008f,.38f*Fade);
            if (UTexture2D* Mask=Imported ? Shrine->ChargeRing.Get() : nullptr)
            {
                // Power_Up_Band has a transparent centre and a soft outer edge.
                const float Size=Radius*(64.f/20.f);
                DrawTexture(Mask,Palm.X-Size*.5,Palm.Y-Size*.5,Size,Size,0,0,1,1,Red,BLEND_Translucent);
            }
            else
            {
                // HUD lines ignore opacity. Overlap the fallback aura along
                // the circumference so the rim also fades without the mask.
                const FLinearColor Tint(.012f*Fade,0.f,0.f);
                for (int32 J=0;J<48;++J)
                    Glow((Palm+FVector2D(Radius,0).GetRotated(J*7.5))/S,Radius*.56/S,Tint);
            }
            if (Camera->VillageTest && FScreenshotRequest::IsScreenshotRequested())
            {
                const FString Name=FPaths::GetBaseFilename(FScreenshotRequest::GetFilename());
                if (Name.StartsWith(TEXT("Magic")))
                    UE_LOG(LogTemp,Display,TEXT("EDEN_CHARGE_RING shot=%s x=%d y=%d r=%d alpha=%.3f phase=%.3f hz=%.3f"),*Name,
                        FMath::RoundToInt32(Palm.X),FMath::RoundToInt32(Palm.Y),FMath::RoundToInt32(Radius),Red.A,Phase,Magic.ChargeHz());
            }
        }
    }
    for (int32 I=0;I<4;++I)
    {
        const FVector Point=Magic.Symbols[I]+FVector(0,0,16.*FMath::Sin(Now*2.+I));
        FVector2D At;
        if (!ProjectPoint(Point,At)) continue;
        const double Depth=(Point-Eye)|Rotation.Vector();
        if (Depth<500.) continue;
        if (!Sim.WorshipVisible(Eye,Point)) continue;
        const bool Food=I%2!=0;
        const bool Hot=Magic.Hot==I;
        const bool Picked=Magic.Selected==(Food ? EMiracle::Food : EMiracle::Heal);
        const double Price=Food ? Magic.FoodCost : Magic.HealCost;
        const double R=FMath::Clamp(H*(I<2 ? 262. : 210.)/Depth,10.,110.)*(Hot ? 1.16 : 1.);
        const double Energy=.65+.13*FMath::Sin(3.*Now+I)+(Hot || Picked ? .6 : 0.);
        const FLinearColor Hue=Food ? FLinearColor(1.f,.55f,.08f) : FLinearColor(1.f,.09f,.055f);
        if (!Imported) Glow(At,4.7*R,Hue*float(Energy*(Food ? .31 : .49)));
        if (!Imported && (Picked || Hot))
        {
            Ring(At,R,1.,Gold.CopyWithNewOpacity(.42f),1.f);
            if (Magic.Mana>0) Ring(At,R,FMath::Min(1.,Magic.Mana/Price),Ivory,2.f);
        }
        if (Hot && !Magic.Dragging)
            Legend(Picked ? FVector2D(W*.5,H-12.) : At-FVector2D(0,R+10.),
                FString::Printf(TEXT("%s   ·   %.0f mocy"),Food ? TEXT("Jedzenie") : TEXT("Leczenie"),Price),
                Picked ? TEXT("PPM   Odłóż cud") : TEXT("PPM   Weź cud do dłoni"));
    }
    if (Magic.Hot<0 && (Magic.Dragging || Magic.TotemHover))
    {
        FVector2D At;
        if (ProjectPoint(Magic.TotemHead(Sim.WorshipPercent),At))
            Legend(At-FVector2D(0,60),FString::Printf(TEXT("Totem   %d%%    ·    Wiernych   %d"),Sim.WorshipPercent,Sim.PrayerTarget),
                Magic.Dragging ? TEXT("W górę lub w dół   ·   Puść PPM") : TEXT("Przeciągnij PPM lub stuknij, by zmienić ludzi"));
    }
    if (InCourt)
    {
        FVector2D At;
        const FVector Bowl=Sim.WorshipCenter+FVector(0,0,Magic.BowlHeight);
        if (ProjectPoint(Bowl,At) && Sim.WorshipVisible(Eye,Bowl))
        {
            const double R=FMath::Clamp(H*320./FVector::Distance(Sim.WorshipCenter,Eye),8.,110.);
            if (!Imported) Glow(At,4.4*R,FLinearColor(.85f,.08f,.012f)*float(.51+.12*FMath::Sin(Now*5.)));
            if (Magic.Hot<0 && !Magic.Dragging && Magic.Selected==EMiracle::None && !Magic.Pouring() &&
                FVector2D::Distance(At,Cursor)<R*1.5)
            {
                Legend(At-FVector2D(0,R+12.),FString::Printf(TEXT("Modli się %d z %d    ·    Moc %.0f"),Sim.Praying,Sim.PrayerTarget,Magic.Mana),
                    FString::Printf(TEXT("Zboże %d   ·   Głód %d   ·   Odpoczynek %d"),Sim.WorshipFood(),Sim.WorshipHungry(),Sim.WorshipResting()));
            }
        }
    }
    for (const auto& T:Sim.Towns)
    {
        FVector2D At;
        if (ProjectPoint(T.Store+FVector(0,0,1640),At))
        {
            UI.Signs(At.X,At.Y-39,FShortages(T));
            const double Age=Now-T.LastDelivery;
            if (Age<1.6)
            {
                const float Pulse=Age/1.6;
                const FLinearColor C=Gold.CopyWithNewOpacity(1.f-Pulse);
                UI.Segment(At.X-6,At.Y+8-16*Pulse,At.X+6,At.Y+8-16*Pulse,C,3);
                UI.Segment(At.X,At.Y+2-16*Pulse,At.X,At.Y+14-16*Pulse,C,3);
            }
        }
        const double Age=Now-T.LastBirth;
        if (Age<4. && ProjectPoint(T.BirthPoint+FVector(0,0,480),At))
        {
            const float Y=At.Y-9*Age;
            const float Opacity=FMath::Min(1.,4.-Age);
            UI.Box(At.X-91,Y,182,32,Ink.CopyWithNewOpacity(.83f*Opacity));
            UI.Text(At.X-79,Y+5,TEXT("Narodziny dziecka"),Gold.CopyWithNewOpacity(Opacity),13,true,158);
        }
    }

    if (Sim.ShowBelief() && Magic.Hot<0 && !Magic.TotemHover)
    {
        const auto& B=Sim.Towns[Sim.AgoraHover].Belief;
        const bool Yours=B.Owner==TEXT("PLAYER_ONE");
        const float Width=300.f;
        const float X=FMath::Clamp(float(Cursor.X+(Cursor.X+Width+92<W ? 81 : -Width-81)),Sim.bDebug ? 480.f : 14.f,W-Width-14);
        const float Y=FMath::Clamp(float(Cursor.Y-116),14.f,H-122.f);
        const TCHAR* Tribe=B.Tribe==TEXT("AZTEC") ? TEXT("Aztekowie") : B.Tribe==TEXT("NORSE") ? TEXT("Nordowie") : *B.Tribe;
        UI.Box(X,Y,Width,104);
        UI.Box(X,Y,3,104,Gold);
        UI.Text(X+17,Y+10,FString::Printf(TEXT("Agora   ·   %s"),Tribe),Gold,16,true,Width-32);
        UI.Text(X+17,Y+42,TEXT("Wiara w ciebie"),Ivory,14);
        UI.Text(X+171,Y+42,B.Display(TEXT("PLAYER_ONE")),Ivory,15,true,110);
        if (Yours) UI.Text(X+17,Y+72,TEXT("Przeciągnij PPM, aby wyznaczyć wiernych"),Muted,13,false,Width-32);
        else
        {
            UI.Text(X+17,Y+72,TEXT("Wiara neutralna"),Muted,13);
            UI.Text(X+171,Y+72,B.Display(TEXT("NEUTRAL")),Muted,13,false,110);
        }
    }
    const bool Holding=Sim.People.IsValidIndex(Sim.Held);
    const int32 Id=Holding ? Sim.Held : Sim.Hover;
    const FVillager* Person=Sim.People.IsValidIndex(Id) && Sim.People[Id].bAlive ? &Sim.People[Id] : nullptr;
    if (Sim.bDebug) UI.Debug(Sim,Person,CpuMs);
    // Preview the same classification used by Drop. The projected brackets
    // identify the actual target instead of the carried person's position.
    const EVillageJob Preview=Person && Holding ? Sim.RoleAt(Sim.DropPointPreview,Person->Id) : EVillageJob::General;
    if (Preview!=EVillageJob::General)
    {
        FVector2D At;
        if (ProjectPoint(Sim.DropPointPreview,At))
        {
            constexpr float R=20.f,L=7.f;
            const FLinearColor Highlight(.58f,.91f,.65f,1.f);
            for (float SX : {-1.f,1.f}) for (float SY : {-1.f,1.f})
            {
                const float X=At.X+SX*R,Y=At.Y+SY*R;
                UI.Segment(X,Y,X-SX*L,Y,Ink,5.f);
                UI.Segment(X,Y,X,Y-SY*L,Ink,5.f);
                UI.Segment(X,Y,X-SX*L,Y,Highlight,2.4f);
                UI.Segment(X,Y,X,Y-SY*L,Highlight,2.4f);
            }
        }
    }
    // Short, world-anchored confirmation after a successful assignment.
    for (const auto& P:Sim.People)
    {
        const double Age=Now-P.AssignedAt;
        if (!P.bAlive || P.bHeld || !P.bAssigned || P.Job==EVillageJob::General || Age<0. || Age>=2.6) continue;
        FVector2D At;
        if (!ProjectPoint(FMath::Lerp(P.Previous,P.Position,Sim.Alpha())+FVector(0,0,180.*P.Height),At)) continue;
        const float Fade=FMath::Clamp(float((2.6-Age)*3.),0.f,1.f);
        const float Y=At.Y-37.f-float(Age)*5.f;
        const float X=FMath::Clamp(float(At.X)-75.f,4.f,W-154.f);
        UI.Box(X,Y,150.f,26.f,Ink.CopyWithNewOpacity(.9f*Fade));
        UI.Box(X,Y,3.f,26.f,Gold.CopyWithNewOpacity(Fade));
        UI.Text(X+12.f,Y+4.f,Job(P),Gold.CopyWithNewOpacity(Fade),14,true,130.f);
    }
    if (Person && !Holding)
    {
        FVector2D At;
        if (ProjectPoint(FMath::Lerp(Person->Previous,Person->Position,Sim.Alpha()),At))
        {
            UI.Segment(At.X-8,At.Y+9,At.X,At.Y+4,Ink,5);
            UI.Segment(At.X+8,At.Y+9,At.X,At.Y+4,Ink,5);
            UI.Segment(At.X-8,At.Y+9,At.X,At.Y+4,Gold,2);
            UI.Segment(At.X+8,At.Y+9,At.X,At.Y+4,Gold,2);
        }
    }

    const auto& Stock=Sim.Supply;
    const auto* C=Camera->Calf.Get();
    if (C) DrawLeadEffects(*C);
    if (C && C->SpellUntil>0.)
    {
        const double Age=C->Time+Magic.GestureTimeout-C->SpellUntil;
        UI.GestureHint(MistTexture,1,TEXT("Leczenie"),W-171,H-94,Age);
        UI.GestureHint(MistTexture,5,TEXT("Jedzenie"),W-80,H-94,Age);
    }
    else if (C && C->Attached && !Stock.Busy() && Sim.Magic.Selected==EMiracle::None)
    {
        const float X=W-216,Y=H-187;
        UI.Box(X,Y,192,163);
        UI.Text(X+12,Y+10,TEXT("Rysuj bez klikania"),Gold,13,true,168);
        for (int32 I=0;I<3;++I)
        {
            const float Top=Y+40+I*40;
            const auto& Points=C->Symbol(I);
            const FLinearColor Color=C->Mode==I ? Gold : Ivory;
            if (C->Mode==I) UI.Box(X,Top-5,3,36,Gold);
            const FVector2D At(X+13,Top);
            for (int32 J=1;J<Points.Num();++J)
            {
                const auto A=At+Points[J-1]*26.,B=At+Points[J]*26.;
                UI.Segment(A.X,A.Y,B.X,B.Y,Color,2.f);
            }
            UI.Text(X+51,Top+3,C->Name(I),Color,12,C->Mode==I,132);
        }
    }
    else if (C && Magic.Selected==EMiracle::None && !Holding && !Stock.Busy() &&
        Camera->Held<0 && !Magic.Dragging && !C->Close && !Sim.bDebug)
        UI.GestureHint(MistTexture,4,TEXT("Cuda"),W-75,H-94,C->Time);
    if (Magic.Hot>=0 || Magic.Dragging || Magic.TotemHover)
    {
        // World controls own the pointer while hovered.
    }
    else if (Sim.Magic.Selected!=EMiracle::None || Sim.Magic.Pouring())
    {
        const auto& M=Sim.Magic;
        FString Prompt;
        if (M.Aiming() && M.Selected==EMiracle::Food)
        {
            const TCHAR* Action=M.Pouring() ? TEXT("Puść PPM, aby przerwać") : TEXT("Przytrzymaj PPM");
            Prompt=FString::Printf(TEXT("%s    ·    Zboże %d"),Action,M.FoodUnits-M.Units);
        }
        else if (M.Aiming() && Person)
            Prompt=FString::Printf(TEXT("%s    ·    Zdrowie %.1f%%"),*Person->Name,Person->Health*100.f);
        else if (M.Aiming()) Prompt=TEXT("PPM    Ulecz w kręgu");
        else if (Sim.PrayerTarget) Prompt=FString::Printf(TEXT("%s    ·    %.0f / %.0f    ·    Modły %d/%d"),M.Selected==EMiracle::Heal ? TEXT("Leczenie") : TEXT("Jedzenie"),M.Mana,M.Cost(),Sim.Praying,Sim.PrayerTarget);
        else Prompt=TEXT("2   Podnieś totem na agorze z PPM");
        if (!Prompt.IsEmpty() && (Sim.NoticeEnd<=Now || M.Pouring()))
        {
            UI.Box(W*.5f-160,H-80,320,42);
            UI.Text(W*.5f-144,H-70,Prompt,Ivory,13,true,288);
        }
        if (C && C->Attached && C->Mode==0 && M.Selected!=EMiracle::None)
        {
            const auto& L=C->Lessons;
            const int32 Learned=M.Selected==EMiracle::Food ? L.Food.Percent() : L.Heal.Percent();
            if (Learned<100)
            {
                UI.Box(W*.5f-104,H-111,208,29,Ink.CopyWithNewOpacity(.81f));
                const auto& Lesson=M.Selected==EMiracle::Food ? L.Food : L.Heal;
                const auto Wait=Lesson.WaitTurns(C->BodyTurns);
                const TCHAR* Status=M.OpenHorn() ? TEXT("Ten sam róg") :
                    Wait ? TEXT("Chwila przerwy") : L.Watching ? TEXT("Krowa obserwuje") : TEXT("Krowa nie patrzy");
                UI.Text(W*.5f-92,H-106,FString::Printf(TEXT("%s   ·   %d%%"),Status,Learned),
                    L.Watching ? Gold : Muted,12,true,184);
            }
        }
    }
    else if (C && (C->Hovered || Stock.bFeeding || ((C->ShowHint>0 || C->Holding() || C->OnLine ||
        (C->Anchor>=0 && C->LeadHover>=0)) && !Stock.Busy())))
    {
        const float X=W*.5f-269,Y=H-113;
        const TCHAR* State=Stock.bFeeding ? TEXT("Je zboże") : !C->Attached ? C->Mind.State(*C) : C->Touch>.0 ? TEXT("Zadowolona") :
            C->Touch<0. ? TEXT("Przestraszona") : C->Walk>.1 ? TEXT("Biegnie") :
            C->Hunger>=FEdenCalf::HungerThreshold ? TEXT("Głodna") : C->Fatigue>=FEdenCalf::TiredThreshold ? TEXT("Zmęczona") : TEXT("Spokojna");
        const TCHAR* Hint=Stock.bFeeding ? TEXT("Poczekaj, aż skończy jeść") :
            Stock.Kind==EVillageResource::Food ? TEXT("Przytrzymaj PPM, aby podać zboże") :
            C->Hovered ? TEXT("PPM   •   Zbliżenie, głaskanie i ocena") :
            C->OnLine ? TEXT("PPM   •   Skróć     Przeciągnij z PPM, aby zmienić długość") :
            C->Holding() && C->LeadHover>=0 ? TEXT("Dwa razy PPM   •   Przywiąż tutaj     L   •   Puść") :
            C->Holding() ? TEXT("PPM   •   Bieg    2× PPM na obiekcie   •   Przywiąż    L   •   Puść") :
            C->Anchor>=0 ? TEXT("L lub 2× PPM na kotwicy   •   Weź smycz do ręki") :
            TEXT("Shift + 9   •   Obserwuj krowę     Narysuj E   •   Smycz nauki");
        if (Sim.NoticeEnd<=Now)
        {
            UI.Box(X,Y,538,75);
            UI.Box(X,Y,3,75,Gold);
            FString Title=FString::Printf(TEXT("Krowa   ·   %s   ·   %s"),State,C->Attached ? C->Name(C->Mode) : TEXT("Bez smyczy"));
            if (C->Anchor>=0) Title+=FString::Printf(TEXT("   ·   %.1f m"),C->RestLength*.01);
            UI.Text(X+17,Y+10,Title,Gold,15,true,505);
            UI.Text(X+17,Y+40,Hint,Ivory,13,false,505);
        }
    }
    else if (Camera->bFollowCalf && C && !Stock.Busy() && !C->Attached && Sim.NoticeEnd<=Now)
    {
        const bool AwaitingRating=C->Experience.Announced() || C->Experience.Ready(C->Time);
        const float X=W*.5f-128,Y=H-(AwaitingRating ? 109 : 82);
        UI.Box(X,Y,256,40,Ink.CopyWithNewOpacity(.81f));
        UI.Box(X,Y,3,40,Gold);
        UI.Text(X+15,Y+9,FString::Printf(TEXT("Krowa   ·   %s"),C->Mind.State(*C)),Ivory,14,true,229);
        if (AwaitingRating)
        {
            UI.Box(X,Y+40,256,26,Ink.CopyWithNewOpacity(.81f));
            UI.Text(X+15,Y+41,TEXT("PPM   ·   ")+C->Experience.Label(),Gold,12,true,232);
        }
    }
    else if (Stock.Busy() || Stock.HoverKind!=EVillageResource::None)
    {
        const bool Wood=(Stock.Busy() ? Stock.Kind : Stock.HoverKind)==EVillageResource::Wood;
        const TCHAR* Name=Wood ? TEXT("Drewno") : TEXT("Żywność");
        FString Title,Hint;
        if (Stock.Busy())
        {
            const int32 HandCount=Stock.Harvest>=0 ? FMath::FloorToInt(Stock.Moving*Stock.Progress()) : Stock.Amount+Stock.Moving;
            Title=FString::Printf(TEXT("%s   ·   %d"),Name,HandCount);
            if (Stock.Moving) Hint=Stock.bGiving ? (Wood ? TEXT("Układanie desek") : TEXT("Wysypywanie ziarna")) :
                (Wood ? TEXT("Podnoszenie desek") : Stock.Harvest>=0 ? TEXT("Zbieranie pszenicy") : TEXT("Nabieranie ziarna"));
            else Hint=Sim.StoreHover>=0 ? TEXT("PPM   Przekaż do spichlerza") : TEXT("PPM   Odłóż na ziemię");
        }
        else if (Stock.Field>=0)
        {
            const auto& Field=Sim.Sites[Stock.Field];
            Title=TEXT("Pole zboża");
            Hint=Field.Growth>=1 ? FString::Printf(TEXT("PPM   Zbierz plony   ·   %d"),Field.HandYield()) :
                FString::Printf(TEXT("Dojrzewanie   ·   %d%%"),FMath::FloorToInt(Field.Growth*100));
        }
        else if (Stock.Pile>=0 && Sim.Supply.Piles.IsValidIndex(Stock.Pile))
        {
            Title=FString::Printf(TEXT("%s   ·   %d"),Name,Stock.Piles[Stock.Pile].Count);
            Hint=TEXT("PPM   Podnieś");
        }
        else if (Sim.Towns.IsValidIndex(Sim.StoreHover))
        {
            const auto& Town=Sim.Towns[Sim.StoreHover];
            if (Town.PendingTimber>0 && Wood) { UI.Temple(Sim,W,Cursor); return; }
            Title=FString::Printf(TEXT("%s   ·   %d"),Name,Wood ? Town.Wood : Town.Food);
            Hint=TEXT("Przytrzymaj PPM, aby nabrać");
        }
        if (!Title.IsEmpty())
        {
            const float X=FMath::Clamp(float(Cursor.X+(Cursor.X+340<W ? 74 : -334)),10.f,W-270);
            const float Y=FMath::Clamp(float(Cursor.Y-80),12.f,H-90);
            UI.Box(X,Y,260,70);
            UI.Box(X,Y,3,70,Gold);
            UI.Text(X+14,Y+9,Title,Gold,15,true,235);
            UI.Text(X+14,Y+38,Hint,Ivory,13,false,235);
        }
    }
    else if (!Sim.ShowBelief() && (Person || Sim.Towns.IsValidIndex(Sim.StoreHover)))
    {
        const float Width=Holding ? 380 : 314;
        const float X=FMath::Clamp(float(Cursor.X+(Cursor.X+Width+92<W ? 81 : -Width-81)),Sim.bDebug ? 480.f : 14.f,W-Width-14);
        const float Y=FMath::Clamp(float(Cursor.Y-116),14.f,H-132);
        UI.Box(X,Y,Width,108);
        const bool Targeted=Holding && Preview!=EVillageJob::General;
        const FLinearColor Accent=Targeted ? FLinearColor(.58f,.91f,.65f) : Gold;
        UI.Box(X,Y,3,108,Accent);
        auto Label=[&](const FString& Title,const FString& Detail,const FString& Hint)
        {
            UI.Text(X+17,Y+10,Title,Gold,16,true,Width-32);
            UI.Text(X+17,Y+44,Detail,Targeted ? Accent : Ivory,13,Targeted,Width-32);
            UI.Text(X+17,Y+73,Hint,Muted,13,false,Width-32);
        };
        if (Person)
        {
            const int32 Years=FMath::FloorToInt(Person->Age);
            const TCHAR* Unit=Years==1 ? TEXT("rok") : Years%10>=2 && Years%10<=4 && Years/10!=1 ? TEXT("lata") : TEXT("lat");
            const FString Title=FString::Printf(TEXT("%s   ·   %d %s"),*Person->Name,Years,Unit);
            if (Holding)
            {
                const FString Detail=Person->Life==EVillageLife::Adult && Person->Town==Sim.TempleTown && Camera->TempleHit() ?
                    TEXT("PPM   Przydziel do modlitwy") :
                    Targeted ? FString::Printf(TEXT("Przydziel rolę   ·   %s"),JobName(Preview,Person->bFemale)) :
                    Person->Life==EVillageLife::Child ? TEXT("Odłóż przy domu lub żłobku") : TEXT("Las, pole, brzeg, spichlerz lub partner");
                const TCHAR* Hint=Person->Life==EVillageLife::Adult ?
                    (Targeted ? TEXT("PPM   Przydziel     •     F   Rodzina") : TEXT("PPM   Odłóż     •     T   Świątynia     •     F   Rodzina")) :
                    (Targeted ? TEXT("PPM   Przydziel") : TEXT("PPM   Odłóż"));
                Label(Title,Detail,Hint);
            }
            else
                Label(Title,FString::Printf(TEXT("%s%s   ·   %s"),Person->bAssigned ? TEXT("★ ") : TEXT(""),Job(*Person),Action(*Person)),Need(*Person));
        }
        else
        {
            const FVillageTown& T=Sim.Towns[Sim.StoreHover];
            Label(TEXT("Spichlerz"),FString::Printf(TEXT("Żywność %d    Drewno %d"),T.Food,T.Wood),
                T.Wood+T.IncomingWood>=T.MaxWood ? TEXT("Brak miejsca na drewno") : FShortages(T).MostUrgent());
        }
    }
    UI.Temple(Sim,W,Cursor);
    if (!Camera->bFollowCalf && Sim.NoticeEnd<=Now && Magic.Hot<0 && !OnTotem && Magic.Selected==EMiracle::None && !Magic.Pouring() && !Holding && !Stock.Busy() && !(C && (C->Hovered || C->Holding() || C->ShowHint>0)) && (Sim.Time<14. || InCourt))
    {
        UI.Box(W*.5f-238,H-55,476,34,Ink.CopyWithNewOpacity(.78f));
        UI.Text(W*.5f-222,H-49,InCourt ? FString::Printf(TEXT("Modły   %d / %d      ·      Zboże   %d      ·      Moc   %.0f      ·      2   Totem"),Sim.Praying,Sim.PrayerTarget,Sim.WorshipFood(),Sim.Magic.Mana) : TEXT("2   Agora     ·     Podnieś totem prawym przyciskiem     ·     T   Chram"),Ivory,13,true,444);
    }
    if (Sim.NoticeEnd>Now)
    {
        const float Fade=FMath::Min(1.,(Sim.NoticeEnd-Now)*3);
        UI.Box(W*.5f-210,H-80,420,42,Ink.CopyWithNewOpacity(.9f*Fade));
        UI.Text(W*.5f-192,H-71,Sim.Notice,Gold.CopyWithNewOpacity(Fade),14,true,384);
    }
    if (C) UI.Lesson(*C,*PlayerOwner,Eye,Rotation,W,H);
}
