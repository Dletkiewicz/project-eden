#include "VillagerVisual.h"
#include "VillageSimulation.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace VillagerArt
{
// Colors are painted bytes. M_Grove converts these to linear space for negative U.
static FColor Tint(FColor C,double Factor)
{
    auto Scale=[Factor](uint8 V) { return uint8(FMath::Min(255.,Factor*V)); };
    return FColor(Scale(C.R),Scale(C.G),Scale(C.B));
}

static const FColor Leather(106,57,38), Sole(56,37,35), Brass(252,190,75), Linen(255,235,185);
static const FColor Shirts[]={{45,143,141},{187,67,48},{67,116,173},{210,130,38},
    {103,139,71},{125,79,148},{32,114,135},{170,68,88},{210,107,61}};
static const FColor HairColors[]={{65,38,27},{99,53,31},{149,70,37},{187,119,55},{226,164,76}};
static const FColor SkinColors[]={{154,88,60},{188,112,72},{219,143,94},{242,170,121},{255,193,142}};

struct FRing
{
    double Z,Rx,Ry;
    FColor Paint;
    double X=0;
};

// One streaming mesh for a distance band. Topology changes only with costume,
// action props and visible population. The common path updates vertices in place.
struct FBatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<int32> Indices;
    TArray<FIntPoint> Profiles,LastProfiles;
    TArray<FColor> Colors;
    TArray<int32> VisibleIds,PreviousIds;
    FVector Origin;
    FQuat Rotation;
    double Scale=1,LastTime=-1;
    int32 Level=0,Sides=12;

    void Submit(AActor& Owner)
    {
        if (P.IsEmpty())
        {
            if (Mesh.IsValid()) Mesh->SetVisibility(false);
            return;
        }
        const bool bNew=!Mesh.IsValid();
        if (bNew)
        {
            Mesh=NewObject<UProceduralMeshComponent>(&Owner,NAME_None,RF_Transient|RF_DuplicateTransient);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Level<2);
            Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Grove.M_Grove")));
        }
        Mesh->SetVisibility(true);
        if (UV.Num()!=P.Num()) UV.Init(FVector2D(-1.,0.),P.Num());
        if (bNew || Profiles!=LastProfiles)
        {
            BuildIndices();
            Mesh->CreateMeshSection(0,P,Indices,N,UV,Colors,{},false);
            Swap(LastProfiles,Profiles);
        }
        else Mesh->UpdateMeshSection(0,P,N,UV,Colors,{});
        if (bNew) Mesh->RegisterComponent();
    }

    void Clear()
    {
        P.Reset();
        N.Reset();
        Colors.Reset();
        Profiles.Reset();
    }

    void Triangle(int32 A,int32 B,int32 C)
    {
        Indices.Add(A);
        Indices.Add(B);
        Indices.Add(C);
    }

    // Two integers per surface describe the entire index buffer. An animation
    // can deform every vertex without paying to rebuild and compare triangles.
    void BuildIndices()
    {
        Indices.Reset(P.Num()*6);
        int32 First=0;
        for (const FIntPoint& Profile:Profiles)
        {
            const int32 Count=Profile.X,Rows=Profile.Y;
            for (int32 Row=1;Row<Rows;++Row)
            {
                const int32 Start=First+Row*Count;
                for (int32 I=0;I<Count;++I)
                {
                    const int32 L=Start+I,M=Start+(I+1)%Count;
                    Triangle(L-Count,L,M-Count);
                    Triangle(M-Count,L,M);
                }
            }
            const int32 Last=First+(Rows-1)*Count;
            for (int32 I=1;I<Count-1;++I)
            {
                Triangle(First,First+I,First+I+1);
                Triangle(Last,Last+I+1,Last+I);
            }
            First+=Rows*Count;
        }
    }

    // Local right-handed XY section, rings ordered from foot to crown.
    void Lathe(FVector Base,FQuat Pose,std::initializer_list<FRing> Rings,int32 Count)
    {
        const FQuat Frame=Rotation*Pose;
        const FVector Center=Origin+Rotation.RotateVector(Base*Scale);
        const FVector X=Frame.GetAxisX(),Y=Frame.GetAxisY(),Z=Frame.GetAxisZ();
        const int32 Rows=int32(Rings.size());
        Profiles.Emplace(Count,Rows);
        const int32 First=P.AddUninitialized(Rows*Count);
        N.AddUninitialized(Rows*Count);
        Colors.AddUninitialized(Rows*Count);
        const FRing* R=Rings.begin();
        struct FTable
        {
            FVector2D V[15][14];
            FTable()
            {
                for (int32 K=3; K<=14; ++K)
                    for (int32 I=0; I<K; ++I)
                        V[K][I]=FVector2D(FMath::Cos(2.*PI*I/K),FMath::Sin(2.*PI*I/K));
            }
        };
        static const FTable Table;
        for (int32 Row=0; Row<Rows; ++Row)
        {
            const FRing& A=R[FMath::Max(0,Row-1)];
            const FRing& B=R[FMath::Min(Rows-1,Row+1)];
            const FRing& C=R[Row];
            const FVector Pivot=Center+(Z*C.Z+X*C.X)*Scale;
            const double Inv=1./FMath::Max(.001,B.Z-A.Z);
            const int32 Start=First+Row*Count;
            for (int32 I=0; I<Count; ++I)
            {
                const FVector2D U=Table.V[Count][I];
                P[Start+I]=Pivot+(X*(U.X*C.Rx)+Y*(U.Y*C.Ry))*Scale;
                const double Nx=U.X*C.Ry,Ny=U.Y*C.Rx;
                const double Nz=-Inv*(Nx*(U.X*(B.Rx-A.Rx)+B.X-A.X)+Ny*U.Y*(B.Ry-A.Ry));
                N[Start+I]=(X*Nx+Y*Ny+Z*Nz).GetSafeNormal();
                Colors[Start+I]=C.Paint;
            }
        }
    }

    void Oval(FVector At,FVector Radius,FColor Paint,FQuat Pose=FQuat::Identity,int32 Count=0)
    {
        if (!Count) Count=Sides;
        const double X=Radius.X,Y=Radius.Y,Z=Radius.Z;
        const FColor Shade=Tint(Paint,.8);
        if (Count>=8)
            Lathe(At,Pose,{{-Z,.23*X,.23*Y,Shade},{-.70*Z,.72*X,.72*Y,Shade},
                {0,X,Y,Paint},{.7*Z,.72*X,.72*Y,Paint},{Z,.24*X,.24*Y,Paint}},Count);
        else
            Lathe(At,Pose,{{-Z,.36*X,.36*Y,Shade},{0,X,Y,Paint},{Z,.36*X,.36*Y,Paint}},Count);
    }

    // Tapered sleeve, boot, tool handle or strand. The joint overlaps the
    // adjacent bone so the silhouette stays closed throughout the IK bend.
    void Bone(FVector A,FVector B,double Start,double End,FColor Paint,int32 Count=0)
    {
        const FVector Axis=B-A;
        const double L=Axis.Size();
        const FQuat Pose=FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal());
        const FColor Shade=Tint(Paint,.87);
        if (!Count) Count=Sides;
        if (Count>=8)
            Lathe(A,Pose,{{-.50*Start,.53*Start,.53*Start,Shade},{L*.10,Start,Start,Paint},
                {L*.68,Start*.4+End*.6,Start*.4+End*.6,Paint},{L,End,End,Shade},
                {L+.45*End,.60*End,.60*End,Shade}},Count);
        else Lathe(A,Pose,{{-.28*Start,Start,Start,Paint},{L+.26*End,End,End,Shade}},Count);
    }
};

