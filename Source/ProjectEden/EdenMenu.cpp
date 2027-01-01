#include "EdenMenu.h"
#include "EdenCamera.h"
#include "EdenCalf.h"
#include "VillageSimulation.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputKeyEventArgs.h"
#include "CanvasItem.h"
#include "ProceduralMeshComponent.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"

namespace
{
constexpr int32 Rates[]={0,30,60,90,120,144,165};
constexpr double Speeds[]={.5,1.,1.5,2.};
constexpr const TCHAR* Section=TEXT("Eden.Menu");
}

void AEdenMenu::Start(AEdenCamera* Pawn)
{
    Camera=Pawn;
    bTest=FParse::Param(FCommandLine::Get(),TEXT("EdenMenuTest"));
    if (!bTest)
    {
        GConfig->GetBool(Section,TEXT("Fullscreen"),Full,GGameUserSettingsIni);
        GConfig->GetBool(Section,TEXT("VSync"),Sync,GGameUserSettingsIni);
        GConfig->GetBool(Section,TEXT("TreeMarker"),Pawn->bTreeMarker,GGameUserSettingsIni);
        GConfig->GetInt(Section,TEXT("Speed"),Speed,GGameUserSettingsIni);
        GConfig->GetInt(Section,TEXT("Rate"),Rate,GGameUserSettingsIni);
        Speed=FMath::Clamp(Speed,0,int32(UE_ARRAY_COUNT(Speeds))-1);
        Rate=FMath::Clamp(Rate,0,int32(UE_ARRAY_COUNT(Rates))-1);
        Apply(false);
    }
    Pawn->View(0);
    Open(EPage::Home);
}

void AEdenMenu::Apply(bool Save)
{
    Camera->CameraSpeed=Speeds[Speed];
    if (bTest) return;
    if (auto* Settings=GEngine->GetGameUserSettings())
    {
        Settings->SetFrameRateLimit(Rates[Rate]);
        Settings->SetVSyncEnabled(Sync);
        Settings->ApplyNonResolutionSettings();
        if (GetWorld()->WorldType!=EWorldType::PIE && GEngine->GameViewport && GEngine->GameViewport->Viewport)
        {
            auto* Viewport=GEngine->GameViewport->Viewport;
            const auto Mode=Full ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
            if (Viewport->GetWindowMode()!=Mode)
            {
                const FIntPoint Desktop=Settings->GetDesktopResolution();
                const FIntPoint Size=Full ? Desktop : FIntPoint(FMath::Min(1600,Desktop.X*9/10),FMath::Min(900,Desktop.Y*9/10));
                if (Size.X>0 && Size.Y>0)
                    UGameUserSettings::RequestResolutionChange(Size.X,Size.Y,Mode,false);
            }
        }
    }
    if (!Save) return;
    GConfig->SetBool(Section,TEXT("Fullscreen"),Full,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("VSync"),Sync,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("TreeMarker"),Camera->bTreeMarker,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Speed"),Speed,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Rate"),Rate,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void AEdenMenu::Open(EPage Next)
{
    auto* PC=CastChecked<AEdenController>(PlayerOwner);
    auto* Pawn=Camera.Get();
    const bool Opening=Page==EPage::Game;
    const bool Visible=Next!=EPage::Game;
    if (Next==EPage::Home || Next==EPage::Pause) Parent=Next;
    Page=Next;
    Selected=0;
    Rows.Reset();
    if (Visible && !Opening) return;
    Pawn->bMenuOpen=Visible;
    if (Visible) Pawn->SaveCalf();
    if (Visible && Pawn->Village) Pawn->Village->FocusAgora(INDEX_NONE);
    if (Pawn->Calf) Pawn->Calf->Cancel();
    if (Pawn->Soundscape) Pawn->Soundscape->Pause(Visible);
    Pawn->bDrag=Pawn->bSwing=Pawn->bChord=false;
    Pawn->TapRock=INDEX_NONE;
    Pawn->SettleTime=0;
    Pawn->Gesture=FVector2D::ZeroVector;
    PC->PressPixel.Reset();
    PC->RightPressPixel.Reset();
    PC->bShowMouseCursor=true;
    PC->DefaultMouseCursor=PC->CurrentMouseCursor=Visible ? EMouseCursor::Default : EMouseCursor::None;
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(
        Visible ? EMouseLockMode::DoNotLock : EMouseLockMode::LockAlways));
    if (Pawn->HandOverlay) Pawn->HandOverlay->SetVisibility(!Visible);
    if (Pawn->HandMesh) Pawn->HandMesh->SetVisibility(!Visible);
    if (Pawn->TreeTarget) Pawn->TreeTarget->SetVisibility(false);
    UGameplayStatics::SetGamePaused(this,Visible);
    if (!Visible)
    {
        if (Parent==EPage::Home)
        {
            if (Pawn->Village) Pawn->VillageView();
            else Pawn->View(4);
            Pawn->SetPointer(FVector2D(.485,.729));
        }
        else Pawn->SetPointer(Pawn->Pointer/Pawn->Screen);
    }
}

