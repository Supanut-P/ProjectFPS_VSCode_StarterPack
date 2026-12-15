#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "D2Profile.h"
#include "D2Match.generated.h"

class AD2Character;

UENUM()
enum class EDuelPhase : uint8 { Waiting, Countdown, Playing, Finished };

namespace Duel
{
    constexpr int32 Goal = 10;
    constexpr int32 Seconds = 300;
    constexpr int32 Respawn = 3;
    constexpr int32 Countdown = 5;
    constexpr TCHAR Menu[] = TEXT("/Game/Maps/ShiftDuelMenu");
    constexpr TCHAR Arena[] = TEXT("/Game/Maps/ShiftWarehouse01");
    bool ValidHost(const FString& Text);
}

UCLASS()
class AD2PlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated) int32 Points = 0;
    UPROPERTY(Replicated) bool bReadyAgain = false;
    UPROPERTY(Replicated) double RespawnAt = 0;
    UPROPERTY(ReplicatedUsing=OnRep_Kit) FD2Kit Kit;
    UPROPERTY(Replicated) int32 Rank = 0;
    UFUNCTION() void OnRep_Kit();
    bool bReceivedKit = false;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

UCLASS()
class AD2GameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated) EDuelPhase Phase = EDuelPhase::Waiting;
    UPROPERTY(Replicated) double EndsAt = 0;
    UPROPERTY(Replicated) bool bSolo = false;
    int32 SecondsLeft() const;
    bool CanPlay() const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};

UCLASS()
class AD2GameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AD2GameMode();
    virtual void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
    virtual void PreLogin(const FString& Options, const FString& Address,
        const FUniqueNetIdRepl& UniqueId, FString& Error) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void StartPlay() override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* Player) override;
    void RequestRematch(AD2PlayerState* Player);
    void RegisterTag(AD2Character* From, AActor* Target);

private:
    bool bMenu = false;
    TArray<TWeakObjectPtr<APlayerController>> Players;
    UPROPERTY() TArray<TObjectPtr<AActor>> PracticeTargets;
    FTimerHandle Clock;
    FGuid RoundId;
    void Advance();
    void ResetRound();
    void Finish();
    void SetTargets(bool bEnabled);
    void ResetPawn(APlayerController* Player);
    void SetPhase(EDuelPhase Phase, int32 Duration);
};
