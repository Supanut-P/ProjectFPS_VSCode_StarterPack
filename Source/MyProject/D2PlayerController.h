#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "D2Profile.h"
#include "D2PlayerController.generated.h"

class SWidget;
class SEditableTextBox;
class USoundBase;
class AD2PlayerState;

UCLASS()
class AD2PlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    AD2PlayerController();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void SetupInputComponent() override;
    UFUNCTION(Server, Reliable) void ServerReady();
    UFUNCTION(Server, Reliable) void ServerKit(FD2Kit Kit, int32 Rank);
    UFUNCTION(Client, Reliable) void ClientResult(FGuid Round, int32 Mine, int32 Theirs);
private:
    enum class EScreen : uint8 { Home, Join, Options, Play, Pause, Results, Store, Locker, Missions, Profile };
    EScreen Screen = EScreen::Home;
    bool bAtMenu = true;
    bool bSentKit = false;
    double NextDailyCheck = 0;
    int32 LastPhase = -1;
    TSharedPtr<SWidget> Layer;
    TSharedPtr<SEditableTextBox> AddressBox;
    UPROPERTY() TObjectPtr<class AD2Showroom> Stage;
    int32 Filter = 0;
    int32 Selected = 0;
    int32 Swatch = 0;
    bool bConfirm = false;
    FString ShopMessage;
    void Browse(EScreen Page, int32 Category);
    void BuyOrEquip();
    TSharedRef<SWidget> BuildLobby();
    TSharedRef<SWidget> BuildArmory();
    TSharedRef<SWidget> BuildProgress();
    UPROPERTY() TObjectPtr<USoundBase> Ambience;
    UPROPERTY() TObjectPtr<USoundBase> RoundSound;
    void Escape();
    void Show(EScreen Page);
    void RemoveLayer();
    TSharedRef<SWidget> BuildMenu();
    TSharedRef<SWidget> BuildHUD();
    FString ScoreLine() const;
    const AD2PlayerState* Opponent() const;
#if !UE_BUILD_SHIPPING
    void TickLoopbackTest();
    void TickDockTest();
#endif
};