// For equal segments the mid-joint lies in a plane normal to the reach.
static FVector Joint(FVector A,FVector B,double BoneLength,FVector Hint)
{
    const FVector Reach=B-A;
    const FVector Axis=Reach.GetSafeNormal();
    const FVector Bend=(Hint-Axis*(Hint|Axis)).GetSafeNormal();
    return (A+B)*.5+Bend*FMath::Sqrt(FMath::Max(0.,BoneLength*BoneLength-Reach.SizeSquared()*.25));
}

static FQuat BendY(double Angle)
{
    return FQuat(FVector::RightVector,Angle);
}

static void Head(FBatch& G,const FVillager& V,FVector Neck,FQuat Spine,FColor Skin,FColor Hair,
    FColor Scarf,double T,double Tilt,double Turn)
{
    const bool bChild=V.Life==EVillageLife::Child;
    const bool bClose=G.Level==0;
    const double Size=bChild ? FMath::Lerp(1.02,.76,FMath::Clamp(double(V.Age)/18.,0.,1.)) : .735;
    const FQuat Face=Spine*FQuat(FVector::UpVector,Turn)*BendY(Tilt);
    const FVector Center=Neck+Face.RotateVector(FVector(2,0,15*Size+5.5));
    const double SavedScale=G.Scale;
    const FVector SavedOrigin=G.Origin;
    const FQuat SavedRotation=G.Rotation;
    G.Origin+=G.Rotation.RotateVector(Center*SavedScale);
    G.Scale*=Size;
    G.Rotation*=Face;
    const FColor Cheek=Tint(Skin,.90),Highlight=Tint(Hair,1.12);
    const FVector C=FVector::ZeroVector;
    const FQuat I=FQuat::Identity;
    const int32 Style=V.Style%4;
    if (bClose)
    {
        G.Lathe(C,I,{{-19,4,5,Cheek,7},{-17,8,9,Cheek,5},{-12,11.8,12,Skin,2.4},
            {-7,14,14.4,Skin,1},{-4,15,15,Skin},{0,14.6,15,Skin},
            {4,15.2,15.5,Skin},{11,13,14,Skin,-1},{16,7,9,Cheek,-1}},14);
        const FColor Ink(43,27,25);
        const double Blink=FMath::Clamp(FMath::Abs(FMath::Fmod(T+V.Phase*3.,4.7)-2.)*12.,.06,1.);
        for (double S:{-1.,1.})
        {
            G.Oval(FVector(-1,S*15,-4),FVector(3.1,2.7,4.4),Cheek,I,7);
            G.Oval(FVector(1,S*17,-4),FVector(1.4,1.2,2.5),Tint(Cheek,.8),I,6);
            const FQuat Slant(FVector::UpVector,S*.34);
            const double Eye=bChild ? 1.12 : 1.;
            const double Lid=Eye*Blink;
            const double Gaze=.34*FMath::Sin(T*.83);
            G.Oval(FVector(13.54,S*5.95,-1.7),FVector(.72,2.68,1.14*Lid),FColor(201,182,155),Slant,10);
            G.Oval(FVector(14.06,S*5.85+Gaze,-1.67),FVector(.39,1.28,1.12*Lid),Ink,Slant,9);
            G.Oval(FVector(14.41,S*5.85+Gaze-.3,-1.67+.55*Lid),FVector(.2,.3,.3*Lid),Linen,Slant,6);
            G.Bone(FVector(14.55,S*3.6,-1.7),FVector(14.04,S*5.9,-1.7+1.12*Lid),.23,.38,Tint(Cheek,.63),6);
            G.Bone(FVector(14.04,S*5.9,-1.7+1.12*Lid),FVector(12.32,S*8.46,-1.6),.38,.22,Tint(Cheek,.59),6);
            const FColor Brow=Tint(Hair,.68);
            G.Bone(FVector(14.9,S*3.,1.3),FVector(13.55,S*6.6,2.2),.68,.78,Brow,7);
            G.Bone(FVector(13.55,S*6.6,2.2),FVector(11.45,S*9.7,1.5),.75,.28,Brow,7);
            G.Bone(FVector(14.65,0,-11.2),FVector(13.85,S*3.65,-10.9),.48,.24,Tint(Cheek,.67),6);
        }
        G.Lathe(C,I,{{-8.3,1.5,1.7,Cheek,15},{-6.7,2.1,2.3,Skin,16.3},
            {-5.6,2.,1.8,Skin,16.4},{-.6,1.15,1.25,Skin,14.65},{1.6,.8,1.,Skin,14.}},10);
    }
    else
    {
        G.Lathe(C,I,{{-18,8,9,Cheek,4},{-6,15,15,Skin},{6,15,15,Skin},{15,9,10,Skin}},G.Sides);
        if (G.Level==1)
            for (double S:{-1.,1.})
                G.Bone(FVector(14.6,S*4,-1),FVector(12.7,S*8,-1),1.1,.7,Tint(Cheek,.43),5);
    }
    // Fitted nape, domed crown and side-parted fringe.
    if (bClose)
    {
        G.Lathe(C,I,{{-12,5,9,Hair,-9},{-4,9,16.3,Hair,-7},{3.6,12.8,16.9,Hair,-4.1},
            {7.4,16,17.4,Hair},{14,14.4,15.4,Highlight,-1},{19,9.3,10,Highlight,-2},
            {21,3.7,4.4,Hair,-2}},14);
        const double Side=Style%2 ? 1. : -1.;
        for (int32 Lock=0; Lock<4; ++Lock)
        {
            const double D=Lock-1.5;
            G.Oval(FVector(10.5-D*D*1.23,Side*(D*5.1-.6),12.7-D*(Style<2 ? 1.8 : .65)),FVector(4.8,5.9,6.65-D*.5),
                Tint(Hair,1.02+Lock*.035),FQuat(FVector::ForwardVector,Side*.91)*BendY(-.46),9);
        }
        for (double S:{-1.,1.})
            G.Bone(FVector(7,S*13,8),FVector(5,S*14,-2),4.,2.,Hair,8);
    }
    else G.Oval(FVector(-3,0,9),FVector(17,17,12),Hair,I,G.Sides);
    if (V.bFemale)
    {
        const bool bBun=Style==0 || Style==3;
        const FVector Tie(-15,0,bBun ? 12 : -6);
        G.Oval(Tie,FVector(7,9,7),Scarf,I,G.Sides);
        if (bBun)
            G.Oval(FVector(-18,0,15),FVector(10,11,11),Hair,I,G.Sides);
        else
        {
            const FVector Tail(-20,2.*FMath::Sin(T*2.6),Style==1 ? -23. : -31.);
            G.Bone(Tie,Tail,7.,4.,Highlight);
            if (bClose) G.Oval(Tail,FVector(4.5,4.5,3.),Scarf,I,7);
        }
        if (bClose && !bChild)
            for (double S:{-1.,1.}) G.Oval(FVector(1,S*17,-9),FVector(1.4,1.4,1.9),Brass,I,6);
    }
    else if (!bChild && Style!=0 && G.Level<2)
    {
        if (Style>=2)
        {
            G.Lathe(C,I,{{Style==3 ? -28. : -22.,4,5,Hair,6},{-17,11,12,Highlight,4},
                {-12,13,14.4,Hair,2},{-8,9,14.8,Hair,-1}},G.Sides);
            for (double S:{-1.,1.}) G.Bone(FVector(4,S*13,-11),FVector(3,S*14,-1),3.,1.4,Hair);
        }
        for (double S:{-1.,1.}) G.Bone(FVector(16,0,-8.7),FVector(13,S*7,-11),1.9,1.25,Highlight,7);
    }
    G.Origin=SavedOrigin;
    G.Scale=SavedScale;
    G.Rotation=SavedRotation;
}