void AEdenMenu::Activate(int32 Step)
{
    if (Camera.IsValid() && Camera->Soundscape) Camera->Soundscape->Play(EEdenCue::Menu);
    if (Page==EPage::Settings)
    {
        switch (Selected)
        {
        case 0: Full=!Full; break;
        case 1: Rate=(Rate+Step+UE_ARRAY_COUNT(Rates))%UE_ARRAY_COUNT(Rates); break;
        case 2: Sync=!Sync; break;
        case 3: Speed=(Speed+Step+UE_ARRAY_COUNT(Speeds))%UE_ARRAY_COUNT(Speeds); break;
        case 4: Camera->bTreeMarker=!Camera->bTreeMarker; break;
        default: Open(Parent); return;
        }
        Apply(true);
        return;
    }
    if (Page==EPage::Help) { Open(Parent); return; }
    if (Page==EPage::Quit)
    {
        if (Selected==0) Open(Parent);
        else UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
        return;
    }
    if (Page==EPage::Home || Page==EPage::Pause)
    {
        const EPage Actions[]={EPage::Game,EPage::Settings,EPage::Help,EPage::Quit};
        Open(Actions[Selected]);
    }
}

int32 AEdenMenu::HitRow(FVector2D Point) const
{
    return Rows.IndexOfByPredicate([Point](const FBox2D& Row){return Row.IsInside(Point);});
}

bool AEdenMenu::Handle(const FInputKeyEventArgs& Input)
{
    if (!Camera.IsValid()) return false;
    const FKey Key=Input.Key;
    if (Input.Event!=IE_Pressed && !(Page==EPage::Game && Input.Event==IE_DoubleClick)) return false;
    if (Page==EPage::Game)
    {
        if (Camera->Village && Key==EKeys::LeftMouseButton && Input.Viewport && !(Camera->Calf && Camera->Calf->Close))
        {
            const FIntPoint Size=Input.Viewport->GetSizeXY();
            const double Scale=FMath::Min(1.45,FMath::Min(Size.Y/860.,Size.X/1100.));
            const FVector2D Cursor(Input.Viewport->GetMouseX(),Input.Viewport->GetMouseY());
            if (Scale>0.)
            {
                const int32 Command=TemplePanel::Hit(Cursor/Scale,Size.X/Scale,Camera->Village->Magic.Collapsed);
                if (Command!=TemplePanel::None)
                {
                    Camera->TempleCommand(Command);
                    return true;
                }
            }
        }
        if (Key!=EKeys::Escape) return false;
        if (Camera->Village && (Camera->Village->Magic.Selected!=EMiracle::None ||
            (Camera->Calf && Camera->Calf->SpellUntil>0.)))
        {
            Camera->TempleCommand(TemplePanel::Cancel);
            return true;
        }
        if (Camera->Calf && Camera->Calf->Close) { Camera->EndContact(); return true; }
        Open(EPage::Pause);
        return true;
    }
    if (Key==EKeys::Escape)
        Open(Page==EPage::Pause ? EPage::Game : Page==EPage::Home ? EPage::Quit : Parent);
    else if (Rows.IsEmpty()) return false;
    else if (Key==EKeys::LeftMouseButton && Input.Viewport)
    {
        const int32 Hit=HitRow(FVector2D(Input.Viewport->GetMouseX(),Input.Viewport->GetMouseY()));
        if (Hit!=INDEX_NONE) { Selected=Hit; Activate(); }
    }
    else if (Key==EKeys::Up || Key==EKeys::Down)
        Selected=(Selected+Rows.Num()+(Key==EKeys::Up ? -1 : 1))%Rows.Num();
    else if (Key==EKeys::Enter || Key==EKeys::SpaceBar) Activate();
    else if (Page==EPage::Settings && Selected<5 && (Key==EKeys::Left || Key==EKeys::Right))
        Activate(Key==EKeys::Left ? -1 : 1);
    else return false;
    return true;
}

