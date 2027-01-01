#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EdenMenu.generated.h"

UCLASS()
class AEdenMenu : public AHUD
{
    GENERATED_BODY()
public:
    void Start(class AEdenCamera* Pawn);
    bool Handle(const struct FInputKeyEventArgs& Input);
    virtual void DrawHUD() override;
private:
    enum class EPage { Game, Home, Pause, Settings, Help, Quit };
    EPage Page=EPage::Game, Parent=EPage::Home;
    TWeakObjectPtr<class AEdenCamera> Camera;
    int32 Selected=0, Frame=0;
    bool bTest=false;
    FVector2D LastMouse=FVector2D(-1.,-1.);
    TArray<FBox2D> Rows;
    void Open(EPage Next);
    void Activate(int32 Step=1);
    void Apply(bool Save);
    int32 HitRow(FVector2D Point) const;
    void CheckMenu();
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> MistTexture;
    void DrawLeadEffects(const struct FEdenCalf& C);
    void DrawVillage(const struct FVillageSimulation& Sim,FVector2D Cursor,double CpuMs);
    double PausedAt=-1;
    bool Full=false, Sync=false;
    int32 Rate=0, Speed=1;
};