static void Arm(FBatch& G,FVector Shoulder,FVector Palm,double S,FColor Shirt,FColor Skin,bool bGrip)
{
    const FVector Elbow=Joint(Shoulder,Palm,31.5,FVector(-.87,S*.22,-.88));
    const FVector Along=(Palm-Elbow).GetSafeNormal();
    const FVector Wrist=Palm-Along*6.;
    const FVector Hem=FMath::Lerp(Shoulder,Elbow,.72);
    G.Bone(Shoulder,Hem,8.25,7.35,Shirt);
    G.Bone(Hem,Elbow,5.9,5.5,Skin);
    G.Bone(Elbow,Wrist,5.65,3.65,Skin);
    if (G.Level==0)
    {
        G.Bone(Hem+FVector(0,0,.4),FMath::Lerp(Hem,Elbow,.38),7.65,7.2,Linen,9);
        G.Bone(FMath::Lerp(Elbow,Wrist,.78),Wrist,4.6,4.2,Leather,9);
    }
    const FQuat Hand=FQuat::FindBetweenNormals(-FVector::UpVector,Along);
    G.Oval(Palm,FVector(4.8,3.3,7.2),Skin,Hand,G.Level==0 ? 9 : 5);
    if (G.Level!=0) return;
    auto Tip=[&](double X,double Y,double Z) { return Palm+Hand.RotateVector(FVector(X,Y*S,Z)*.83); };
    G.Bone(Tip(4,0,2),Tip(7,-2,-2),1.9,1.6,Skin,7);
    G.Bone(Tip(7,-2,-2),Tip(6,-4,-5),1.6,1.25,Skin,6);
    for (int32 K=0; K<4; ++K)
    {
        const double X=3.72-2.48*K;
        const double Z=(K==3 ? -9.1 : -11.)+.4*FMath::Abs(K-1);
        G.Bone(Tip(X,0,-3.6),Tip(X,-1.,Z),1.19,1.04,Skin,6);
        G.Bone(Tip(X,-1.,Z),Tip(X,-(bGrip ? 4.7 : 2.85),Z-(bGrip ? 1.65 : 3.2)),1.04,.89,Skin,6);
    }
}

