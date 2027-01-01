#include "CalfMentor.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "CalfLead.h"
#include "VillageSimulation.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

bool CheckCalfMentor()
{
    using B=ECalfBenefit;
    using M=ECalfMeans;
    using T=ECalfTeacher;
    constexpr int32 Pairs=32;
    int32 Transfer=0,Control=0,Specific=0;
    double Lo=MAX_dbl,Hi=0.,Sum=0.,SumSquared=0.;
    bool Ok=CheckCalfLeashIntent();
    for (int32 I=0;I<Pairs;++I)
    {
        FRandomStream Random(17001+I);
        const double Need=Random.FRandRange(.45f,1.f);
        const int32 Grain=Random.RandRange(0,800),Increase=Random.RandRange(1,710);
        const int32 Town=Random.RandRange(1,30);
        FCalfWitness Low,High,Full;
        Low.See(B::StoredFood,Grain,Need,Town);
        High.See(B::StoredFood,Grain+Increase,Need*.75,Town);
        Full.See(B::StoredFood,Grain,0.,Town);
        FCalfMentor A,NoChange,Unseen;
        auto Frozen=A;
        Frozen.Frozen=true;
        const auto Event=A.NextEvent();
        Ok&=A.Watch(Event,T::Player,M::Cornucopia,Low,High,true);
        Ok&=!A.Watch(Event,T::Player,M::Cornucopia,Low,High,true);
        Frozen.Watch(Frozen.NextEvent(),T::Player,M::Cornucopia,Low,High,true);
        NoChange.Watch(NoChange.NextEvent(),T::Player,M::Cornucopia,Full,High,true);
        Unseen.Watch(Unseen.NextEvent(),T::Player,M::Cornucopia,Low,{},true);
        A.Frozen=true;
        const double TestNeed=Random.FRandRange(.2f,.95f);
        const double Delta=A.DeliveryBias(true,TestNeed)-Frozen.DeliveryBias(true,TestNeed);
        Lo=FMath::Min(Lo,Delta);
        Hi=FMath::Max(Hi,Delta);
        Sum+=Delta;
        SumSquared+=Delta*Delta;
        if (Delta>1.e-6 && A.DeliveryBias(true,0.)==0. && A.DeliveryBias(false,TestNeed)==0.) ++Transfer;
        if (Frozen.DeliveryBias(true,TestNeed)>1.e-6) ++Control;
        Ok&=A.Methods[int32(M::Cornucopia)].Recognized==1 && A.Methods[int32(M::Carry)].Recognized==0 &&
            Delta>NoChange.DeliveryBias(true,TestNeed) && Delta>Unseen.DeliveryBias(true,TestNeed) &&
            Unseen.Methods[int32(M::Cornucopia)].Recognized==1 && !Unseen.KnowsUse(B::StoredFood);
        FCalfMentor Worker;
        Worker.Watch(Worker.NextEvent(),T::Worker,M::Carry,Low,High,false);
        const auto& Seen=Worker.Views[int32(B::StoredFood)];
        Ok&=Seen.Workers>0. && Seen.Help==0. && Seen.Display==0. && Seen.Approval==0.;

        FCalfMentor Self,Other;
        FCalfWitness Hurt,Well;
        Hurt.See(B::Creature,1.-Need,Need);
        Well.See(B::Creature,1.,0.);
        Self.Watch(Self.NextEvent(),T::Player,M::Healing,Hurt,Well,true);
        Hurt=Well=FCalfWitness{};
        Hurt.See(B::Villager,1.-Need,Need,100+I);
        Well.See(B::Villager,1.,0.,100+I);
        Other.Watch(Other.NextEvent(),T::Player,M::Healing,Hurt,Well,true);
        const double Damage=Random.FRandRange(.25f,.76f);
        auto Score=[&](const FCalfMentor& Model,B Recipient){return Model.CastPriority(Recipient,Damage,0.,false);};
        if (Score(Self,B::Creature)>Score(Self,B::Villager) && Score(Other,B::Creature)<Score(Other,B::Villager) &&
            Self.CastPriority(B::Villager,.94,0.,false)>Score(Self,B::Creature)) ++Specific;
    }
    FCalfMentor Source;
    FCalfWitness Before,After;
    Before.See(B::StoredFood,0.,1.,7);
    After.See(B::StoredFood,100.,0.,7);
    Source.Watch(Source.NextEvent(),T::Player,M::Cornucopia,Before,After,true);
    Source.Practice(M::Cornucopia,false);
    Source.Practice(M::Cornucopia,true);
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    Ok&=Source.Stream(Writer);
    FMemoryReader Reader(Bytes,true);
    FCalfMentor Loaded;
    Ok&=Loaded.Stream(Reader) && Reader.Tell()==Bytes.Num();
    const double Original=Source.DeliveryBias(true,.85);
    Ok&=Original==Loaded.DeliveryBias(true,.85) && Loaded.Methods[int32(M::Cornucopia)].Attempts==2 &&
        Loaded.Methods[int32(M::Cornucopia)].Effective==1;
    Source.RateDelivery(true,false);
    Loaded.RateDelivery(true,false);
    Ok&=Loaded.DeliveryBias(true,.85)==Source.DeliveryBias(true,.85) && Loaded.DeliveryBias(true,.85)<Original;
    // The basic points are part of the v1 prefix. Reload the v2 section
    // on a different game clock without restoring an active gesture.
    FCalfLessons Live,Reload;
    Live.Mentor=Source;
    Live.Power=.37;
    Live.Food.Record(1,true);
    Live.Heal.NextUse=842.5;
    Live.LastCast=EMiracle::Heal;
    Live.CastAt=780.;
    TArray<uint8> Extra;
    FMemoryWriter Save(Extra,true);
    const bool Written=Live.StreamExtra(Save,781.);
    FMemoryReader Restore(Extra,true);
    Reload.Food.Points=Live.Food.Points;
    const bool Resumed=Written && Reload.StreamExtra(Restore,0.) && Restore.Tell()==Extra.Num() &&
        Reload.Food.Practice && Reload.Heal.NextUse==61.5 && Reload.Power==Live.Power &&
        Reload.Mentor.DeliveryBias(true,.85)==Source.DeliveryBias(true,.85) && !Reload.CanAssess(0.);
    Ok&=Resumed;
    Ok&=Transfer==Pairs && !Control && Specific==Pairs;
    const double Mean=Sum/Pairs;
    const double Deviation=FMath::Sqrt(FMath::Max(0.,(SumSquared-Mean*Sum)/(Pairs-1)));
    const double Band=2.04*Deviation/FMath::Sqrt(double(Pairs));
    UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR_MODEL %s pairs=%d seeds=17001-17032 transfer=%d frozen=%d delta=%.4f range=%.4f..%.4f heal_specific=%d bytes=%d sd=%.4f ci95=%.4f..%.4f resumed=%d"),
        Ok ? TEXT("PASS") : TEXT("FAIL"),Pairs,Transfer,Control,Mean,Lo,Hi,Specific,Bytes.Num(),
        Deviation,Mean-Band,Mean+Band,Resumed);
    return Ok;
}

