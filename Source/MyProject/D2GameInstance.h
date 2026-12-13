#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "D2Profile.h"
#include "D2GameInstance.generated.h"

UCLASS()
class UD2GameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
    void Host(bool bPractice);
    void Join(APlayerController* Player, FString Address);
    void Leave();
    void SaveOptions();
    UPROPERTY() TObjectPtr<UD2Catalog> Catalog;
    UPROPERTY() TObjectPtr<UD2ProfileSave> Profile;
    const FD2Progress& Stats() const { return Profile->Data; }
    bool Commit(const FD2Progress& Next);
    void RewardMatch(FGuid Id, int32 Mine, int32 Theirs);
    void RewardPractice();
    void RefreshDaily();
    FString Receipt;
    FString SaveNotice;
    bool bReadOnlyProfile = false;
    FString Message;
    FString LastAddress;
    float Sensitivity = 1.f;
    float Volume = .8f;
    bool bConnecting = false;
private:
    void NetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error);
    void TravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
};
