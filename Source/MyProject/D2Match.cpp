#include "D2Match.h"
#include "D2Character.h"
#include "D2PlayerController.h"
#include "D2GameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

bool Duel::ValidHost(const FString& Text)
{
    if (Text.Len() > 15) return false;
    TArray<FString> Parts;
    Text.ParseIntoArray(Parts, TEXT("."), false);
    if (Parts.Num() != 4) return false;
    for (const FString& Part : Parts)
    {
        if (Part.IsEmpty() || Part.Len() > 3 || (Part.Len() > 1 && Part[0] == '0')) return false;
        for (TCHAR C : Part) if (C < '0' || C > '9') return false;
        if (FCString::Atoi(*Part) > 255) return false;
    }
    return Text == TEXT("127.0.0.1") || (Parts[0] == TEXT("100") && FMath::IsWithinInclusive(FCString::Atoi(*Parts[1]), 64, 127));
}

void AD2PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AD2PlayerState, Points);
    DOREPLIFETIME(AD2PlayerState, bReadyAgain);
    DOREPLIFETIME(AD2PlayerState, RespawnAt);
    DOREPLIFETIME(AD2PlayerState, Kit);
    DOREPLIFETIME(AD2PlayerState, Rank);
}

void AD2PlayerState::OnRep_Kit()
{
    if (auto* Actor = Cast<AD2Character>(GetPawn())) Actor->ApplyKit();
}

void AD2GameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AD2GameState, Phase);
    DOREPLIFETIME(AD2GameState, EndsAt);
    DOREPLIFETIME(AD2GameState, bSolo);
}

int32 AD2GameState::SecondsLeft() const
{
    // A newly joined client can be a fraction of a second behind the server.
    const int32 Limit = Phase == EDuelPhase::Countdown ? Duel::Countdown : Duel::Seconds;
    return FMath::Clamp(FMath::CeilToInt32(EndsAt - GetServerWorldTimeSeconds()), 0, Limit);
}

bool AD2GameState::CanPlay() const
{
    return Phase == EDuelPhase::Waiting || (Phase == EDuelPhase::Playing && SecondsLeft() > 0);
}

AD2GameMode::AD2GameMode()
{
    PlayerControllerClass = AD2PlayerController::StaticClass();
    GameStateClass = AD2GameState::StaticClass();
    PlayerStateClass = AD2PlayerState::StaticClass();
    DefaultPawnClass = AD2Character::StaticClass();
}

void AD2GameMode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    Super::InitGame(MapName, Options, Error);
    bMenu = MapName.EndsWith(TEXT("DuelMenu"));
}

void AD2GameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& Error)
{
    Super::PreLogin(Options, Address, UniqueId, Error);
    FString IP, Port;
    if (!Address.Split(TEXT(":"), &IP, &Port)) IP = Address;
    if (bMenu || Players.Num() >= 2) Error = TEXT("ROOM_FULL");
    else if (!Duel::ValidHost(IP) && Address != TEXT("::1")) Error = TEXT("PRIVATE_ROOM");
}

void AD2GameMode::HandleStartingNewPlayer_Implementation(APlayerController* Player)
{
    // The second login starts both players together in ResetRound.
    if (!bMenu && Players.Num() == 1) Super::HandleStartingNewPlayer_Implementation(Player);
}

void AD2GameMode::PostLogin(APlayerController* Player)
{
    Players.Add(Player);
    Super::PostLogin(Player);
    if (!bMenu && Players.Num() == 2) ResetRound();
}

void AD2GameMode::Logout(AController* Exiting)
{
    Players.RemoveAll([Exiting](const auto& P) { return !P.IsValid() || P.Get() == Exiting; });
    Super::Logout(Exiting);
    if (!bMenu && Players.Num() == 1 && !GetWorld()->bIsTearingDown) ResetRound();
}

AActor* AD2GameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    const FName Side = Players.IsEmpty() || Players[0].Get() == Player ? TEXT("A") : TEXT("B");
    AActor* Best = nullptr;
    double Farthest = -1;
    for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
    {
        if (It->PlayerStartTag != Side) continue;
        double Distance = TNumericLimits<double>::Max();
        for (const auto& Other : Players)
        {
            if (Other.IsValid() && Other.Get() != Player && Other->GetPawn())
                Distance = FVector::DistSquared(It->GetActorLocation(), Other->GetPawn()->GetActorLocation());
        }
        if (Distance > Farthest) { Farthest = Distance; Best = *It; }
    }
    return Best ? Best : Super::ChoosePlayerStart_Implementation(Player);
}

void AD2GameMode::StartPlay()
{
    Super::StartPlay();
    if (bMenu) return;
    auto* State = GetGameState<AD2GameState>();
    State->bSolo = GetNetMode() == NM_Standalone;
    const FVector Spots[] = {{-1020,-84,130},{-768,215,139},{-650,-286,100},{-345,19,147}};
    for (const FVector& Spot : Spots)
    {
        auto* Target = GetWorld()->SpawnActor<AStaticMeshActor>(Spot, FRotator::ZeroRotator);
        if (!Target) continue;
        auto* Mesh = Target->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(GetDefault<AD2Character>()->PracticeMesh);
        // Keep the original ellipsoid for queries. Only the beacon is rendered.
        if (UStaticMesh* Beacon = GetDefault<AD2Character>()->PracticeBeacon.Get())
        {
            Mesh->SetVisibility(false);
            auto* Art = NewObject<UStaticMeshComponent>(Target);
            Art->SetMobility(EComponentMobility::Movable);
            Art->SetStaticMesh(Beacon);
            Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Art->SetupAttachment(Mesh);
            Art->RegisterComponent();
        }
        else
        {
            Mesh->SetMaterial(0, GetDefault<AD2Character>()->PracticeMaterial);
        }
        Target->SetActorScale3D(FVector(.35, .76, .76));
        // Practice is local to the host while there is no second player.
        PracticeTargets.Add(Target);
    }
    SetTargets(State->Phase == EDuelPhase::Waiting);
    GetWorldTimerManager().SetTimer(Clock, this, &AD2GameMode::Advance, .05f, true);
}