bool CheckCalfMentorWorld(FEdenCalf& C,FVillageSimulation& World,const AEdenIsland& Island)
{
    // Two recipients, same spell. Isolate QA from the ongoing pointer test,
    // retaining real village effects, collision queries, perception and mana.
    FVillageSimulation S=World;
    auto Failed=[&](const TCHAR* Stage)
    {
        UE_LOG(LogTemp,Error,TEXT("EDEN_MENTOR_HEAL FAIL stage=%s population=%d radius=%.2f"),
            Stage,S.People.Num(),S.Magic.Radius);
        return false;
    };
    if (S.People.Num()<2 || !C.Lead) return Failed(TEXT("setup"));
    S.People.SetNum(2);
    for (auto& P:S.People) { P.bAlive=true; P.bHeld=false; P.Health=1.f; }
    FEdenCalf Base;
    Base.Lead=C.Lead;
    Base.Feet=C.Feet;
    auto& Nav=C.Lead->Nav;
    auto Position=[&](int32 Index,FVector From,double Offset)
    {
        auto& P=S.People[Index];
        Base.Feet=From;
        P.Health=.5f;
        // A visible patient need not be reachable on foot by a large calf.
        // Use the villager's walkable cells and both of the real sight tests.
        for (int32 I=0;I<72;++I)
        {
            Base.Yaw=Offset+(I%24)*15.;
            const FVector Aim=From+FRotator(0,Base.Yaw,0).Vector()*(S.Magic.Radius+230.+(I/24)*180.);
            if (!S.Nav.Project(Aim,P.Position,100.f) || FVector::Dist2D(P.Position,From)<=S.Magic.Radius+90.) continue;
            if (Index>0 && FVector::Dist2D(P.Position,S.People[0].Position)<=100.) continue;
            const auto View=Base.Lessons.Witness(Base,S,Island,EMiracle::Heal,P.Position,INDEX_NONE);
            if (View.Facts[int32(ECalfBenefit::Villager)].Subject!=P.Id) continue;
            FCalfPerception Sight;
            Sight.ScanVillage(Base,S,Island,Base.Feet,false,false);
            const auto* Seen=Sight.Person(P.Id);
            if (Seen && Seen->Visible) return true;
        }
        return false;
    };
    if (!Position(0,C.Feet,120.)) return Failed(TEXT("first-patient"));
    const FVector Demonstrated=S.People[0].Position;
    auto Self=Base,Other=Base,Far=Base;
    Self.Attached=Other.Attached=Far.Attached=true;
    Far.Feet+=FVector(43000.,0.,0.);
    const int32 Shows=Base.Lessons.Classic ? 11 : 2;
    auto Show=[&](FEdenCalf& Observer,bool Own)
    {
        auto& L=Observer.Lessons;
        auto& P=S.People[0];
        Observer.Damage=Own ? .50 : 0.;
        P.Health=Own ? 1.f : .5f;
        const FVector Point=Own ? Observer.Feet : P.Position;
        S.Time+=5.2;
        S.Magic.Mana=S.Magic.HealCost;
        S.SelectMiracle(EMiracle::Heal);
        const auto Before=L.Witness(Observer,S,Island,EMiracle::Heal,Point,INDEX_NONE);
        if (!S.CastMiracle(Point,INDEX_NONE,&Observer) || Observer.Damage>0. || P.Health!=1.f)
            return Failed(Own ? TEXT("show-self") : TEXT("show-other"));
        L.Observe(Observer,S,Island,EMiracle::Heal,Point,INDEX_NONE,Own,&Before);
        Far.Lessons.Observe(Far,S,Island,EMiracle::Heal,Point,INDEX_NONE,false,&Before);
        Observer.Time+=5.2;
        Observer.AdvanceBody(5.2,false,false);
        // A replay of this same impact after the refractory period is still one lesson.
        const int32 Points=L.Heal.Points;
        L.Observe(Observer,S,Island,EMiracle::Heal,Point,INDEX_NONE,Own,&Before);
        return L.Heal.Points==Points || Failed(TEXT("duplicate-impact"));
    };
    for (int32 I=0;I<Shows;++I) if (!Show(Self,true) || !Show(Other,false)) return false;
    if (!Self.Lessons.Heal.Known() || Self.Lessons.Heal.Points!=Other.Lessons.Heal.Points ||
        Far.Lessons.Heal.Points || !Self.Lessons.Mentor.KnowsUse(ECalfBenefit::Creature) ||
        !Other.Lessons.Mentor.KnowsUse(ECalfBenefit::Villager)) return Failed(TEXT("lessons"));
    FVector NewSite;
    if (!Nav.Project(C.Feet+FRotator(0,Base.Yaw,0).Vector()*370.,NewSite,200.f) ||
        !Position(1,NewSite,Base.Yaw+165.)) return Failed(TEXT("second-patient"));
    const FVector Tested=S.People[1].Position;
    auto Exam=[&](FEdenCalf& Student,bool Own)
    {
        auto& P=S.People[1];
        P.Health=.5f;
        Student.Feet=NewSite;
        Student.Damage=.5;
        Student.Yaw=Base.Yaw;
        Student.Attached=false;
        Student.Lessons.Mentor.Frozen=true;
        Student.Perception.ScanVillage(Student,S,Island,Student.Feet,false,false);
        auto& L=Student.Lessons;
        const auto* Seen=Student.Perception.Person(P.Id);
        if (!Seen || !Seen->Visible || !L.WantsToCast(Student,S,Island)) return Failed(TEXT("intent"));
        L.Tick(Student,S,Island,false,.1);
        if (L.Casting!=EMiracle::Heal) return Failed(TEXT("windup"));
        Student.Time+=L.Windup+.1;
        if (L.Tick(Student,S,Island,false,.1)!=EMiracle::Heal) return Failed(TEXT("release"));
        return Own ? Student.Damage==0. && P.Health==.5f : Student.Damage==.5 && P.Health==1.f;
    };
    const bool Own=Exam(Self,true),Resident=Exam(Other,false);
    const bool Ok=Own && Resident && FVector::Dist2D(Demonstrated,Tested)>100.;
    UE_LOG(LogTemp,Display,TEXT("EDEN_MENTOR_HEAL %s points=%d/%d far=%d self=%d resident=%d new_distance=%.2f"),
        Ok ? TEXT("PASS") : TEXT("FAIL"),Self.Lessons.Heal.Points,Other.Lessons.Heal.Points,
        Far.Lessons.Heal.Points,Own,Resident,FVector::Dist2D(Demonstrated,Tested)*.01);
    return Ok;
}
