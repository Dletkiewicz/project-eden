#include "CalfLead.h"
#include "EdenCalf.h"
#include "EdenIsland.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr double LeadTau=2.*UE_DOUBLE_PI;
const FColor LeadBrass(219,148,57),LeadGold(255,215,119),LeadBronze(125,69,32);

UProceduralMeshComponent* MakeLeadMesh(AEdenIsland& Island)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
    Mesh->RegisterComponent();
    return Mesh;
}
}

struct FCalfLeadGeometry
{
    TArray<FVector> P,N;
    TArray<FColor> Colors;
    TArray<FVector2D> UV;
    TArray<int32> Indices;

    void Add(FVector Point,FVector Normal,FColor Tint)
    {
        P.Add(Point);
        N.Add(Normal);
        Colors.Add(Tint);
    }

    // Consecutive cross-sections use right-handed frames with their Z along the cord.
    void Join(int32 Sides)
    {
        const int32 Row=P.Num()-Sides;
        for (int32 I=0;I<Sides;++I)
        {
            const int32 A=Row+I,B=Row+(I+1)%Sides;
            Indices.Append({A-Sides,A,B-Sides,B-Sides,A,B});
        }
    }

    void Submit(UProceduralMeshComponent& Mesh,bool Rebuild)
    {
        if (UV.Num()!=P.Num()) UV.Init(FVector2D(-1.,0.),P.Num());
        if (Rebuild) Mesh.CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
        else Mesh.UpdateMeshSection(0,P,N,UV,Colors,{});
        P.Reset();
        N.Reset();
        Indices.Reset();
        Colors.Reset();
    }

    struct FProfile { double Offset,Radius; FColor Tint; };

    // Turn the bevels, ferrules, wool tufts and studs about an arbitrary local axis.
    void Turn(FVector Center,FVector Axis,std::initializer_list<FProfile> Rings,int32 Sides=10)
    {
        FVector X,Y;
        Axis.FindBestAxisVectors(X,Y);
        Y=Axis^X;
        for (auto R=Rings.begin();R!=Rings.end();++R)
        {
            const auto& A=R==Rings.begin() ? *R : *(R-1);
            const auto& B=R+1==Rings.end() ? *R : *(R+1);
            const FVector Pivot=Center+Axis*R->Offset;
            for (int32 J=0;J<Sides;++J)
            {
                const double Angle=LeadTau*J/Sides;
                const FVector Out=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
                Add(Pivot+Out*R->Radius,(Out*(B.Offset-A.Offset)-Axis*(B.Radius-A.Radius)).GetSafeNormal(),R->Tint);
            }
            if (R!=Rings.begin()) Join(Sides);
        }
    }

    void Spike(FVector Base,FVector Axis,double Size)
    {
        Turn(Base,Axis,{{-2.,Size*.39,LeadBronze},{1.,Size*.39,LeadBrass},{3.,Size*.32,LeadGold},
            {3.5,Size*.26,FColor(93,77,73)},{Size*.64,Size*.14,FColor(212,211,198)},
            {Size,.25,FColor(255,245,219)}},8);
    }