void AD2GameMode::SetTargets(bool bEnabled)
{
    for (AActor* Target : PracticeTargets)
    {
        Target->SetActorHiddenInGame(!bEnabled);
        Target->SetActorEnableCollision(bEnabled);
    }
}

void AD2GameMode::SetPhase(EDuelPhase Phase, int32 Duration)
{
    auto* State = GetGameState<AD2GameState>();
    State->Phase = Phase;
    State->EndsAt = Duration ? State->GetServerWorldTimeSeconds() + Duration : 0;
    State->ForceNetUpdate();
    UE_LOG(LogTemp, Display, TEXT("Duel phase=%d players=%d seconds=%d"), int32(Phase), Players.Num(), Duration);
}

void AD2GameMode::ResetPawn(APlayerController* Player)
{
    auto* PS = Player->GetPlayerState<AD2PlayerState>();
    PS->RespawnAt = 0;
    if (APawn* Old = Player->GetPawn())
    {
        Player->UnPossess();
        Old->Destroy();
    }
    RestartPlayerAtPlayerStart(Player, ChoosePlayerStart(Player));
    if (!Player->GetPawn()) PS->RespawnAt = GetWorld()->GetTimeSeconds() + .5;
    PS->ForceNetUpdate();
}

void AD2GameMode::ResetRound()
{
    const bool bDuel = Players.Num() == 2;
    RoundId = bDuel ? FGuid::NewGuid() : FGuid();
    SetPhase(bDuel ? EDuelPhase::Countdown : EDuelPhase::Waiting, bDuel ? Duel::Countdown : 0);
    SetTargets(!bDuel);
    for (const auto& Player : Players)
    {
        auto* PS = Player->GetPlayerState<AD2PlayerState>();
        PS->Points = 0;
        PS->bReadyAgain = false;
        ResetPawn(Player.Get());
    }
}

void AD2GameMode::Finish()
{
    if (Players.Num() != 2 || GetGameState<AD2GameState>()->Phase != EDuelPhase::Playing) return;
    SetPhase(EDuelPhase::Finished, 0);
    for (int32 I=0; I<2; ++I)
    {
        auto* PS = Players[I]->GetPlayerState<AD2PlayerState>();
        PS->RespawnAt = 0;
        CastChecked<AD2PlayerController>(Players[I].Get())->ClientResult(RoundId, PS->Points,
            Players[1-I]->GetPlayerState<AD2PlayerState>()->Points);
    }
}

void AD2GameMode::Advance()
{
    auto* State = GetGameState<AD2GameState>();
    if (State->Phase == EDuelPhase::Finished) return;
    if (State->SecondsLeft() == 0)
    {
        if (State->Phase == EDuelPhase::Countdown) SetPhase(EDuelPhase::Playing, Duel::Seconds);
        else if (State->Phase == EDuelPhase::Playing) { Finish(); return; }
    }
    for (const auto& Player : Players)
    {
        if (!Player.IsValid()) continue;
        const double At = Player->GetPlayerState<AD2PlayerState>()->RespawnAt;
        if (At > 0 && State->GetServerWorldTimeSeconds() >= At) ResetPawn(Player.Get());
    }
}

void AD2GameMode::RegisterTag(AD2Character* From, AActor* Target)
{
    auto* State = GetGameState<AD2GameState>();
    auto* PS = From->GetPlayerState<AD2PlayerState>();
    if (!State->CanPlay() || !PS || From->Health <= 0 || Target == From) return;
    if (State->Phase == EDuelPhase::Waiting)
    {
        if (!PracticeTargets.Contains(Target)) return;
        ++PS->Points;
        GetGameInstance<UD2GameInstance>()->RewardPractice();
        From->ClientConfirm();
        SetTargets(false);
        AActor* Next = PracticeTargets[PS->Points % PracticeTargets.Num()];
        Next->SetActorHiddenInGame(false);
        Next->SetActorEnableCollision(true);
        return;
    }
    auto* Other = Cast<AD2Character>(Target);
    if (!Other || Other->Health <= 0) return;
    auto* Victim = Other->GetPlayerState<AD2PlayerState>();
    if (!Victim || Victim == PS) return;
    From->ClientConfirm();
    const auto* Item = From->ActiveItem();
    if (!Item) return;
    Other->Health = FMath::Max(0, Other->Health - Item->Power);
    Other->ForceNetUpdate();
    if (Other->Health == 0)
    {
        Other->Freeze();
        Victim->RespawnAt = State->GetServerWorldTimeSeconds() + Duel::Respawn;
        Victim->ForceNetUpdate();
        ++PS->Points;
        PS->ForceNetUpdate();
        if (PS->Points >= Duel::Goal) Finish();
    }
}

void AD2GameMode::RequestRematch(AD2PlayerState* Player)
{
    if (!Player || GetGameState<AD2GameState>()->Phase != EDuelPhase::Finished || Players.Num() != 2) return;
    Player->bReadyAgain = true;
    Player->ForceNetUpdate();
    for (const auto& P : Players)
        if (!P->GetPlayerState<AD2PlayerState>()->bReadyAgain) return;
    ResetRound();
}