static void Satchel(FBatch& G,FVector At,EVillageResource Cargo)
{
    const FQuat I=FQuat::Identity;
    if (Cargo==EVillageResource::Wood)
    {
        for (int32 K=0; K<3; ++K)
        {
            const FVector Offset=At+FVector(K==2 ? 0. : K ? 7. : -7.,0,K==2 ? 9. : -2.);
            const FVector Side(0,32+K*2,0);
            G.Bone(Offset-Side,Offset+Side,7.3,7.,K==2 ? Leather : FColor(146,82,42));
            if (G.Level<2)
                for (double S:{-1.,1.})
                    G.Oval(Offset+Side*S+FVector(0,3.8*S,0),FVector(6.1,1.1,6.1),FColor(237,174,94),I,7);
        }
        if (G.Level<2)
            for (double S:{-1.,1.})
                G.Bone(At+FVector(0,S*18,1),At+FVector(0,S*21,1),14.,14.,Linen,7);
    }
    else
    {
        const FColor Reed(191,115,52);
        G.Lathe(At,I,{{-13,11,14,Leather},{3,14,19,Reed},{7,15,20,Brass},{9,15,20,Reed}},G.Sides);
        for (int32 K=0; K<5; ++K)
        {
            const double Angle=K*2.*PI/5;
            G.Oval(At+FVector(7*FMath::Cos(Angle),10*FMath::Sin(Angle),9.5+K%2),
                FVector(6.2,6.3,6.6),K%2 ? FColor(227,74,38) : FColor(242,192,60),I,6);
        }
    }
}