    void Band(int32 Mode)
    {
        const FVector Up=FVector::UpVector;
        const FColor Edge=Mode==2 ? FColor(172,47,38) : Mode==1 ? FColor(195,61,72) : FColor(131,71,26);
        const FColor Belt=Mode==2 ? FColor(53,30,30) : Mode==1 ? FColor(241,107,112) : FColor(177,111,46);
        constexpr int32 Sides=48;
        // The small difference between the two neck radii is visible in overhead views.
        const FProfile Rows[]={{-16.,55.,Belt},{-16.,65.,Edge},{-14.,71.,Edge},{-10.,72.,Belt},
            {10.,72.,Belt},{14.,71.,Edge},{16.,65.,Edge},{16.,55.,Belt}};
        for (int32 K=0;K<8;++K)
        {
            const FProfile& Row=Rows[K];
            const FProfile& A=Rows[FMath::Max(0,K-1)];
            const FProfile& B=Rows[FMath::Min(7,K+1)];
            for (int32 I=0;I<Sides;++I)
            {
                const double Angle=LeadTau*I/Sides;
                const double C=FMath::Cos(Angle),S=FMath::Sin(Angle);
                const FVector Out(C,S,0.);
                Add(FVector(C*Row.Radius,S*(Row.Radius+7.),Row.Offset),
                    (Out*(B.Offset-A.Offset)-Up*(B.Radius-A.Radius)).GetSafeNormal(),Row.Tint);
            }
            if (K) Join(Sides);
        }
        if (Mode==0)
        {
            // Three intertwined cords cross above and below one another.
            const FColor Hemp[]={FColor(237,182,89),FColor(186,113,49),FColor(255,222,144)};
            for (int32 K=0;K<3;++K)
            for (int32 I=0;I<=108;++I)
            {
                const double A=LeadTau*I/108.,Twist=A*9.+LeadTau*K/3.;
                const double C=FMath::Cos(A),S=FMath::Sin(A);
                const FVector Out(C,S,0.);
                const FVector Base=FVector(C*69.,S*76.,0.)+Out*(3.*FMath::Cos(Twist))+Up*(8.*FMath::Sin(Twist));
                for (int32 J=0;J<6;++J)
                {
                    const double B=LeadTau*J/6.;
                    const FVector Radial=Out*FMath::Cos(B)-Up*FMath::Sin(B);
                    Add(Base+Radial*4.8,Radial,Hemp[K]);
                }
                if (I) Join(6);
            }
        }
        else if (Mode==1)
        {
            const FColor Pearl(255,221,192),Petal(255,150,149),Rose(236,85,111);
            for (int32 I=0;I<24;++I)
            {
                const double A=LeadTau*I/24.;
                const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector Base=Out*67.+FVector(0,7.*Out.Y,(I%2 ? 2. : -2.));
                Turn(Base,Out,{{-7.,11.,Rose},{0.,15.,I%2 ? Petal : Rose},
                    {8.,13.,Petal},{13.,7.,I%2 ? Pearl : Petal},{14.,.1,Pearl}},9);
            }
        }
        else
        {
            for (int32 I=0;I<24;++I)
            {
                const double A=LeadTau*I/24.;
                const FVector Out(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector Base=Out*69.+FVector(0,7.*Out.Y,0);
                if (I%2) Spike(Base,(Out+Up*.13).GetSafeNormal(),27.);
                else Turn(Base,Out,{{-2.,5.,LeadBronze},{1.,5.,LeadBrass},{4.,3.,LeadGold},{5.,.1,LeadBrass}},8);
            }
        }
        // An enamel inset framed by two concentric brass lips.
        const FColor Inset=Mode==0 ? FColor(32,140,146) : Mode==1 ? FColor(235,66,103) : FColor(175,28,21);
        Turn(FVector(77.,0.,-4.),FVector::ForwardVector,{{-11.,14.,LeadBronze},{2.,16.,LeadBrass},
            {5.,14.,LeadGold},{5.5,11.,LeadBronze},{6.,10.,Inset},{9.,5.,Inset},{10.,.15,LeadGold}},16);
    }

    void Cord(const FIslandGrid& Grid,FVector Start,FVector End,FVector Lag,const FEdenCalf& C,
        TArray<FVector>& Path)
    {
        constexpr int32 Steps=96,Sides=15;
        const FVector Up=FVector::UpVector;
        const FVector D=End-Start;
        const int32 Mode=C.Mode;
        // A returning animal can be on the other side of a wall. Guide the
        // long section along the same outdoor turns as its walking route.
        TArray<FVector,TInlineAllocator<16>> Guide;
        Guide.Add(Start);
        if (C.Anchor>=0 && C.Lead->Returning)
        {
            for (int32 I=C.Waypoint;I+1<C.Path.Num();++I)
            {
                const FVector Pivot=C.Path[I]+Up*275.;
                if (FVector::Dist2D(Pivot,Guide.Last())>150.) Guide.Add(Pivot);
            }
        }
        Guide.Add(End);
        double Span=0;
        for (int32 I=1;I<Guide.Num();++I) Span+=FVector::Dist(Guide[I-1],Guide[I]);
        const double Radius=(Mode==1 ? 10. : 7.)*FEdenCalf::Scale*FMath::Clamp(Span/210.,.58,1.);
        const double Slack=FMath::Max(0.,C.Lead->Length-Span);
        const double Drop=C.Holding() ? FMath::Min(190.,D.Size2D()*.16) :
            FMath::Min(315.,FMath::Sqrt(.375*Span*Slack))*(1.-C.Tension);
        const FVector Side=(Up^D).GetSafeNormal();
        const FVector Drift=Lag.GetClampedToMaxSize(FMath::Min(Span*.22,250.));
        Path.SetNumUninitialized(Steps+1);
        int32 Segment=1;
        double Run=0, Part=FVector::Dist(Guide[0],Guide[1]);
        for (int32 I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            const double Weight=4.*T*(1.-T);
            while (Run+Part<T*Span && Segment<Guide.Num()-1)
            {
                Run+=Part;
                ++Segment;
                Part=FVector::Dist(Guide[Segment-1],Guide[Segment]);
            }
            const double Sway=.06*Drop*FMath::Sin(2.4*C.Time-4.*T);
            const double U=FMath::Clamp((T*Span-Run)/FMath::Max(.001,Part),0.,1.);
            FVector Point=FMath::Lerp(Guide[Segment-1],Guide[Segment],U)+Weight*(Drift*T+Side*Sway-Up*Drop);
            const FVector2D XY=Grid.SourceXY(Point);
            const double Floor=100.*FMath::Max(Grid.Sea,Grid.Ground(XY.X,XY.Y));
            Point.Z=FMath::Max(Point.Z,Floor+Radius*(Mode==2 ? 2.8 : 1.25));
            Path[I]=Point;
        }
        // Transport the cross-section down the curve. A vertical drag must not flip the braid.
        FVector X=FVector::ZeroVector;
        const int32 Twists=FMath::Clamp(FMath::RoundToInt(Span/95.),2,11);
        for (int32 I=0;I<=Steps;++I)
        {
            const FVector Tangent=Path[FMath::Min(I+1,Steps)]-Path[FMath::Max(0,I-1)];
            const FVector Axis=Tangent.GetSafeNormal(1.e-8,Up);
            FVector Y;
            X-=Axis*(X|Axis);
            if (!X.Normalize()) Axis.FindBestAxisVectors(X,Y);
            Y=Axis^X;
            const double T=double(I)/Steps;
            const double Phase=LeadTau*T*Twists;
            for (int32 J=0;J<Sides;++J)
            {
                const double Angle=LeadTau*J/Sides;
                const FVector Out=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
                double R=Radius;
                FColor Paint;
                if (Mode==0)
                {
                    const double Twist=FMath::Cos(3.*(Angle-Phase));
                    R*=1.+.17*Twist;
                    Paint=Twist>.52 ? FColor(255,215,132) : Twist<-.58 ? FColor(149,83,32) : FColor(224,154,73);
                }
                else if (Mode==1)
                {
                    const double Curl=FMath::Cos(Phase*2.+Angle);
                    R*=1.+.16*Curl+.08*FMath::Sin(Angle*4.-Phase);
                    Paint=Curl>.45 ? FColor(255,206,188) : Curl<-.6 ? FColor(212,63,94) : FColor(255,135,150);
                }
                else
                {
                    Paint=J%5==0 ? FColor(203,64,43) : FColor(65,32,31);
                }
                Add(Path[I]+Out*R,Out,Paint);
            }
            if (I) Join(Sides);
        }

        if (Mode==2)
        {
            const double Length=FMath::Clamp(Span/40.,9.,21.);
            for (int32 I=4;I<Steps;I+=8)
            {
                const FVector Axis=(Path[I+1]-Path[I-1]).GetSafeNormal(1.e-8,Up);
                const FVector Dir=(Up^Axis).GetSafeNormal(1.e-8,FVector::RightVector);
                const FVector Out=FQuat(Axis,LeadTau*I/40.).RotateVector(Dir);
                Spike(Path[I]+Out*(Radius*.75),Out,Length);
                Spike(Path[I]-Out*(Radius*.75),-Out,Length);
            }
        }
        // The clipped end and a brass grip visually join the two moving anchors.
        for (const int32 I:{0,Steps})
        {
            const FVector Axis=(Path[I==0 ? 1 : Steps-1]-Path[I]).GetSafeNormal(1.e-8,Up);
            Turn(Path[I],Axis,{{-3.,.1,LeadBronze},{0.,Radius*1.6,LeadGold},{5.,Radius*1.6,LeadBronze},
                {8.,Radius*1.45,LeadBrass},{16.,Radius*1.45,LeadGold},{18.,Radius*1.02,LeadBronze}},12);
        }
    }
};

void FCalfLead::Draw(AEdenIsland& Island,const FEdenCalf& C,FVector End)
{
    const int32 Mode=C.Mode;
    const double Time=C.Time;
    if (!Geometry) Geometry=MakeShared<FCalfLeadGeometry>();
    if (!Collar.IsValid())
    {
        Collar=MakeLeadMesh(Island);
        CollarStyle=-1;
    }
    if (CollarStyle!=Mode)
    {
        Geometry->Band(Mode);
        Geometry->Submit(*Collar,true);
        CollarStyle=Mode;
    }
    const FQuat Facing(FVector::UpVector,FMath::DegreesToRadians(C.Yaw));
    const FQuat Rotation=Facing*C.ChestPose.GetRotation();
    const FVector Neck=C.Feet+Facing.RotateVector(C.ChestPose.TransformPosition(FVector(6.,0.,350.))*FEdenCalf::Scale);
    const double Pulse=1.+.075*FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(C.Switch,0.,1.));
    Collar->SetWorldTransform(FTransform(Rotation,Neck,FVector(Pulse,Pulse,1.)*FEdenCalf::Scale));

