#include "EdenMenu.h"
#include "EdenCalf.h"
#include "CalfLead.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace
{
// Soft, uneven density. Generate once and rotate individual wisps as they rise.
UTexture2D* MakeMist()
{
    constexpr int32 N=96;
    TArray64<uint8> Pixels;
    Pixels.Init(255,N*N*4);
    for (int32 Y=0;Y<N;++Y)
    for (int32 X=0;X<N;++X)
    {
        const FVector2D V((2.*X+1)/N-1.,(2.*Y+1)/N-1.);
        const double Falloff=FMath::Max(0.,1.-V.SizeSquared());
        const double Noise=.72+.47*FMath::PerlinNoise2D(V*2.7)+.27*FMath::PerlinNoise2D(V*6.4)
            +.14*FMath::PerlinNoise2D(V*14.2);
        Pixels[4*(Y*N+X)+3]=uint8(255.*FMath::Clamp(Falloff*Falloff*Noise,0.,1.));
    }
    UTexture2D* Texture=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8,NAME_None,Pixels);
    Texture->UpdateResource();
    return Texture;
}
}

void AEdenMenu::DrawLeadEffects(const FEdenCalf& C)
{
    const double Age=C.Time-C.MagicStamp,Click=C.Time-C.OrderStamp;
    if (!MistTexture) MistTexture=MakeMist();
    if (Age>=1.05 && Click>=.56) return;
    const double Scale=Canvas->SizeY/1080.;
    auto Puff=[&](FVector2D P,double D,FLinearColor Color,double Angle)
    {
        DrawTexture(MistTexture,P.X-D*.5,P.Y-D*.5,D,D,0,0,1,1,Color,BLEND_Translucent,
            1.f,false,Angle,FVector2D(.5,.5));
    };
    auto Trace=[&](const TArray<FVector2D>& Points)
    {
        // Distribute wisps by distance rather than mouse sampling frequency.
        double Next=0.;
        int32 Index=0;
        for (int32 I=1;I<Points.Num() && Index<480;++I)
        {
            const FVector2D Delta=Points[I]-Points[I-1];
            const double Span=Delta.Size();
            for (;Next<Span && Index<480;Next+=4.2*Scale,++Index)
            {
                const double U=Next/Span;
                const double T=Age;
                const double Fade=1.-FMath::SmoothStep(.17,1.05,T);
                const double Phase=Index*2.39996;
                const double Curl=FMath::Sin(Index*.23+T*5.);
                const FVector2D Drift((3.+T*10.)*Curl+T*6.*FMath::Cos(Phase),-T*(21.+9.*FMath::Sin(Phase)));
                const FVector2D P=Points[I-1]+U*Delta+Scale*Drift;
                Puff(P,Scale*(31.+23.*T+6.*FMath::Cos(Phase)),FLinearColor(.71f,.005f,.011f,.245*Fade),Index*67.+T*90.*Curl);
                Puff(P,Scale*(11.+8.*T),FLinearColor(1.f,.029f,.008f,.54*Fade),Index*53.);
                if (Index%5==1)
                    Puff(P+Scale*T*FVector2D(Curl*18.,-35.),Scale*5.,FLinearColor(1.f,.45f,.13f,.87*Fade),0.);
            }
            Next-=Span;
        }
    };
    if (Age<1.05) Trace(C.MagicStroke);
    if (Click>=.56 || !C.Lead) return;

    // Project the wave onto the slope so it stays at the accepted destination.
    const double T=Click/.56,Fade=1.-FMath::SmoothStep(.08,1.,T);
    FVector2D Center;
    if (!PlayerOwner->ProjectWorldLocationToScreen(C.OrderMark,Center,true)) return;
    Puff(Center,Scale*(58.+T*24.),FLinearColor(1.f,.46f,.075f,.57*Fade),T*80.);
    const double Radius=16.+101.*T*(2.-T);
    FVector2D Last(0,0);
    for (int32 I=0;I<=48;++I)
    {
        const double A=2.*UE_DOUBLE_PI*I/48.;
        FVector P=C.OrderMark+FVector(FMath::Cos(A),FMath::Sin(A),0)*Radius;
        P.Z=C.Lead->Nav.Ground(P)+5.;
        FVector2D At;
        if (!PlayerOwner->ProjectWorldLocationToScreen(P,At,true)) return;
        if (I)
        {
            DrawLine(Last.X,Last.Y,At.X,At.Y,FLinearColor(.95f,.23f,.02f,.30*Fade),6.*Scale);
            DrawLine(Last.X,Last.Y,At.X,At.Y,FLinearColor(1.f,.85f,.37f,.94*Fade),2.1*Scale);
            if (I%4==0)
            {
                At.Y-=Scale*T*(12.+19.*FMath::Sin(I*3.1+1.));
                Puff(At,Scale*(17.+11.*T),FLinearColor(1.f,.57f,.17f,.61*Fade),A*90.);
            }
        }
        Last=At;
    }
}
