#include "CitadelModel.h"
#include "VillageSimulation.h"
#include "ProceduralMeshComponent.h"

namespace EdenSpellLight
{
constexpr double Tau=2.*UE_DOUBLE_PI;
const FVector Up=FVector::UpVector;

// All layers use additive, depth-tested triangles. Keep UVs half a texel
// inside each cell to prevent a neighbouring animation bleeding into it.
struct FQuads
{
    TArray<FVector> P;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;

    void Face(FVector A,FVector B,FVector C,FVector D,FVector2D Start,FVector2D End,FColor Top,FColor Bottom)
    {
        P.Append({A,B,C,D});
        UV.Append({Start,FVector2D(End.X,Start.Y),End,FVector2D(Start.X,End.Y)});
        Colors.Append({Top,Top,Bottom,Bottom});
    }

    void Frame(FVector Middle,FVector X,FVector Y,int32 Cell,FColor Shade)
    {
        const FVector2D Start=FVector2D(Cell%8,Cell/8)*.125+FVector2D(.5,.5)/256.;
        Face(Middle-X+Y,Middle+X+Y,Middle+X-Y,Middle-X-Y,Start,Start+FVector2D(31.,31.)/256.,Shade,Shade);
    }

    void Submit(UProceduralMeshComponent& Mesh,int32 Layer) const
    {
        const auto* Section=Mesh.GetProcMeshSection(Layer);
        if (!P.Num())
        {
            if (Section && Section->bSectionVisible) Mesh.SetMeshSectionVisible(Layer,false);
            return;
        }
        if (Section && Section->ProcVertexBuffer.Num()==P.Num())
        {
            if (!Section->bSectionVisible) Mesh.SetMeshSectionVisible(Layer,true);
            Mesh.UpdateMeshSection(Layer,P,{},UV,Colors,{});
            return;
        }
        TArray<int32> Faces;
        Faces.Reserve(P.Num()*3/2);
        for (int32 I=0;I<P.Num();I+=4) Faces.Append({I,I+1,I+2,I,I+2,I+3});
        Mesh.CreateMeshSection(Layer,P,Faces,{},UV,Colors,{},false);
    }
};

FColor Tint(FLinearColor Color,double Amount)
{
    Color.A=float(FMath::Clamp(Amount,0.,1.));
    return Color.ToFColor(false);
}

// Power_Up_Band has a soft white ring in the upper left cell. Draw an arc
// of the same texture to preserve the charge fraction without a HUD circle.
void Charge(FQuads& Q,FVector O,FVector Right,FVector Vertical,double R,double Fraction,FColor Shade)
{
    auto Point=[&](int32 I)
    {
        const double T=Tau*FMath::Min(I/48.,Fraction);
        return FVector2D(FMath::Sin(T),-FMath::Cos(T));
    };
    for (int32 I=0;I<48;++I)
    {
        const FVector2D A=Point(I),B=Point(I+1);
        const FVector PA=(Right*A.X-Vertical*A.Y)*R,PB=(Right*B.X-Vertical*B.Y)*R;
        Q.P.Append({O+PA,O+PB,O+PB*.52,O+PA*.52});
        const FVector2D M(.5,.5);
        Q.UV.Append({M+A*.49,M+B*.49,M+B*.2548,M+A*.2548});
        Q.Colors.Append({Shade,Shade,Shade,Shade});
    }
}
}