void AEdenMenu::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    if (!Camera.IsValid() && PlayerOwner) Camera=Cast<AEdenCamera>(PlayerOwner->GetPawn());
    if (!Camera.IsValid()) return;
    if (bTest) CheckMenu();
    if (Page==EPage::Game)
    {
        if (Camera->Village) DrawVillage(*Camera->Village,Camera->Pointer,Camera->VillageCpu);
        return;
    }
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float S=FMath::Min(W/720.f,H/900.f);
    const float X=FMath::Min(W*.088f,144.f*S),Y=H*.5f-320*S;
    const FLinearColor Gold(.98f,.69f,.28f),Ivory(1.f,.947f,.80f),Ink(.007f,.028f,.036f),Muted(.61f,.72f,.68f);
    const float Panel=FMath::Min(W,1100*S);
    DrawRect(FLinearColor(0,.01f,.018f,.12f),0,0,W,H);
    for (int32 I=0;I<128;++I)
    {
        const float A=1.f-FMath::SmoothStep(.25f,1.f,I/128.f);
        DrawRect(Ink.CopyWithNewOpacity(.95f*A),Panel*I/128.f,0,Panel/128.f+.01f,H);
    }
    auto Label=[&](FString Text,float Left,float Top,int32 Size,FLinearColor Color,bool Bold=false)
    {
        auto Font=FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",FMath::Max(8,FMath::RoundToInt(Size*S)));
        FCanvasTextItem Item(FVector2D(X+Left*S,Y+Top*S),FText::FromString(Text),GEngine->GetLargeFont(),Color);
        // Canvas requires a UFont even when Slate supplies the typeface and size.
        Item.SlateFontInfo=Font;
        Canvas->DrawItem(Item);
    };
    auto Line=[&](float A,float B,float C,float D,float Thickness=1.f)
    {
        DrawLine(X+A*S,Y+B*S,X+C*S,Y+D*S,Gold,Thickness*S);
    };
    // Small sunrise above two waves.
    for (int32 I=0;I<24;++I)
    {
        const float A=PI*I/24.f,B=PI*(I+1)/24.f;
        Line(26+17*FMath::Cos(A),25-17*FMath::Sin(A),26+17*FMath::Cos(B),25-17*FMath::Sin(B),2);
    }
    Line(0,25,52,25,2); Line(8,31,44,31,2); Line(18,37,34,37,2);
    Label(TEXT("P R O J E C T    E D E N"),72,9,15,Gold,true);
    TArray<FString> Titles,Values;
    float Top=239,Pitch=71;
    float Width=390;
    if (Page==EPage::Settings)
    {
        Label(TEXT("Ustawienia"),-3,63,46,Ivory,true);
        Label(TEXT("Zmiany zapisują się automatycznie."),0,149,15,Muted);
        Top=207; Pitch=64; Width=492;
        Titles={TEXT("Tryb ekranu"),TEXT("Limit FPS"),TEXT("Synchronizacja pionowa"),TEXT("Szybkość kamery"),TEXT("Wskaźnik drzewa"),TEXT("Wróć")};
        Values={Full ? TEXT("Pełny ekran") : TEXT("Okno"),Rate ? FString::FromInt(Rates[Rate]) : TEXT("Bez limitu"),
            Sync ? TEXT("Wł.") : TEXT("Wył."),FString::Printf(TEXT("%.0f%%"),Speeds[Speed]*100.),Camera->bTreeMarker ? TEXT("Wł.") : TEXT("Wył.")};
    }
    else if (Page==EPage::Help)
    {
        Label(TEXT("Sterowanie"),-3,63,46,Ivory,true);
        const TCHAR* Keys[]={TEXT("LPM + ruch"),TEXT("PPM"),TEXT("PPM + ruch"),TEXT("Kółko / WASD"),TEXT("1 – 9"),
            TEXT("PPM na krowie"),TEXT("Narysuj E dłonią"),TEXT("L"),TEXT("PPM ze smyczą"),TEXT("2× PPM"),TEXT("PPM na linie"),
            TEXT("2 / T / M"),TEXT("Spirala w prawo"),TEXT("H / G / PPM"),TEXT("F z dorosłym"),TEXT("F3 / Backspace"),TEXT("Esc")};
        const TCHAR* Hints[]={TEXT("Przeciągnij teren"),TEXT("Chwyć, zbierz lub odłóż"),TEXT("Rzuć trzymanym obiektem"),
            TEXT("Zoom / przesunięcie kamery"),TEXT("8  Spichlerz    •    9  Krowa"),TEXT("Zbliżenie lub podanie zboża"),
            TEXT("Smycz nauki i wzory gestów"),TEXT("Przejmij lub puść smycz"),TEXT("Biegnij do celu"),
            TEXT("Przywiąż lub odbierz smycz"),TEXT("Skróć lub przeciągnij"),
            TEXT("Agora i totem / chram / panel cudów"),TEXT("Potem serce dla leczenia lub S dla jedzenia"),
            TEXT("Leczenie / jedzenie / wybór lub rzut"),
            TEXT("Wskaż priorytet rodziny"),TEXT("Statystyki osady / reset wyspy"),TEXT("Anuluj cud lub pauza")};
        for (int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
        {
            Label(Keys[I],0,144+I*22,14,Gold,true);
            Label(Hints[I],192,144+I*22,14,Ivory);
        }
        Top=542; Titles={TEXT("Wróć")};
    }
    else if (Page==EPage::Quit)
    {
        Label(TEXT("Zakończyć grę?"),-3,72,37,Ivory,true);
        Label(Parent==EPage::Pause ? TEXT("Zmiany na wyspie nie zostaną zapisane.") : TEXT("Nastąpi powrót do pulpitu."),0,161,16,Muted);
        Titles={TEXT("Wróć"),TEXT("Wyjdź do pulpitu")};
    }
    else
    {
        Label(Page==EPage::Home ? TEXT("E D E N") : TEXT("Pauza"),-5,45,73,Ivory,true);
        Line(0,187,45,187,2);
        Label(TEXT("PIERWSZA WYSPA"),63,175,14,Gold,true);
        Titles={Page==EPage::Home ? TEXT("Graj") : TEXT("Wznów"),TEXT("Ustawienia"),TEXT("Sterowanie"),TEXT("Wyjdź z gry")};
    }
    Rows.Reset();
    for (int32 I=0;I<Titles.Num();++I)
    {
        const FVector2D P(X,Y+(Top+Pitch*I)*S);
        Rows.Emplace(P,P+FVector2D(Width,Pitch-8)*S);
    }
    float MX,MY;
    if (!bTest && PlayerOwner->GetMousePosition(MX,MY) && !LastMouse.Equals(FVector2D(MX,MY),.1))
    {
        LastMouse=FVector2D(MX,MY);
        const int32 Hit=HitRow(LastMouse);
        if (Hit!=INDEX_NONE) Selected=Hit;
    }
    for (int32 I=0;I<Titles.Num();++I)
    {
        const bool Active=Selected==I;
        const float Row=Top+I*Pitch;
        DrawRect(Active ? Gold : Ink.CopyWithNewOpacity(.52f),X,Y+Row*S,Width*S,(Pitch-8)*S);
        const FLinearColor Color=Active ? Ink : Ivory;
        Label(Titles[I],21,Row+14,Page==EPage::Settings ? 16 : 19,Color,true);
        if (Values.IsValidIndex(I)) Label(Values[I],323,Row+14,16,Active ? Ink : Gold);
        if (Active) Label(TEXT("›"),Width-34,Row+7,25,Ink,true);
    }
    static const FString Version=GConfig->GetStr(TEXT("/Script/EngineSettings.GeneralProjectSettings"),
        TEXT("ProjectVersion"),GGameIni);
    if (!Version.IsEmpty()) Label(TEXT("v")+Version,0,632,13,Muted);
}