    // Swivel the clasp towards the hand so a lead passing behind cannot cut through the neck.
    const FVector Local=Rotation.UnrotateVector(End-Neck);
    const FVector Out=FVector(Local.X,Local.Y,0.).GetSafeNormal(1.e-8,FVector::ForwardVector);
    const FVector Start=Neck+Rotation.RotateVector(FVector(74.*Out.X*Pulse,81.*Out.Y*Pulse,-3.)*FEdenCalf::Scale);
    if (!C.Attached || C.Close || FVector::DistSquared(Start,End)<FMath::Square(32.))
    {
        Curve.Reset();
        if (Line.IsValid()) Line->SetVisibility(false);
        LastTime=-1.;
        return;
    }
    if (!Line.IsValid())
    {
        Line=MakeLeadMesh(Island);
        LineStyle=-1;
    }
    const double Dt=Time-LastTime;
    if (LastTime<0. || Dt<0. || Dt>.25) LaggedEnd=End;
    else LaggedEnd=FMath::Lerp(LaggedEnd,End,1.-FMath::Exp(-11.*Dt));
    LastTime=Time;
    Geometry->Cord(Island.Grid,Start,End,C.Holding() ? LaggedEnd-End : FVector::ZeroVector,C,Curve);
    Geometry->Submit(*Line,LineStyle!=Mode);
    LineStyle=Mode;
    Line->SetVisibility(true);
}