void FCitadelModel::DrawLights(const FVillageSimulation& Sim,FVector Eye,double Now) const
{
    using namespace EdenSpellLight;
    const auto& M=Sim.Magic;
    const FVector Origin=Sim.WorshipCenter-Center+Up*145.;
    const FVector View=Eye-Center;
    const bool Near=FVector::DistSquared(View,Origin)<FMath::Square(29000.);
    const double Power=FMath::Clamp(M.Mana/M.Capacity(Sim.Praying),0.,1.);
    const double Strength=.06+.52*Power+(Sim.Praying ? .42 : 0.);
    const FLinearColor Red=DanceColor;
    FQuads Layers[LayerCount];
    auto& Sprites=Layers[Glint];
    const FVector Shaft=Parts[Column]->GetComponentLocation();
    const double Angle=(Eye-Shaft).Rotation().Yaw;
    Parts[Column]->SetWorldRotation(FRotator(0.,Angle,0.));
    if (Near)
    {
        // SF_VolFXCitadel: scroll a 0.7 x 0.2 patch of the volume texture
        // over a flared surface, using the player colour and prayer strength.
        auto& Cup=Layers[Volume];
        constexpr int32 Steps=48;
        const double U=FMath::Frac(Now*Fx.ScrollU),V=FMath::Frac(Now*Fx.ScrollV);
        const double Height=130.+655.*Strength;
        const double Outer=325.+235.*Strength;
        const FColor Rim=Tint(Red,Strength*.48);
        const FColor Core=Tint(Red,.18+.62*Strength);
        const FColor Clear=Tint(Red,0.);
        for (int32 I=0;I<Steps;++I)
        {
            const double A=double(I)/Steps,B=double(I+1)/Steps;
            auto Direction=[](double T){return FVector(FMath::Cos(T*Tau),FMath::Sin(T*Tau),0.);};
            const FVector X=Direction(A),Y=Direction(B);
            const FVector H=Origin+Up*Height;
            const FVector L=H+X*Outer,R=H+Y*Outer;
            const double S=U+Fx.SpanU*A,T=U+Fx.SpanU*B;
            Cup.Face(L,R,Origin+Y*212.,Origin+X*212.,{S,V},{T,V+Fx.SpanV},Rim,Core);
            Cup.Face(L+Up*160.+X*32.,R+Up*160.+Y*32.,R,L,{S,V-.04},{T,V},Clear,Rim);
        }
        // Keep the light in the bowl, with red haze above the dancers.
        const FRotationMatrix Facing((Origin-View).Rotation());
        const FVector Right=Facing.GetUnitAxis(EAxis::Y),Vertical=Facing.GetUnitAxis(EAxis::Z);
        Sprites.Frame(Origin,FVector(235,0,0),FVector(0,235,0),57,Tint(FLinearColor::White,.78));
        Sprites.Frame(Origin+Up*(Height*.31),Right*(Outer*1.52),Vertical*Height,57,
            Tint(FLinearColor::White,Strength*.55));

        // Two moving strands, using column 1 of S_Beam (SF_SimpleBeamCitadel).
        for (int32 Strand=0;Strand<2;++Strand)
        {
            auto Edge=[&](double F)
            {
                const double T=Strand*UE_DOUBLE_PI+Fx.Frequency*F+Fx.WaveSpeed*Now;
                const FVector Axis(FMath::Cos(T),FMath::Sin(T),0.);
                return Origin+Up*(Height*F)+Axis*(112.+F*140.);
            };
            for (int32 J=0;J<20;++J)
            {
                const double A=J/20.,B=(J+1)/20.;
                const FVector X=Edge(A),Y=Edge(B),W=Right*(35.*Fx.Width);
                const double Shift=FMath::Frac(Fx.BeamSpeed*Now);
                Layers[Beam].Face(Y-W,Y+W,X+W,X-W,{.252,Shift-Fx.Repeats*B},{.498,Shift-Fx.Repeats*A},
                    Tint(Red,Strength*(1.-B)*Fx.BeamAlpha/480.),Tint(Red,Strength*(1.-A)*Fx.BeamAlpha/480.));
            }
        }
        // SF_ManaPathNew, atlas 2 frames 40..47. Every trail starts at a real dancer.
        int32 Dancer=0;
        for (const auto& Person:Sim.People)
        {
            if (!Person.bPraying) continue;
            const FVector Start=Person.Position-Center+Up*40.;
            for (int32 J=0;J<4;++J)
            {
                const double T=FMath::Frac(Now/Fx.Travel+Dancer*.3819+J*.25);
                const FVector At=FMath::Lerp(Start,Origin,T)+Up*35.*FMath::Sin(T*UE_DOUBLE_PI);
                Layers[Mana].Frame(At,FVector(92,0,0),FVector(0,92,0),
                    40+(FMath::FloorToInt(Now*Fx.ManaFPS)+Dancer+J)%8,FColor(255,46,255,uint8(FMath::Max(0.f,Fx.ManaAlpha))));
            }
            ++Dancer;
        }
    }

    for (int32 I=0;I<4;++I)
    {
        const FVector O=M.Symbols[I]-Center+Up*(16.*FMath::Sin(Now*2.+I));
        if (FVector::DistSquared(O,View)>FMath::Square(29000.)) continue;
        const FRotationMatrix Facing((O-View).Rotation());
        const FVector Right=Facing.GetUnitAxis(EAxis::Y),Vertical=Facing.GetUnitAxis(EAxis::Z);
        const bool Apple=I%2!=0;
        const double Paid=FMath::Clamp(M.Mana/(Apple ? M.FoodCost : M.HealCost),0.,1.);
        const bool Active=M.Hot==I || (M.Source==I && M.Selected!=EMiracle::None);
        const double Radius=(Apple ? 202. : 186.)*(M.Hot==I ? 1.12 : 1.);
        const double Gain=.48+.45*Paid+(Active ? .35 : 0.);
        // The heal holder uses the seven coloured frames from 57 through 63.
        // Leave the central silhouette readable by placing the bloom behind it.
        const FVector Behind=O+Facing.GetUnitAxis(EAxis::X)*175.;
        Sprites.Frame(Behind,Right*365.,Vertical*365.,Apple ? 59 : 63,
            Tint(FLinearColor::White,Gain*Fx.CoreAlpha/255.));
        for (int32 J=0;J<5;++J)
        {
            const double T=Fx.Orbit*Now+Tau*J/5.;
            const FVector Delta=Right*FMath::Cos(T)+Vertical*FMath::Sin(T);
            const FVector At=Behind+Delta*(Radius*(.94+.14*FMath::Sin(Fx.Wiggle*Now+J)));
            Sprites.Frame(At,Right*225.,Vertical*225.,Apple ? 58+J%2 : 57+J,
                          Tint(FLinearColor::White,Gain*Fx.HaloAlpha/255.));
        }
        if (Active)
        {
            const FVector Front=O-Facing.GetUnitAxis(EAxis::X)*70.;
            Charge(Layers[Ring],Front,Right,Vertical,Radius*1.67,1.,FColor(255,147,37,48));
            Charge(Layers[Ring],Front,Right,Vertical,Radius*1.67,Paid,FColor(255,207,122,142));
            for (int32 K=0;K<8;++K)
            {
                const double Age=FMath::Frac(Now/Fx.Lifetime+K*.125);
                const double T=K*2.4+Now;
                const FVector Delta=Right*FMath::Cos(T)+Vertical*FMath::Sin(T);
                const double Size=72.*(1.-Age*.9);
                Sprites.Frame(Front+Delta*(Radius*(.95+.49*Age)),Right*Size,Vertical*Size,
                    48+FMath::FloorToInt(Age*Fx.Lifetime*Fx.SparkFPS)%8,Tint(FLinearColor::White,(1.-Age)*Fx.SparkAlpha/255.));
            }
        }
    }
    for (int32 I=0;I<LayerCount;++I) Layers[I].Submit(*Light.Get(),I);
}

