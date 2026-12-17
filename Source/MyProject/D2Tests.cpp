#include "D2Match.h"
#include "Animation/BlendSpace.h"
#include "Animation/AnimSequence.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/StaticMesh.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDockGaitTest, "WarehouseDuel.Motion.DirectionSamples",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDockGaitTest::RunTest(const FString& Parameters)
{
    const auto* Space = LoadObject<UBlendSpace>(nullptr,TEXT("/Game/Dawn/Animation/BS_DockMotion.BS_DockMotion"));
    if (!TestNotNull(TEXT("directional motion"),Space)) return false;
    TSet<FString> Used;
    for (const auto& Sample : Space->GetBlendSamples())
    {
        if (!TestNotNull(TEXT("motion clip"),Sample.Animation.Get())) return false;
        TestTrue(TEXT("same skeleton"), Sample.Animation->GetSkeleton()==Space->GetSkeleton());
        const auto& P = Sample.SampleValue;
        FString Expected = TEXT("MF_Rifle_Idle_ADS");
        if (!P.IsNearlyZero())
        {
            const double Outer = FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y));
            TestTrue(TEXT("walk or jog ring"),Outer==.5 || Outer==1.);
            Expected = Outer==.5 ? TEXT("MF_Rifle_Walk") : TEXT("MF_Rifle_Jog");
            if (P.X!=0) Expected += P.X>0 ? TEXT("_Fwd") : TEXT("_Bwd");
            if (P.Y!=0) Expected += P.Y>0 ? TEXT("_Right") : TEXT("_Left");
        }
        TestEqual(TEXT("clip direction"), Sample.Animation->GetName(), Expected);
        Used.Add(Expected);
    }
    TestEqual(TEXT("sample count"), Space->GetBlendSamples().Num(), 17);
    TestEqual(TEXT("distinct poses"), Used.Num(), 17);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDuelAddressTest, "WarehouseDuel.Network.HostAddress",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDuelAddressTest::RunTest(const FString& Parameters)
{
    for (const TCHAR* IP : {TEXT("127.0.0.1"), TEXT("100.64.0.1"), TEXT("100.127.255.254")})
        TestTrue(IP, Duel::ValidHost(IP));
    for (const TCHAR* Bad : {TEXT(""), TEXT("100.63.0.1"), TEXT("100.128.0.1"), TEXT("100.65..3"),
        TEXT("100.65.1.256"), TEXT("100.65.1.01"), TEXT("100.65.1.1?listen"), TEXT("100.65.1.1:7777"),
        TEXT("100.65.1.1/Map"), TEXT("192.168.1.1"), TEXT("100.65.-1.1")})
        TestFalse(Bad, Duel::ValidHost(Bad));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDockProgressTest, "WarehouseDuel.Progress.Economy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDockProgressTest::RunTest(const FString& Parameters)
{
    FD2Progress P;
    TestTrue(TEXT("first day"),P.Refresh(20261213));
    FD2Item Item;
    Item.Code = TEXT("T04");
    Item.Price = 1200;
    TestFalse(TEXT("unaffordable"),P.Purchase(Item));
    Item.Price = 900;
    TestTrue(TEXT("purchase"),P.Purchase(Item));
    P.GP += 1000;
    TestFalse(TEXT("no duplicate"),P.Purchase(Item));
    TestEqual(TEXT("GP charged once"),P.GP,1100);
    TestTrue(TEXT("skin purchase"),P.BuySkin(1));
    TestFalse(TEXT("duplicate skin"),P.BuySkin(1));
    TestFalse(TEXT("rank only"),P.BuySkin(4));
    const auto Id = FGuid::NewGuid();
    TestTrue(TEXT("win"),P.Match(Id,10,0));
    TestFalse(TEXT("no duplicate result"),P.Match(Id,10,0));
    TestEqual(TEXT("win plus points mission"),P.GP,1100);
    P.Match(FGuid::NewGuid(),0,10);
    P.Match(FGuid::NewGuid(),1,1);
    TestEqual(TEXT("1 win 1 loss 1 draw"),P.Played(),3);
    TestEqual(TEXT("matches mission pays once"),P.GP,1725);
    TestEqual(TEXT("XP"),P.XP,520);
    for (int I=0; I<40; ++I) P.Target(1000);
    TestEqual(TEXT("practice cooldown and daily"),P.GP,1875);
    P.Target(1120);
    TestEqual(TEXT("next training award"),P.GP,1925);
    TestFalse(TEXT("no day rollback"),P.Refresh(20261212));
    TestTrue(TEXT("next day"),P.Refresh(20261214));
    TestEqual(TEXT("daily reset"),P.TargetsToday+P.MatchesToday+P.PointsToday,0);
    P.XP = 1999;
    P.Match(FGuid::NewGuid(),0,0);
    TestTrue(TEXT("promotion finish"),P.Skins.Contains(4));
    TestEqual(TEXT("promotion bonus"),P.GP,2700);
    P.XP = 24499;
    P.Match(FGuid::NewGuid(),0,0);
    TestEqual(TEXT("level cap"),P.Level(),50);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDockAssetsTest, "WarehouseDuel.Progress.Catalog",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDockAssetsTest::RunTest(const FString& Parameters)
{
    const auto* Catalog = UD2Catalog::LoadCatalog();
    if (!TestNotNull(TEXT("catalog"),Catalog)) return false;
    TSet<FName> Codes;
    TSet<UStaticMesh*> Meshes;
    int32 Counts[6] = {};
    for (const auto& Row : Catalog->Items)
    {
        if (!TestNotNull(TEXT("model"),Row.Model.Get())) return false;
        TestEqual(TEXT("Dawn catalog model"), Row.Model->GetOutermost()->GetName(),
            FString(TEXT("/Game/Dawn/Kit/SM_")) + Row.Code.ToString());
        Meshes.Add(Row.Model.Get());
        Codes.Add(Row.Code);
        if (!FMath::IsWithinInclusive(Row.Family,0,5)) return false;
        ++Counts[Row.Family];
        TestTrue(TEXT("valid values"),Row.Capacity>0 && Row.Power>0 && Row.Interval>0 && Row.Price>=0);
    }
    for (int Count : Counts) TestEqual(TEXT("family size"),Count,4);
    TestEqual(TEXT("24 distinct models"),Meshes.Num(),24);
    TestEqual(TEXT("unique codes"),Codes.Num(),24);
    FD2Kit Kit;
    TestTrue(TEXT("starter defaults"),Kit.Valid(*Catalog));
    Kit.Secondary = Kit.Primary;
    TestFalse(TEXT("wrong slot"),Kit.Valid(*Catalog));
    Kit.Secondary = TEXT("Unknown");
    TestFalse(TEXT("unknown model"),Kit.Valid(*Catalog));
    return true;
}
#endif

#if !UE_BUILD_SHIPPING
#include "D2Character.h"
#include "D2GameInstance.h"
#include "D2PlayerController.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "D2Showroom.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/CameraActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"

static bool VerifyShiftArena(UWorld* World, bool bWaiting)
{
    int32 Targets = 0;
    int32 Crates = 0;
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        TInlineComponentArray<UStaticMeshComponent*> Parts(*It);
        for (const auto* Part : Parts)
        {
            const UStaticMesh* Mesh = Part->GetStaticMesh();
            if (!Mesh) continue;
            if (Mesh->GetFName() == TEXT("SM_Crate") && Part->IsVisible()) ++Crates;
            if (Mesh->GetFName() != TEXT("SM_Beacon")) continue;
            if (It->IsHidden() == bWaiting || It->GetActorEnableCollision() != bWaiting
                || Part->GetCollisionEnabled() != ECollisionEnabled::NoCollision) return false;
            ++Targets;
        }
    }
    UE_LOG(LogTemp, Display, TEXT("SHIFT waiting=%d beacons=%d crates=%d"), bWaiting, Targets, Crates);
    return Targets == 4 && Crates == 14;
}

// Only the Development test processes opt in. No extra RPCs or network inputs.
void AD2PlayerController::TickLoopbackTest()
{
    static const bool Host = FParse::Param(FCommandLine::Get(), TEXT("DuelSmokeHost"));
    static const bool Guest = FParse::Param(FCommandLine::Get(), TEXT("DuelSmokeGuest"));
    if ((!Host && !Guest) || !GetWorld()->IsGameWorld() || !FParse::Param(FCommandLine::Get(),TEXT("unattended"))) return;
    const double Now = FPlatformTime::Seconds();
    static const double StartTime = Now;
    static bool bStarted = false;
    static int32 Rounds = 0;
    static double NextAction = 0;
    static bool bScored = false;
    static bool bRespawned = false;
    static TWeakObjectPtr<AD2Character> FirstGuest;
    static double KnockoutAt = 0;
    static bool bAwaitNextRound = false;
    static bool bLeaving = false;
    static bool bCaptured = false;
    const TCHAR* PeerLabel = Host ? TEXT("Host") : TEXT("Guest");
    if (Now - StartTime > 175)
    {
        UE_LOG(LogTemp, Error, TEXT("DUEL_TEST timeout %s rounds=%d"), PeerLabel, Rounds);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bAtMenu)
    {
        if (bLeaving)
        {
            UE_LOG(LogTemp, Display, TEXT("DUEL_TEST Guest returned to menu"));
            FPlatformMisc::RequestExit(false);
        }
        if (bStarted) return;
        if (Now - StartTime > 1 && !bCaptured)
        {
            FScreenshotRequest::RequestScreenshot(FString(PeerLabel) + TEXT("Menu.png"), true, false);
            bCaptured = true;
        }
        if (Now - StartTime < 2) return;
        bStarted = true;
        auto* Instance = GetGameInstance<UD2GameInstance>();
        Browse(EScreen::Store,Host ? 1 : 5);
        Selected = Host ? 5 : 21;
        BuyOrEquip();
        BuyOrEquip();
        BuyOrEquip();
        if (Instance->Stats().GP != 100)
        {
            UE_LOG(LogTemp, Error, TEXT("DUEL_TEST initial purchase failed"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (Host) Instance->Host(false);
        else Instance->Join(this, TEXT("127.0.0.1"));
        return;
    }
    auto* State = GetWorld()->GetGameState<AD2GameState>();
    auto* Self = GetPlayerState<AD2PlayerState>();
    if (!State || !Self || bLeaving) return;
    if (Host && State->Phase == EDuelPhase::Waiting)
    {
        static bool bListening = false;
        if (!bListening && GetNetMode() == NM_ListenServer && GetPawn())
        {
            if (!VerifyShiftArena(GetWorld(),true)) { FPlatformMisc::RequestExit(false); return; }
            bListening = true;
            UE_LOG(LogTemp, Display, TEXT("DUEL_TEST Host listening"));
        }
        if (Rounds == 3 && State->PlayerArray.Num() == 1 && Self->Points == 0 && GetPawn())
        {
            if (!VerifyShiftArena(GetWorld(),true)) { FPlatformMisc::RequestExit(false); return; }
            UE_LOG(LogTemp, Display, TEXT("DUEL_TEST Host back to practice"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const auto* Other = Opponent();
    auto* Mine = GetPawn<AD2Character>();
    if (!Other || !Mine || State->PlayerArray.Num() != 2) return;
    auto* Peer = Cast<AD2Character>(Other->GetPawn());
    if (State->Phase == EDuelPhase::Countdown)
    {
        if (Self->Points != 0 || Other->Points != 0) return;
        bAwaitNextRound = false;
        NextAction = Now + 2;
    }
    if (State->Phase == EDuelPhase::Playing && !bAwaitNextRound)
    {
        static double SwitchTime = 0;
        static bool bSlotTest = false;
        const auto* HostPS = Host ? Self : Other;
        const auto* GuestPS = Guest ? Self : Other;
        if (Rounds < 2 && (HostPS->Kit.Primary != TEXT("W02") || GuestPS->Kit.Secondary != TEXT("N02"))) return;
        if (Rounds == 2 && GuestPS->Kit.Finish != 1) return;
        if (Rounds == 0 && !bSlotTest)
        {
            if (!Peer || !Mine->ActiveItem()) return;
            if (!SwitchTime)
            {
                Mine->ChooseSecondary();
                SwitchTime = Now;
                NextAction = Now + 3;
            }
            if (Now-SwitchTime > .5 && Mine->Secondary() && Peer->Secondary())
            {
                UE_LOG(LogTemp,Display,TEXT("DUEL_TEST %s both slots replicated"),PeerLabel);
                FScreenshotRequest::RequestScreenshot(FString(PeerLabel)+TEXT("Secondary.png"),true,false);
                bSlotTest = true;
            }
            return;
        }
        if (Rounds == 0 && Mine->Secondary() && Now-SwitchTime > 1.3) Mine->ChoosePrimary();
        if (Rounds == 0 && (Mine->Secondary() || (Peer && Peer->Secondary()))) return;
        static int32 SeenRound = -1;
        if (Peer && Mine->Health == 100 && Peer->Health == 100 && SeenRound != Rounds)
        {
            if (Rounds == 0) FirstGuest = Guest ? Mine : Peer;
            SeenRound = Rounds;
            if (Host && !VerifyShiftArena(GetWorld(),false)) { FPlatformMisc::RequestExit(false); return; }
            UE_LOG(LogTemp, Display, TEXT("DUEL_TEST %s playing round=%d players=2 time=%d"), PeerLabel, Rounds+1, State->SecondsLeft());
            if (Rounds == 0) FScreenshotRequest::RequestScreenshot(FString(PeerLabel) + TEXT("Duel.png"), true, false);
        }
        if (Rounds == 0 && Other->Points + Self->Points == 1)
        {
            const auto* Loser = Guest ? Self : Other;
            if (Loser->RespawnAt > 0 && !bScored)
            {
                bScored = true;
                KnockoutAt = Now;
                UE_LOG(LogTemp, Display, TEXT("DUEL_TEST %s score replicated"), PeerLabel);
            }
            const auto* Reborn = Guest ? Mine : Peer;
            if (bScored && !bRespawned && Reborn && FirstGuest.Get() != Reborn && !Loser->RespawnAt && Reborn->Health == 100)
            {
                bRespawned = true;
                UE_LOG(LogTemp, Display, TEXT("DUEL_TEST %s respawn confirmed delay=%.2f hp=100"), PeerLabel, Now - KnockoutAt);
                if (Host) NextAction = Now + 1.5; // Observe the fresh pawn on the client before the next simulated tag.
            }
        }
        // The last round is a timed draw. Cycle test fixtures through the two
        // actual pawns and check the resolved meshes independently at each end.
        if (Rounds == 2 && Peer)
        {
            const auto& Items = GetGameInstance<UD2GameInstance>()->Catalog->Items;
            // Let both cameras settle before capturing any items. Use the open
            // center lane to check silhouette and finish at three distances.
            static constexpr int32 Ranges[] = { 1500, 750, 260 };
            static int32 RangeIndex = 0;
            static double StableSince = 0;
            if (RangeIndex < UE_ARRAY_COUNT(Ranges))
            {
                const int32 Range = Ranges[RangeIndex];
                const FVector A(-750,90,98);
                const FVector B = A + FVector(Range,0,0);
                if (Host && Now >= NextAction)
                {
                    Mine->SetActorLocation(A);
                    Peer->SetActorLocation(B);
                    SetControlRotation(FRotator::ZeroRotator);
                    Peer->GetController()->ClientSetRotation(FRotator(0,180,0),true);
                    NextAction = Now + 1.;
                }
                const bool InPlace = Mine->GetActorLocation().Equals(Host ? A : B,5.)
                    && Peer->GetActorLocation().Equals(Host ? B : A,5.)
                    && GetControlRotation().Vector().X * (Host ? 1. : -1.) > .99;
                if (!InPlace) StableSince = 0;
                else if (!StableSince) StableSince = Now;
                else if (Now-StableSince > .45)
                {
                    FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%sRange%d.png"),PeerLabel,Range),true,false);
                    UE_LOG(LogTemp,Display,TEXT("DUEL_TEST %s range=%d"),PeerLabel,Range);
                    ++RangeIndex;
                    StableSince = 0;
                }
                return;
            }
            static int32 Fixture = 0;
            static TSet<FName> Verified;
            const auto* Current = Mine->ActiveItem();
            auto HasModel = [](AD2Character* Actor,const FD2Item* Item,bool bOwn)
            {
                const auto* Body = Actor->GetMesh();
                if (!Body->bOwnerNoSee || !Body->GetSkeletalMeshAsset()
                    || Body->GetSkeletalMeshAsset()->GetFName() != FName(TEXT("SKM_Dock07"))) return false;
                TInlineComponentArray<UStaticMeshComponent*> Parts(Actor);
                bool Equipped = false, Gloves = false;
                for (const auto* Part : Parts)
                {
                    const auto Mesh = Part->GetStaticMesh();
                    if (Mesh==Item->Model && Part->bOnlyOwnerSee==bOwn && Part->bOwnerNoSee!=bOwn)
                        Equipped = bOwn || (Part->GetAttachParent()==Body && Part->GetAttachSocketName()==TEXT("hand_r"));
                    if (Mesh && Mesh->GetFName()==FName(TEXT("SM_Dock07Gloves")) && Part->bOnlyOwnerSee
                        && !Part->bOwnerNoSee && Part->GetMaterial(0)==Mesh->GetMaterial(0)) Gloves = true;
                }
                return Equipped && Gloves;
            };
            if (Current && Current == Peer->ActiveItem() && !Verified.Contains(Current->Code)
                && HasModel(Mine,Current,true) && HasModel(Peer,Current,false))
            {
                Verified.Add(Current->Code);
                if (Verified.Num()==24)
                    UE_LOG(LogTemp,Display,TEXT("DUEL_TEST %s verified 24 models first and third person with DOCK07 body and gloves"),PeerLabel);
                FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%sKit%d.png"),PeerLabel,Verified.Num()),true,false);
            }
            if (Host && Now >= NextAction && Fixture <= Items.Num())
            {
                for (auto* Avatar : {Mine, Peer})
                {
                    auto* PS = Avatar->GetPlayerState<AD2PlayerState>();
                    const bool Side = Fixture<Items.Num() && Items[Fixture].Secondary();
                    if (Fixture==Items.Num())
                    {
                        PS->Kit.Primary = Avatar==Mine ? TEXT("W02") : TEXT("V01");
                        PS->Kit.Secondary = Avatar==Mine ? TEXT("S01") : TEXT("N02");
                    }
                    else (Side ? PS->Kit.Secondary : PS->Kit.Primary) = Items[Fixture].Code;
                    if (Side) Avatar->ChooseSecondary(); else Avatar->ChoosePrimary();
                    PS->OnRep_Kit();
                    PS->ForceNetUpdate();
                }
                ++Fixture;
                NextAction = Now+.55;
                return;
            }
        }
        if (!Host || !Peer || Now < NextAction || Peer->Health <= 0) return;
        // Exercise the real server rules with synthetic tag events. Round two
        // uses the opposite scorer. Round three exercises timeout and tie.
        if (Rounds == 2)
        {
            State->EndsAt = FMath::Min(State->EndsAt, State->GetServerWorldTimeSeconds() + 2.0);
            State->ForceNetUpdate();
        }
        else if (auto* Mode = GetWorld()->GetAuthGameMode<AD2GameMode>())
        {
            Mode->RegisterTag(Rounds == 0 ? Mine : Peer, Rounds == 0 ? Peer : Mine);
        }
        NextAction = Now + .22;
    }
    if (State->Phase != EDuelPhase::Finished || Screen != EScreen::Results) return;
    if (!bAwaitNextRound)
    {
        auto* GI = GetGameInstance<UD2GameInstance>();
        const auto& Progress = GI->Stats();
        if (Progress.Played() != Rounds+1) return;
        if (Rounds==2)
        {
            if (Progress.GP != (Host ? 1125 : 725) || Progress.XP != 520) return;
            UE_LOG(LogTemp, Display, TEXT("DUEL_TEST %s rewards verified gp=%d xp=%d"),PeerLabel,Progress.GP,Progress.XP);
        }
        const int32 Expected = Rounds == 2 ? 0 : Duel::Goal;
        if (Self->Points + Other->Points != Expected || !bRespawned) return;
        if (Self->Points != ((Rounds == 0) == Host ? Expected : 0)) return;
        ++Rounds;
        UE_LOG(LogTemp, Display, TEXT("DUEL_TEST %s finished round=%d self=%d other=%d"), PeerLabel, Rounds, Self->Points, Other->Points);
        FScreenshotRequest::RequestScreenshot(FString(PeerLabel) + FString::Printf(TEXT("Result%d.png"),Rounds), true, false);
        bAwaitNextRound = true;
        NextAction = Now + 1.5;
    }
    if (Now < NextAction) return;
    if (Rounds < 3)
    {
        if (Guest && Rounds == 2)
        {
            Browse(EScreen::Store,6);
            Swatch=1;
            BuyOrEquip();
            BuyOrEquip();
            BuyOrEquip();
            Escape();
        }
        ServerReady();
        NextAction = Now + 5;
    }
    else if (Guest)
    {
        bLeaving = true;
        GetGameInstance<UD2GameInstance>()->Leave();
    }
}

void AD2PlayerController::TickDockTest()
{
    static const bool Motion = FParse::Param(FCommandLine::Get(), TEXT("DockMotion"));
    static const bool Inspect = FParse::Param(FCommandLine::Get(), TEXT("DockInspect"));
    static const bool Restore = FParse::Param(FCommandLine::Get(), TEXT("DockRestore"));
    static const bool Bench = FParse::Param(FCommandLine::Get(), TEXT("DockBench"));
    if ((!Inspect && !Restore && !Bench && !Motion) || !GetWorld()->IsGameWorld() || !FParse::Param(FCommandLine::Get(),TEXT("unattended"))) return;
    auto* GI = GetGameInstance<UD2GameInstance>();
    static int32 Step = 0;
    const double Now = FPlatformTime::Seconds();
    static double Next = Now + 2;
    if (Now < Next) return;
    auto Shot = [](FString Name) { FScreenshotRequest::RequestScreenshot(Name+TEXT(".png"),true,false); };
    if (Inspect && FParse::Param(FCommandLine::Get(),TEXT("DockRoute")))
    {
        if (GetNetMode()!=NM_Standalone) return;
        if (bAtMenu)
        {
            if (!Step) { GI->Host(true); Step=1; Next=Now+3; }
            return;
        }
        auto* Avatar = GetPawn<AD2Character>();
        if (!Avatar || !Step) return;
        const int32 Frame = Step++ - 1;
        auto Place = [this,Avatar](FVector Position, FRotator Direction)
        {
            Avatar->GetCharacterMovement()->StopMovementImmediately();
            Avatar->SetActorLocationAndRotation(Position, Direction, false, nullptr, ETeleportType::TeleportPhysics);
            SetControlRotation(Direction);
        };
        if (Frame < 80)
        {
            const int32 StartIndex = Frame/20;
            if (Frame%20==0)
            {
                int32 N = 0;
                for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
                {
                    if (N++ != StartIndex) continue;
                    Place(It->GetActorLocation(), It->GetActorRotation());
                    UE_LOG(LogTemp,Display,TEXT("DOCK_START %d %s %s"),StartIndex,*It->PlayerStartTag.ToString(),*It->GetActorLocation().ToString());
                }
            }
            if (Frame%20==18) Shot(FString::Printf(TEXT("Spawn%d"),StartIndex));
            return;
        }
        // Move along the normal collision geometry. Only reset between the three lanes.
        static double Highest = 0;
        static bool Ramp = false, Center = false;
        auto Position = Avatar->GetActorLocation();
        if (Frame==80) Place(FVector(-1000,1260,102),FRotator::ZeroRotator);
        if (Frame==195)
        {
            Ramp = Highest>220 && Position.Z<120 && Position.X>900;
            Place(FVector(-760,90,102),FRotator::ZeroRotator);
        }
        if (Frame==285)
        {
            Center = Position.X>680;
            Place(FVector(-1650,-370,102),FRotator(0,17,0));
        }
        if (Frame>=80 && Frame<195) Highest=FMath::Max(Highest,Position.Z);
        if (Frame<320) Avatar->AddMovementInput(FVector::ForwardVector,1.f);
        if (Frame==100 || Frame==134 || Frame==176 || Frame==226 || Frame==252 || Frame==301 || Frame==317)
            Shot(FString::Printf(TEXT("Lane%d"),Frame));
        if (Frame>=320)
        {
            UE_LOG(LogTemp,Display,TEXT("DOCK_ROUTE ramp=%d center=%d crates=%d height=%.1f end=%s"),
                Ramp, Center, Position.X>-1150,Highest,*Position.ToString());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (Inspect && FParse::Param(FCommandLine::Get(),TEXT("DockGallery")))
    {
        const auto& Items = GI->Catalog->Items;
        if (Step >= Items.Num()*3)
        {
            UE_LOG(LogTemp,Display,TEXT("DOCK_GALLERY rotated=%d"), Items.Num());
            FPlatformMisc::RequestExit(false);
            return;
        }
        const auto& Item = Items[Step/3];
        if (Step%3==0)
        {
            Filter = Item.Family;
            Selected = Step/3;
            Show(EScreen::Store);
        }
        else if (Step%3==1) Stage->Turn(128);
        else Shot(TEXT("View_")+Item.Code.ToString());
        Next = Now+.30;
        ++Step;
        return;
    }
    if (Motion)
    {
        // Capture a repeatable 30 Hz route from an isolated local practice profile.
        if (GetNetMode() != NM_Standalone) return;
        if (bAtMenu)
        {
            if (Step == 0) { GI->Host(true); Step = 1; Next = Now + 3; }
            return;
        }
        auto* Avatar = GetPawn<AD2Character>();
        auto* Input = Cast<UEnhancedPlayerInput>(PlayerInput);
        if (!Avatar || !Input || Step < 1) return;
        const int32 Frame = Step++ - 1;
        if (FParse::Param(FCommandLine::Get(),TEXT("DockObserver")))
        {
            static TWeakObjectPtr<ACameraActor> Camera;
            if (!Camera.IsValid())
            {
                Camera = GetWorld()->SpawnActor<ACameraActor>();
                // Only the test observer ignores the targets between it and the pawn.
                for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
                    if (It->GetStaticMeshComponent()->GetStaticMesh()==Avatar->PracticeMesh.Get())
                        HiddenActors.Add(*It);
                SetViewTarget(Camera.Get());
            }
            const FVector Offset = Avatar->GetActorForwardVector()*250 + Avatar->GetActorRightVector()*36 + FVector(0,0,42);
            // Frame the standing and lowered poses during the capsule height transition.
            const FVector Focus = Avatar->GetActorLocation() + FVector(0,0,Avatar->bIsCrouched ? 20 : 0);
            Camera->SetActorLocationAndRotation(Focus+Offset,(-Offset).Rotation());
            const auto* Mesh = Avatar->GetMesh();
            auto Height = [Mesh](FName Bone) { return Mesh->GetSocketTransform(Bone, RTS_Component).GetTranslation().Z; };
            const double Hip = Height(TEXT("pelvis"));
            const double Left = Height(TEXT("foot_l"));
            const double Right = Height(TEXT("foot_r"));
            static double Standing = 0.;
            if (Frame == 8) Standing = Hip;
            if (Frame == 8 || Frame == 60 || Frame == 157 || Frame == 177)
                UE_LOG(LogTemp,Display,TEXT("DOCK_POSE frame=%d hip=%.1f left=%.1f right=%.1f"),Frame,Hip,Left,Right);
            if (Frame == 60 && Avatar->GetCharacterMovement()->IsFalling() && Left > 26 && Right > 15)
                UE_LOG(LogTemp,Display,TEXT("DOCK_AIR feet lifted"));
            if (Frame == 157 && Avatar->bIsCrouched && Hip < Standing - 40 && FMath::Max(Left, Right) < 20)
                UE_LOG(LogTemp,Display,TEXT("DOCK_CROUCH lowered"));
            if (Frame == 177 && !Avatar->bIsCrouched && FMath::Abs(Hip - Standing) < 3)
                UE_LOG(LogTemp,Display,TEXT("DOCK_CROUCH recovered"));
        }
        static bool ForwardPose = false, BackPose = false, LeftPose = false, RightPose = false;
        if (auto* Anim = Avatar->GetMesh()->GetSingleNodeInstance())
        {
            FVector Pose, Filtered;
            Anim->GetBlendSpaceState(Pose,Filtered);
            ForwardPose |= Pose.X > .65;
            BackPose |= Pose.X < -.65;
            LeftPose |= Pose.Y < -.30;
            RightPose |= Pose.Y > .30;
        }
        static bool Walked = false, Ran = false, Jumped = false, Crouched = false;
        static bool Side = false, Back = false, Secondary = false;
        const FVector Speed = Avatar->GetVelocity();
        const FVector Local = Avatar->GetActorTransform().InverseTransformVectorNoScale(Speed);
        Walked |= Frame < 37 && Local.X > 150;
        Ran |= Local.X > Avatar->WalkSpeed + 20;
        Jumped |= Avatar->GetCharacterMovement()->IsFalling() && Speed.Z > 10;
        Crouched |= Avatar->bIsCrouched;
        Side |= FMath::Abs(Local.Y) > 100;
        Back |= Local.X < -100;
        Secondary |= Avatar->Secondary();
        if (Frame >= 180)
        {
            UE_LOG(LogTemp,Display,TEXT("DOCK_GAIT forward=%d backward=%d left=%d right=%d"),
                ForwardPose, BackPose, LeftPose, RightPose);
            UE_LOG(LogTemp,Display,TEXT("DOCK_MOTION walk=%d run=%d jump=%d crouch=%d side=%d back=%d switch=%d"),
                Walked, Ran, Jumped, Crouched, Side, Back, Secondary && !Avatar->Secondary());
            FPlatformMisc::RequestExit(false);
            return;
        }
        FVector2D Move = FVector2D::ZeroVector;
        if (Frame >= 12 && Frame < 55) Move.Y = 1;
        if (Frame >= 37 && Frame < 55) Input->InjectInputForAction(Avatar->SprintAction, FInputActionValue(true));
        if (Frame == 47) Input->InjectInputForAction(Avatar->JumpAction, FInputActionValue(true));
        if (Frame == 63) Avatar->ChooseSecondary();
        if (Frame >= 76 && Frame < 113) Move.Y = -1;
        if (Frame >= 114 && Frame < 127) Move.X = 1;
        if (Frame >= 127 && Frame < 140) Move.X = -1;
        if (Frame == 134) Avatar->ChoosePrimary();
        if (Frame >= 143 && Frame < 163) Input->InjectInputForAction(Avatar->CrouchAction, FInputActionValue(true));
        if (!Move.IsNearlyZero()) Input->InjectInputForAction(Avatar->MoveAction, Move);
        Shot(FString::Printf(TEXT("Dawn%03d"),Frame));
        return;
    }
    if (Bench)
    {
        if (bAtMenu && Step == 0)
        {
            auto* Settings = UGameUserSettings::GetGameUserSettings();
            Settings->SetOverallScalabilityLevel(1);
            Settings->SetVSyncEnabled(false);
            Settings->SetFrameRateLimit(0);
            Settings->ApplyNonResolutionSettings();
            GI->Host(true);
            ++Step;
            Next = Now + 8;
        }
        if (bAtMenu || !GetPawn()) return;
        static double Start = Now;
        static double Last = Now;
        static TArray<float> Samples;
        if (Now>Last) Samples.Add(float(Now-Last)*1000);
        Last = Now;
        SetControlRotation(FRotator(0, (Now-Start)*18.,0));
        if (Now-Start > 20)
        {
            Samples.Sort();
            const auto Size = GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
            UE_LOG(LogTemp,Display,TEXT("DOCK_BENCH %dx%d quality=%d vsync=%d cap=%.1f fps=%.2f p95_ms=%.2f samples=%d"),
                Size.X,Size.Y,UGameUserSettings::GetGameUserSettings()->GetOverallScalabilityLevel(),
                IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))->GetInt(),
                IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))->GetFloat(),
                Samples.Num()/(Now-Start),Samples[Samples.Num()*95/100],Samples.Num());
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (Restore)
    {
        const auto& P = GI->Stats();
        if (P.GP==100 && P.Kit.Primary==TEXT("V02") && P.Owned.Contains(TEXT("V02")))
            UE_LOG(LogTemp,Display,TEXT("DOCK_RESTORED gp=100 equipped=V02 backup=%d"),!GI->SaveNotice.IsEmpty());
        FPlatformMisc::RequestExit(false);
        return;
    }
    Next = Now+.5;
    if (bAtMenu)
    {
        switch(Step++)
        {
        case 0: Shot(TEXT("Lobby")); break;
        case 1: Browse(EScreen::Store,0); break;
        case 2: Shot(TEXT("Store")); break;
        case 3: Stage->Turn(64); break;
        case 4: Shot(TEXT("Rotate")); break;
        case 5: Selected=1; BuyOrEquip(); break;
        case 6: Shot(TEXT("Confirm")); break;
        case 7: BuyOrEquip(); BuyOrEquip(); break;
        case 8: Selected=2; BuyOrEquip(); break;
        case 9: Shot(TEXT("Poor")); break;
        case 10: Browse(EScreen::Locker,0); break;
        case 11: Shot(TEXT("Locker")); break;
        case 12: Browse(EScreen::Store,6); break;
        case 13: Shot(TEXT("Skins")); break;
        case 14: Show(EScreen::Missions); break;
        case 15: Shot(TEXT("Missions")); break;
        case 16: Show(EScreen::Profile); break;
        case 17: Shot(TEXT("Profile")); break;
        default:
            if (Step <= 30)
            {
                const int32 Family=(Step-19)/2;
                if (Step%2) Browse(EScreen::Store,Family);
                else Shot(FString::Printf(TEXT("Family%d"),Family));
            }
            else { Escape(); GI->Host(true); Next=Now+3; }
        }
    }
    else if (auto* Avatar = GetPawn<AD2Character>())
    {
        if (Step==31) Shot(TEXT("Practice"));
        if (Step==32) Avatar->ChooseSecondary();
        if (Step==33) Shot(TEXT("Side"));
        if (Step>=34)
        {
            if (Avatar->Secondary() && GI->Stats().GP==100 && GI->Stats().Kit.Primary==TEXT("V02"))
                UE_LOG(LogTemp,Display,TEXT("DOCK_INSPECT complete"));
            FPlatformMisc::RequestExit(false);
        }
        ++Step;
    }
}
#endif
