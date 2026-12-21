#include "EdenCamera.h"
#include "EdenIsland.h"
#include "Components/SphereComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

void AEdenCamera::CenterPointer()
{
    bRecenter=true;
    bSwing=bDrag=bChord=false;
    Hover=INDEX_NONE;
    Edge=0;
    Pointer=Screen*.5;
    Gesture=FVector2D::ZeroVector;
}

void AEdenCamera::TracePointer()
{
    // Match the camera's vertical projection at any viewport aspect.
    const double Focal=Screen.Y*2./(3.*FMath::Tan(FMath::DegreesToRadians(35.)));
    Ray=(GetActorForwardVector()*Focal+GetActorRightVector()*(Pointer.X-Screen.X*.5)
        +GetActorUpVector()*(Screen.Y*.5-Pointer.Y)).GetSafeNormal();
    const FVector Eye=GetActorLocation();
    const double Sea=Island->Grid.Sea*100.;
    double Distance=FMath::Clamp(Arm*300.,15000.,800000.);
    if (Ray.Z<-.0001) Distance=FMath::Min(Distance,(Sea-Eye.Z)/Ray.Z);
    FCollisionQueryParams Query;
    for (const auto& Pair:Bodies) Query.AddIgnoredComponent(Pair.Value.Get());
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Ray*Distance,ECC_PhysicsBody,Query))
        Distance=Hit.Distance;
    Contact=Eye+Ray*Distance;
    Hover=INDEX_NONE;
    if (Held!=INDEX_NONE) return;
    double Best=Distance;
    for (const auto& Pair:Bodies)
    {
        const auto* Body=Pair.Value.Get();
        FVector To=Body->GetComponentLocation()-Eye;
        const double Depth=To.Dot(Ray);
        const double Radius=Body->GetScaledSphereRadius()+FMath::Min(45.,Depth*.009);
        const double D2=(To-Depth*Ray).SizeSquared();
        if (Depth<=0 || D2>Radius*Radius) continue;
        const double Front=Depth-FMath::Sqrt(Radius*Radius-D2);
        if (Front<Best)
        {
            Best=Front;
            Hover=Pair.Key;
        }
    }
    if (Hover!=INDEX_NONE) Contact=Eye+Ray*Best;
}

void AEdenCamera::ReadPointer(APlayerController* PC,float Seconds)
{
    int32 W,H;
    PC->GetViewportSize(W,H);
    if (W<2 || H<2) return;
    Screen=FVector2D(W,H);
    float X=0,Y=0;
    MouseStep=FVector2D::ZeroVector;
    if (bRecenter)
    {
        Pointer=Screen*.5;
        PC->SetMouseLocation(W/2,H/2);
        bRecenter=false;
    }
    else if (!bCheckInput && PC->GetMousePosition(X,Y))
    {
        FVector2D Next(FMath::Clamp(double(X),0.,Screen.X),FMath::Clamp(double(Y),0.,Screen.Y));
        MouseStep=Next-Pointer;
        Pointer=Next;
    }
    bool Left=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    bool Right=PC->IsInputKeyDown(EKeys::RightMouseButton);
    bool Middle=PC->IsInputKeyDown(EKeys::MiddleMouseButton);
    if (!Left && !Right) bChord=false;
    if (Left && Right) bChord=true;
    ClickAge+=Seconds;
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        TracePointer();
        const FVector2D Point=Island->Grid.SourceXY(Contact);
        Edge=(Pointer.X<12 || Pointer.X>W-12) ? 1 : (Pointer.Y<12 || Pointer.Y>H-12) ? 2 : 0;
        if (ClickAge<.32 && (Point-DragAnchor).Size()<Arm*.07 && !bChord && !Edge)
        {
            DesiredFocus=Point;
            ClickAge=10;
        }
        else ClickAge=0;
        DragAnchor=Point;
    }
    if (!Left) Edge=0;
    bDrag=Left && !Edge && !bChord && !Middle;
    if (bChord || Middle)
    {
        bSwing=false;
        DesiredAzimuth-=MouseStep.X*.24;
        if (bChord) DesiredArm*=FMath::Exp(MouseStep.Y*.006);
        else DesiredTilt+=MouseStep.Y*.2;
    }
    else if (Edge==1) DesiredAzimuth+=MouseStep.Y*(Pointer.X<W/2 ? .3 : -.3);
    else if (Edge==2) DesiredTilt+=MouseStep.Y*.25;
}

void AEdenCamera::Action(bool bDown)
{
    if (bDown)
    {
        if (Held==INDEX_NONE) Grab(Hover);
        else
        {
            bSwing=true;
            SwingDistance=0;
            Gesture=FVector2D::ZeroVector;
        }
    }
    else if (bSwing)
    {
        Release(false,SwingDistance<8);
        bSwing=false;
    }
}

void AEdenCamera::SteerFlight(float Seconds)
{
    if (Flying==INDEX_NONE) return;
    auto* Body=Bodies[Flying].Get();
    ThrowTime+=Seconds;
    if (ThrowTime>.65 || !Body->IsSimulatingPhysics() || Body->GetPhysicsLinearVelocity().Z<0)
    {
        Flying=INDEX_NONE;
        return;
    }
    if (!bDrag && !bChord)
        Body->AddForce(GetActorRightVector()*FMath::Clamp(MouseStep.X*2./FMath::Max(Seconds,.001f),-1150.,1150.),NAME_None,true);
}