bool FCalfLead::Pick(FVector Eye,FVector Ray,double MaxDepth,double Tolerance,FVector& Hit,double& FromKnot) const
{
    bool Found=false;
    double Best=MaxDepth+8., Travel=0.;
    for (int32 I=Curve.Num()-1;I>0;--I)
    {
        const FVector A=Curve[I], Delta=Curve[I-1]-A;
        const FVector Across=Delta-Ray*(Delta|Ray);
        const double T=FMath::Clamp(((Eye-A)|Across)/FMath::Max(1.e-6,Across.SizeSquared()),0.,1.);
        const FVector Point=A+T*Delta;
        const double Depth=(Point-Eye)|Ray;
        if (Depth>0 && Depth<Best && FVector::DistSquared(Point,Eye+Ray*Depth)<FMath::Square(12.+Tolerance*Depth))
        {
            Found=true;
            Hit=Point;
            Best=Depth;
            FromKnot=Travel+T*Delta.Size();
        }
        Travel+=Delta.Size();
    }
    return Found;
}

void FCalfLead::Clear()
{
    if (Collar.IsValid()) Collar->DestroyComponent();
    if (Line.IsValid()) Line->DestroyComponent();
    Collar.Reset();
    Line.Reset();
    Geometry.Reset();
    CollarStyle=LineStyle=-1;
    LastTime=-1.;
}