static void Figure(FBatch& G,const FVillager& V,FVector At,double Time,float Alpha)
{
    using ETask=EVillageTask;
    using EState=EVillageState;
    const bool bClose=G.Level==0,bDetail=G.Level<2;
    const bool bChild=V.Life==EVillageLife::Child,bOld=V.Life==EVillageLife::Elder;
    const bool bMoving=V.State==EState::Moving;
    const bool bWorking=V.State==EState::Working;
    const bool bSleep=bWorking && V.Task==ETask::Sleep;
    const bool bSit=bWorking && V.Task==ETask::Rest;
    const bool bChop=bWorking && V.Task==ETask::Chop;
    const bool bHarvest=bWorking && V.Task==ETask::Harvest;
    const bool bFish=bWorking && V.Task==ETask::Fish;
    const bool bEating=bWorking && V.Task==ETask::Eat;
    const bool bTalk=bWorking && (V.Task==ETask::Social || V.Task==ETask::Family || V.Task==ETask::Care);
    const bool bCarry=V.Cargo!=EVillageResource::None;
    const bool bLoading=V.State==EState::Pickup || V.State==EState::Putdown;
    const bool bHeld=V.bHeld;
    const FColor Skin=SkinColors[FMath::Clamp(int32(V.Skin*5),0,4)];
    const FColor Hair=bOld ? FColor(209,197,173) : HairColors[FMath::Clamp(int32(V.Hair*5),0,4)];
    const FColor Shirt=Shirts[FMath::Abs(V.Style)%UE_ARRAY_COUNT(Shirts)];
    const FColor Trouser=(V.Style%2) ? FColor(67,63,78) : FColor(83,68,57);
    const FColor Scarf=(V.Style%3) ? Linen : Brass;
    const FQuat I=FQuat::Identity;
    const double Size=V.Height*(bChild ? FMath::Clamp(.57+.023*V.Age,.57,.99) : 1.);
    const double Width=V.Build*(V.bFemale ? .95 : 1.);
    G.Scale=Size;
    G.Origin=At;
    G.Rotation=FQuat(FVector::UpVector,FMath::DegreesToRadians(double(V.Yaw)));
    if (bSleep)
    {
        G.Origin+=G.Rotation.RotateVector(FVector(80,0,21)*Size);
        G.Rotation*=BendY(-.5*PI);
    }

    const double T=Time*(.93+.14*V.Phase)+V.Phase*2.*PI;
    const double Run=bMoving ? FMath::SmoothStep(208.,320.,double(V.Speed)) : 0.;
    const double Travel=V.Travel-(1.-Alpha)*FVector::Dist2D(V.Previous,V.Position);
    // Recomputing a stride from instantaneous speed would rephase an entire
    // lifetime of travel whenever the walker slows down at a corner.
    const double Stride=V.Height*(bChild ? 85. : 120.);
    const double Cycle=Travel/Stride+V.Phase;
    const double Swing=bMoving ? FMath::Cos(2.*PI*Cycle) : 0.;
    const double Breath=FMath::Sin(2.45*T);
    const double Bob=bMoving ? (2.1+2.*Run)*FMath::Cos(4.*PI*Cycle) : 0.;
    const double Hoist=bLoading ? FMath::Sin(PI*FMath::Clamp(double(V.Remaining)/.75,0.,1.)) : 0.;
    const double Hew=bChop ? FMath::Square(.5+.5*FMath::Cos(5.25*T)) : 0.;
    const double Reap=bHarvest ? .56+.41*FMath::Sin(4.5*T) : 0.;
    // Alternate the supporting foot on every upward beat. Feet settle
    // together for the bow, while the arms close in front of the chest.
    const double Beat=1.3*Time+.4*V.Phase;
    const double Weight=V.bPraying ? FMath::Cos(Beat-PI*.25) : 0.;
    const double Sway=V.bPraying ? 7.*Weight : bMoving ? 1.65*FMath::Sin(2.*PI*Cycle) : FMath::Sin(T*.83)*.92;
    const double Praise=V.bPraying ? FMath::SmoothStep(.04,.96,Weight*Weight) : 0.;
    const double Bow=V.bPraying ? 1.-Praise : 0.;
    const double Lean=bHeld ? -.06 : (bOld ? .15 : .025)+.17*Run+.52*Hew+.62*Reap+.76*Hoist+.52*Bow-.14*Praise;
    const FVector Hips(-8.*Hoist-5.*Reap-6.*Bow, Sway, (bSit ? 32. : 85.8)-Bob-21.*Hoist-11.*Reap-15.*Bow);
    const FQuat Spine=FQuat(FVector::UpVector,-.105*Swing+.18*Hew+.14*Weight)*BendY(Lean)
        *FQuat(FVector::ForwardVector,Sway*.014);
    auto Body=[&](double X,double Y,double Z) { return Hips+Spine.RotateVector(FVector(X,Y,Z)); };
    const double Chest=48.+Breath*.62;
    const FVector Neck=Body(0,0,Chest+5);

    for (double S:{-1.,1.})
    {
        // Each foot is planted for half of a stride. Distance, rather than a
        // fixed timer, advances the stance phase at exactly the walk speed.
        const double Phase=FMath::Frac(Cycle+2.+(S>0 ? .5 : 0.));
        const double U=Phase<.5 ? Phase*2. : 2.*Phase-1.;
        const double Lift=bMoving && Phase>=.5 ? FMath::Square(FMath::Sin(PI*U)) : 0.;
        const double X=bMoving ? (Phase<.5 ? .5-U : FMath::SmoothStep(0.,1.,U)-.5)*.5*Stride/Size : S*3.;
        FVector Ankle(X,9.*S,10.+Lift*(10.+Run*9.));
        if (V.bPraying)
        {
            const double StepUp=FMath::SmoothStep(.35,1.,-S*Weight);
            Ankle=FVector(3.+StepUp*12.,S*(12.+StepUp*8.),10.+StepUp*15.);
        }
        if (bHeld) Ankle=FVector(-17+S*FMath::Sin(T*4.)*12,15*S,22+S*FMath::Cos(T*4.)*5);
        if (bSit) Ankle=FVector(58.,S*15.,10.);
        const FVector Hip=Hips+FVector(0,S*10.*Width,0);
        const FVector Knee=Joint(Hip,Ankle,39.4,FVector(1.,S*.12,0));
        G.Bone(Hip,Knee,10.2*Width,6.8*Width,Trouser);
        G.Bone(Knee,Ankle,6.8*Width,4.9*Width,Trouser);
        const FVector Cuff=FMath::Lerp(Ankle,Knee,.48);
        if (bDetail)
        {
            G.Bone(Ankle,Cuff,6.15,7.4,Leather);
            if (bClose) G.Bone(FMath::Lerp(Ankle,Knee,.40),Cuff,7.8,8.1,Tint(Leather,1.42),7);
        }
        const FQuat Boot=FQuat(FVector::UpVector,S*.1)*BendY(.4*Lift+(bHeld ? .52 : 0.));
        const FVector Heel=Ankle+Boot.RotateVector(FVector(4.8,0,-4));
        G.Oval(Heel,FVector(13.,6.5,6.3),Leather,Boot,G.Sides);
        if (bClose)
            G.Lathe(Heel,Boot,{{-6.,12.8,6.4,Sole},{-3.7,13.35,6.7,Sole}},10);
    }

    const double W=Width*.91;
    const FColor Shadow=Tint(Shirt,.7);
    const double Hem=V.bFemale && !bChild ? -23. : -12.;
    if (bDetail)
    {
        G.Lathe(Hips,Spine,{{Hem,19*W,27*W,Shadow},{Hem+3.,19.5*W,27.5*W,Shirt},
            {4,15*W,21*W,Shirt},{13,13*W,18*W,Shadow},{27,14*W,20*W,Shirt},
            {Chest-9,16*W,23*W,Shirt},{Chest,11*W,21*W,Tint(Shirt,1.09)},{Chest+3,8,11,Shirt}},G.Sides);
        G.Lathe(Hips,Spine,{{8,15.2*W,21*W,Leather},{14,14.4*W,20.*W,Sole}},G.Sides);
        G.Bone(Body(0,0,Chest),Body(0,0,Chest+14),6.8,6.4,Skin);
        G.Lathe(Hips,Spine,{{Chest-3,13.7*W,19.*W,Scarf},{Chest+2,11.8*W,16.*W,Scarf},{Chest+6,10,12,Scarf}},G.Sides);
        if (bClose)
        {
            G.Lathe(Hips,Spine,{{Hem+1.,19.45*W,27.45*W,Scarf},{Hem+3,19.86*W,27.86*W,Scarf}},G.Sides);
            G.Oval(Body(15*W,0,11),FVector(1.7,4.8,3.85),Brass,Spine,7);
            G.Oval(Body(6*W,19*W,6),FVector(7.,6.,8.8),Leather,Spine,8);
            G.Oval(Body(11.5*W,21*W,8),FVector(1.6,1.7,1.7),Brass,Spine,6);
            G.Bone(Body(13*W,-5,Chest-2),Body(16*W,1,Chest-12),3.,1.5,Scarf,7);
            G.Oval(Body(13.5*W,-5,Chest-2),FVector(2.4,2.4,2.4),Brass,Spine,7);
        }
    }
    else
        G.Lathe(Hips,Spine,{{Hem,20*W,27*W,Shadow},{10,15*W,19*W,Shadow},
            {Chest-7.,17*W,26*W,Shirt},{Chest+5,10,12,Scarf}},5);
    const double Look=V.Reaction>0 ? -.27*FMath::Clamp(double(V.Reaction)*2,0.,1.) : 0.;
    Head(G,V,Neck,Spine,Skin,Hair,Scarf,T,Look-.48*Lean+.024*Breath+.38*Bow-.4*Praise+(bTalk ? .095*FMath::Sin(5*T) : 0.),
        .085*Swing+.14*FMath::Sin(.82*T)+.045*FMath::Cos(1.9*T));

    // Both arms solve to the same moving tool or parcel, independent of stride.
    const FVector Bundle=Hips+FVector(38.+Hoist*13.,0.,16.-Hoist*41.);
    const FColor Iron(156,178,180),Edge(219,232,213),Handle(163,98,51);
    if (bCarry) Satchel(G,Bundle,V.Cargo);
    const FQuat AxePose=bChop ? BendY(.11+1.94*Hew) : I;
    const FVector AxeAxis=AxePose.GetAxisZ();
    const FVector AxeGrip(36.+Hew*25.,9.,143.-Hew*55.);
    if (bChop)
    {
        const FVector Bit=AxeGrip+AxeAxis*50.;
        G.Bone(AxeGrip-AxeAxis*22.,Bit+AxeAxis*4.,2.8,2.1,Handle,7);
        G.Lathe(Bit,AxePose*BendY(.5*PI),{{-6,5,4,Iron},{3,6,4,Iron},
            {14,10,1.5,Iron},{17,11,.5,Edge}},8);
    }
    const double Haul=bFish ? FMath::Square(.5+.5*FMath::Sin(1.6*T)) : 0.;
    const FVector RodGrip=Body(37.,5.,22.+Haul*9.);
    const FVector RodAxis=bFish ? BendY(1.16-.58*Haul).GetAxisZ() : FVector::UpVector;
    if (bFish)
    {
        const FVector Tip=RodGrip+RodAxis*177.;
        G.Bone(RodGrip-RodAxis*22.,Tip,2.3,.74,Handle,6);
        if (bDetail)
        {
            G.Bone(RodGrip+RodAxis*16.,RodGrip+RodAxis*21.,2.4,2.4,Linen,6);
            G.Bone(Tip,FVector(268.,9.,-5.),.32,.22,Linen,4);
        }
    }

    for (double S:{-1.,1.})
    {
        const FVector Shoulder=Body(0.,S*23.*W,Chest-6.);
        // The arm opposite the forward foot reaches ahead.
        const double SwingArm=-S*Swing;
        FVector Palm=Shoulder+FVector(6.-SwingArm*(21.+13.*Run)+1.4*Breath,
            S*(6.5+1.1*Breath),-60.5+6.*SwingArm*SwingArm+15.*Run);
        if (bCarry || bLoading)
            Palm=Bundle+FVector(-1.,S*(V.Cargo==EVillageResource::Wood ? 24. : 17.),-7.);
        else if (bHeld)
            Palm=Shoulder+FVector(7.+S*FMath::Sin(2.*T)*4.,S*46.,-7.+S*FMath::Cos(3.*T)*8.);
        else if (V.bPraying) Palm=Body(30.-7.*Praise,S*(4.+39.*Praise),Chest-3.+47.*Praise);
        else if (bChop) Palm=AxeGrip+AxeAxis*(S*10.);
        else if (bFish) Palm=RodGrip-RodAxis*(S*10.);
        else if (bHarvest)
        {
            Palm=Hips+FVector(44.+Reap*17.,S*17.+14.*FMath::Sin(4.5*T),10.-37.*Reap);
            if (S>0)
            {
                const FVector Hook=Palm+FVector(11,0,-13);
                G.Bone(Palm+FVector(-6,0,6),Hook,2.6,2.,Handle,6);
                FVector Prev=Hook;
                for (int32 K=1; K<=5; ++K)
                {
                    const double A=PI*K/5.;
                    const FVector Next=Hook+FVector(11.*FMath::Sin(A),11.*(FMath::Cos(A)-1.),-2.*K);
                    G.Bone(Prev,Next,2.,K==5 ? .45 : 2.,Edge,5);
                    Prev=Next;
                }
            }
        }
        else if (bEating && S>0)
        {
            const double Bite=FMath::SmoothStep(.1,.9,.5+.5*FMath::Sin(3.*T));
            Palm=Body(35.-Bite*11.,16.-Bite*13.,24.+Bite*30.);
            G.Oval(Palm+FVector(-1,-5,5),FVector(5.5,5.5,6.),FColor(210,69,39),I,8);
        }
        else if (bSit) Palm=Hips+FVector(36.,S*17.,14.);
        else if (bSleep) Palm=Body(19.,S*6.,16.);
        else if (bTalk && S==(V.Style%2 ? 1. : -1.))
            Palm=Body(35.+3.*Breath,S*29.,22.+8.*FMath::Sin(3.6*T));
        Arm(G,Shoulder,Palm,S,Shirt,Skin,bCarry || bChop || bFish || bEating || bHarvest);
    }
}
}