void FCitadelModel::DrawHeld(const FTempleMagic& M,const FTransform& Grip,FVector Eye,double Now) const
{
    using namespace EdenSpellLight;
    const bool Closing=M.Dismissing() && Grip.GetScale3D().X>0.;
    const double Collapse=Closing ? 1.-FMath::SmoothStep(.015,.33,M.DismissAge) : 1.;
    const bool InHand=Grip.GetScale3D().X>0. && (M.Aiming() || (Closing && M.DismissScale>0. && Collapse>.01));
    const bool Fruit=(Closing ? M.Dismissed : M.Selected)==EMiracle::Food;
    Parts[Horn]->SetVisibility(InHand && Fruit);
    Parts[Heal]->SetVisibility(InHand && !Fruit);
    auto& Glow=*HandLight.Get();
    FQuads Halo,Impact;
    const double Age=Now-M.CastAt;
    const bool Healing=M.Effect==EMiracle::Heal && Age>=0. && Age<Cast.Fade;
    auto& Field=*Parts[Chakra].Get();
    Field.SetVisibility(Healing);
    if (!InHand && !Closing && !Healing)
    {
        if (Glow.IsVisible()) Glow.SetVisibility(false);
        return;
    }
    Glow.SetVisibility(true);
    Glow.SetWorldLocation(Eye);
    if (InHand || Closing)
    {
        if (InHand)
        {
            FTransform Item=Grip;
            Item.SetScale3D(Grip.GetScale3D()*Collapse);
            Parts[Fruit ? Horn : Heal]->SetWorldTransform(Item);
        }
        const FVector O=Grip.GetLocation()-Eye;
        const FRotationMatrix Facing(O.Rotation());
        const FVector Right=Facing.GetUnitAxis(EAxis::Y),Vertical=Facing.GetUnitAxis(EAxis::Z);
        // CloseDown of SF_HealChakraInHand fades its orbit for one second.
        // Keep the lights tracking the grasp after the solid model is gone.
        const double Fade=Closing ? 1.-M.DismissAge : 1.;
        const double R=Closing ? FMath::Max(Grip.GetScale3D().X*150.,O.Size()*.028)*(.55+.45*Fade) :
            Grip.GetScale3D().X*150.;
        const FVector Back=O+O.GetSafeNormal()*R;
        Halo.Frame(Back,Right*(R*1.94),Vertical*(R*1.94),Fruit ? 59 : 63,
            Tint(FLinearColor::White,Fade*Fx.CoreAlpha/255.));
        for (int32 I=0;I<int32(Cast.Orbs);++I)
        {
            const double T=Cast.Orbit*Now+Tau*I/Cast.Orbs;
            const double Pulse=1.+.14*FMath::Sin(Cast.Wiggle*Now+I);
            const FVector At=Back+(Right*FMath::Cos(T)+Vertical*FMath::Sin(T))*(R*Pulse);
            Halo.Frame(At,Right*R,Vertical*R,Fruit ? 58+I%2 : 57+I,Tint(FLinearColor::White,Fade*Fx.HaloAlpha/255.));
        }
        if (Closing && M.DismissAge<Fx.Lifetime)
        {
            // Reuse the selection glints from the local sprite sheet.
            const double U=M.DismissAge/Fx.Lifetime;
            const double Span=R*(.55+1.65*FMath::SmoothStep(0.,1.,U));
            for (int32 K=0;K<10;++K)
            {
                const double Angle=K*Tau/10.+U*.95;
                const FVector At=O+(Right*FMath::Cos(Angle)+Vertical*FMath::Sin(Angle))*Span;
                const double Size=R*(.91-.81*U);
                const int32 Cell=48+(FMath::FloorToInt(M.DismissAge*Fx.SparkFPS)+K)%8;
                Halo.Frame(At,Right*Size,Vertical*Size,Cell,Tint(FLinearColor::White,(1.-U)*Fx.SparkAlpha/255.));
            }
        }
    }
    if (Healing)
    {
        // SF_HealChakra. The original mesh acts as a translucent shell.
        const double Level=FMath::SmoothStep(0.,double(Cast.Peak),Age)*
            (1.-FMath::SmoothStep(double(Cast.Peak),double(Cast.Fade),Age));
        const double R=M.Radius*(.40+.60*FMath::SmoothStep(0.,.55,Age));
        Field.SetWorldTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(Age*Cast.Spin),0.),
            M.Origin-FVector(0,0,9.),FVector(R/74.,R/74.,R/183.)));
        auto* Section=Field.GetProcMeshSection(0);
        const uint8 A=uint8(Level*Cast.Alpha);
        if (Section && Section->ProcVertexBuffer[0].Color.A!=A)
        {
            TArray<FVector> P;
            TArray<FColor> Colors;
            for (const auto& V:Section->ProcVertexBuffer) P.Add(V.Position);
            Colors.Init(FColor(156,244,255,A),P.Num());
            Field.UpdateMeshSection(0,P,{},{},Colors,{});
        }
        const FRotationMatrix Facing((M.Origin-Eye).Rotation());
        const FVector Right=Facing.GetUnitAxis(EAxis::Y),Vertical=Facing.GetUnitAxis(EAxis::Z);
        for (int32 I=0;I<5;++I)
        {
            const double Theta=I*Tau/5.+Age*Cast.Spin;
            const FVector Radial(FMath::Cos(Theta),FMath::Sin(Theta),0.);
            const FVector At=M.Origin-Eye+Radial*(R*.72)+Up*(48.+Age*100.*Cast.Velocity*(.6+.1*I));
            const double Scale=R*(.24+.52*Age/Cast.Fade);
            Impact.Frame(At,Right*Scale,Vertical*Scale,57+I,Tint(FLinearColor::White,Level*Cast.Alpha/255.));
        }
    }
    Halo.Submit(Glow,0);
    Impact.Submit(Glow,1);
}