void AEdenMenu::CheckMenu()
{
    ++Frame;
    auto Key=[&](FKey K){Handle(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,IE_Pressed,FPlatformTime::Cycles64()));};
    auto Shot=[](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Name,false,false);};
    if (Frame==120) Shot(TEXT("MenuHome.png"));
    if (Frame==125) { Key(EKeys::Down); Key(EKeys::Enter); }
    if (Frame==135) { Key(EKeys::Down); Key(EKeys::Right); Shot(TEXT("MenuSettings.png")); }
    if (Frame==145) Key(EKeys::Escape);
    if (Frame==150) Key(EKeys::Enter);
    if (Frame==180) { PausedAt=Camera->Village ? Camera->Village->Time : -1; Key(EKeys::Escape); }
    if (Frame==190) Shot(TEXT("MenuPause.png"));
    if (Frame==192) { Key(EKeys::Down); Key(EKeys::Down); Key(EKeys::Enter); }
    if (Frame==195) Shot(TEXT("MenuHelp.png"));
    if (Frame==198) Key(EKeys::Escape);
    if (Frame==200)
    {
        if (!Camera->Village || Camera->Village->Time!=PausedAt) PausedAt=-1;
        Key(EKeys::Escape);
    }
    if (Frame==215)
    {
        const bool OK=Page==EPage::Game && Rate==1 && !UGameplayStatics::IsGamePaused(this) &&
            PausedAt>0 && Camera->Village && Camera->Village->Time>PausedAt;
        UE_LOG(LogTemp,Display,TEXT("EDEN_MENU %s"),OK ? TEXT("PASS") : TEXT("FAIL"));
        if (!OK) { FPlatformMisc::RequestExit(false); return; }
        Key(EKeys::Escape);
    }
    if (Frame==220) { Key(EKeys::Up); Key(EKeys::Enter); }
    if (Frame==230) Shot(TEXT("MenuQuit.png"));
    if (Frame==240) { Key(EKeys::Down); Key(EKeys::Enter); }
    if (Frame==270) { UE_LOG(LogTemp,Error,TEXT("EDEN_MENU FAIL quit")); FPlatformMisc::RequestExit(false); }
}