struct FVillagerBatches
{
    VillagerArt::FBatch Bands[3];
    FVillagerBatches()
    {
        for (int32 K=0;K<3;++K)
        {
            Bands[K].Level=K;
            Bands[K].Sides=K==0 ? 14 : K==1 ? 7 : 5;
        }
    }
};

void FVillagerVisual::Draw(AActor& Owner,const TArray<FVillager>& People,
    FVector Eye,FVector Forward,double Time,float Alpha)
{
    if (!Batches) Batches=MakeShared<FVillagerBatches>();
    Visible=0;
    for (auto& G:Batches->Bands) G.VisibleIds.Reset();
    for (int32 I=0;I<People.Num();++I)
    {
        const FVillager& V=People[I];
        if (!V.bAlive) continue;
        const FVector Offset=V.Position+FVector(0,0,80)-Eye;
        const double Distance=Offset.Size();
        // Leave a margin for the animated limbs, fishing rod and widescreen FOV.
        if (!V.bHeld && (Distance>30000. || (Offset|Forward)<Distance*.64-300.)) continue;
        const int32 Band=Distance<1450. || V.bHeld ? 0 : Distance<5200. ? 1 : 2;
        Batches->Bands[Band].VisibleIds.Add(I);
        ++Visible;
    }
    for (auto& G:Batches->Bands)
    {
        // Rebuild immediately on band crossings. Distant crowds update less
        // frequently, without changing simulation or pickup timing.
        const double Interval=G.Level==0 ? 0. : G.Level==1 ? 1./30. : 1./15.;
        if (G.VisibleIds==G.PreviousIds && (G.VisibleIds.IsEmpty() ||
            (Time>=G.LastTime && Time-G.LastTime+1.e-6<Interval))) continue;
        G.LastTime=Time;
        G.Clear();
        for (const int32 Index:G.VisibleIds)
        {
            const FVillager& V=People[Index];
            const FVector At=V.bHeld ? V.Position : FMath::Lerp(V.Previous,V.Position,Alpha);
            VillagerArt::Figure(G,V,At,Time,Alpha);
        }
        G.Submit(Owner);
        Swap(G.PreviousIds,G.VisibleIds);
    }
}
