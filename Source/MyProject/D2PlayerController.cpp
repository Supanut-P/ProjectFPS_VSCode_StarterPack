#include "D2PlayerController.h"
#include "D2Character.h"
#include "D2Match.h"
#include "D2GameInstance.h"
#include "Camera/CameraActor.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "D2UI.h"
#include "D2Showroom.h"

using namespace DockUI;

AD2PlayerController::AD2PlayerController()
{
    Ambience = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Game/Dock/Vent")).Object;
    RoundSound = ConstructorHelpers::FObjectFinder<USoundBase>(TEXT("/Game/Dock/Round")).Object;
}

void AD2PlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetGameInstance<UD2GameInstance>()) return;
    bAtMenu = UGameplayStatics::GetCurrentLevelName(this).EndsWith(TEXT("DuelMenu"));
    auto* GI = GetGameInstance<UD2GameInstance>();
    GI->bConnecting = false;
    if (bAtMenu)
    {
        bAutoManageActiveCameraTarget = false;
        for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It) { SetViewTarget(*It); break; }
    }
    else GI->Message.Reset();
    UGameplayStatics::PlaySound2D(this, Ambience, .65f);
    Show(bAtMenu ? EScreen::Home : EScreen::Play);
}

void AD2PlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AD2PlayerController::Escape);
}

void AD2PlayerController::RemoveLayer()
{
    if (Layer && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Layer.ToSharedRef());
    Layer.Reset();
    AddressBox.Reset();
}

void AD2PlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveLayer();
    if (IsValid(Stage)) Stage->Destroy();
    Super::EndPlay(Reason);
}

void AD2PlayerController::Escape()
{
    const auto* GI = GetGameInstance<UD2GameInstance>();
    if (!GI || GI->bConnecting) return;
    if (Screen == EScreen::Store || Screen == EScreen::Locker)
    {
        if (bConfirm) { bConfirm = false; Show(Screen); }
        else Show(bAtMenu ? EScreen::Home : EScreen::Results);
    }
    else if (Screen == EScreen::Profile || Screen == EScreen::Missions) Show(EScreen::Home);
    else if (Screen == EScreen::Join || Screen == EScreen::Options) Show(bAtMenu ? EScreen::Home : EScreen::Pause);
    else if (Screen == EScreen::Play) Show(EScreen::Pause);
    else if (Screen == EScreen::Pause) Show(EScreen::Play);
}

void AD2PlayerController::Show(EScreen Page)
{
    auto* View = GetWorld()->GetGameViewport();
    if (!View) return;
    RemoveLayer();
    Screen = Page;
    const bool bPlay = Page == EScreen::Play;
    const bool bShop = Screen == EScreen::Store || Screen == EScreen::Locker;
    if ((bShop || Screen == EScreen::Home) && !IsValid(Stage))
        Stage = GetWorld()->SpawnActor<AD2Showroom>(FVector(0,0,4300),FRotator::ZeroRotator);
    if (Screen == EScreen::Home) Layer = BuildLobby();
    else if (bShop) Layer = BuildArmory();
    else if (Screen == EScreen::Profile || Screen == EScreen::Missions) Layer = BuildProgress();
    else Layer = bPlay ? BuildHUD() : BuildMenu();
    View->AddViewportWidgetContent(Layer.ToSharedRef(), 20);
    bShowMouseCursor = !bPlay;
    ResetIgnoreMoveInput();
    ResetIgnoreLookInput();
    if (bPlay) SetInputMode(FInputModeGameOnly());
    else
    {
        SetIgnoreMoveInput(true);
        SetIgnoreLookInput(true);
        FInputModeGameAndUI Mode;
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false);
        if (AddressBox.IsValid()) Mode.SetWidgetToFocus(AddressBox);
        SetInputMode(Mode);
    }
}

void AD2PlayerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!IsLocalController()) return;
    auto* GI = GetGameInstance<UD2GameInstance>();
    if (!GI || !GI->Profile) return;
    if (FPlatformTime::Seconds() >= NextDailyCheck)
    {
        NextDailyCheck = FPlatformTime::Seconds() + 1;
        GI->RefreshDaily();
    }
    if (!bAtMenu && !bSentKit && PlayerState && GetWorld()->GetGameState<AD2GameState>())
    {
        bSentKit = true;
        ServerKit(GI->Stats().Kit,GI->Stats().Rank());
    }
#if !UE_BUILD_SHIPPING
    TickLoopbackTest();
    TickDockTest();
#endif
    if (bAtMenu || !IsLocalController()) return;
    if (const auto* State = GetWorld()->GetGameState<AD2GameState>())
    {
        if (LastPhase == int32(State->Phase)) return;
        LastPhase = int32(State->Phase);
        if (State->Phase == EDuelPhase::Playing || State->Phase == EDuelPhase::Finished)
            UGameplayStatics::PlaySound2D(this, RoundSound);
        if (State->Phase == EDuelPhase::Countdown) GI->Receipt.Reset();
        if (State->Phase == EDuelPhase::Finished) Show(EScreen::Results);
        else if (Screen == EScreen::Results || Screen == EScreen::Store || Screen == EScreen::Locker
            || State->Phase == EDuelPhase::Countdown) Show(EScreen::Play);
    }
}

void AD2PlayerController::ClientResult_Implementation(FGuid Round, int32 Mine, int32 Theirs)
{
    auto* GI = GetGameInstance<UD2GameInstance>();
    GI->RewardMatch(Round, Mine, Theirs);
    ServerKit(GI->Stats().Kit,GI->Stats().Rank());
}

void AD2PlayerController::ServerKit_Implementation(FD2Kit Kit, int32 Rank)
{
    auto* PS = GetPlayerState<AD2PlayerState>();
    const auto* State = GetWorld()->GetGameState<AD2GameState>();
    const auto* GI = GetGameInstance<UD2GameInstance>();
    if (!PS || !State || !GI || !Kit.Valid(*GI->Catalog) || PS->bReadyAgain) return;
    if (PS->bReceivedKit && State->Phase != EDuelPhase::Finished && State->Phase != EDuelPhase::Waiting) return;
    PS->Kit = Kit;
    PS->Rank = FMath::Clamp(Rank,0,9);
    PS->bReceivedKit = true;
    PS->ForceNetUpdate();
    PS->OnRep_Kit();
}

void AD2PlayerController::ServerReady_Implementation()
{
    if (auto* Mode = GetWorld()->GetAuthGameMode<AD2GameMode>())
        Mode->RequestRematch(GetPlayerState<AD2PlayerState>());
}

const AD2PlayerState* AD2PlayerController::Opponent() const
{
    if (const auto* State = GetWorld()->GetGameState<AD2GameState>())
        for (const auto& PS : State->PlayerArray)
            if (PS != PlayerState) return Cast<AD2PlayerState>(PS.Get());
    return nullptr;
}

FString AD2PlayerController::ScoreLine() const
{
    const auto* Self = GetPlayerState<AD2PlayerState>();
    const auto* Other = Opponent();
    return FString::Printf(TEXT("%02d   /   %02d"), Self ? Self->Points : 0, Other ? Other->Points : 0);
}

TSharedRef<SWidget> AD2PlayerController::BuildMenu()
{
    auto* GI = GetGameInstance<UD2GameInstance>();
    TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
    auto Add = [List](TSharedRef<SWidget> Row, float Margin = 4.f)
    {
        List->AddSlot().AutoHeight().Padding(0, Margin)[Row];
    };
    auto Item = [Add](const FString& Name, TFunction<void()> Fn, bool Primary = false)
    {
        Add(Button(Label(Name, 16, Primary ? Ink : FLinearColor::White), Fn, Primary));
    };
    Add(Label(TEXT("01    /    INDUSTRIAL DISTRICT"), 11, Amber, true));
    Add(Label(TEXT("WAREHOUSE"), 37, FLinearColor::White, true), 0);
    Add(Label(TEXT("DUEL"), 37, Amber, true), 0);
    Add(Panel(SNew(SBox).HeightOverride(2), FMargin(0), Amber), 15);

    if (Screen == EScreen::Join)
    {
        Add(Label(TEXT("กรอก Tailscale IPv4 ของโฮสต์"), 16));
        Add(SAssignNew(AddressBox, SEditableTextBox)
            .Font(Font(18,true)).Padding(FMargin(14,12))
            .HintText(FText::FromString(TEXT("100.x.x.x")))
            .Text(FText::FromString(GI->LastAddress))
            .OnTextCommitted_Lambda([this,GI](const FText& Input, ETextCommit::Type Reason) {
                if (Reason == ETextCommit::OnEnter) GI->Join(this,Input.ToString());
            }));
        Item(TEXT("เชื่อมต่อ"), [this,GI]() { GI->Join(this,AddressBox->GetText().ToString()); }, true);
        Item(TEXT("กลับ"), [this]() { Escape(); });
    }
    else if (Screen == EScreen::Options)
    {
        auto* Settings = GEngine->GetGameUserSettings();
        Add(Label(TEXT("คลิกเพื่อเปลี่ยนค่า"), 14, Mist));
        Add(Button(Live([GI]() { return FString::Printf(TEXT("ความไวเมาส์     %.2f"),GI->Sensitivity); },16),
            [GI]() { GI->Sensitivity = GI->Sensitivity >= 3.f ? .25f : GI->Sensitivity + .25f; GI->SaveOptions(); }));
        Add(Button(Live([GI]() { return FString::Printf(TEXT("ระดับเสียง     %d%%"),FMath::RoundToInt(GI->Volume*100)); },16),
            [GI]() { GI->Volume = (FMath::RoundToInt(GI->Volume*10) + 1) % 11 / 10.f; GI->SaveOptions(); }));
        Add(Button(Live([Settings]() {
            FIntPoint Res = Settings->GetScreenResolution();
            return FString::Printf(TEXT("ความละเอียด     %d × %d"), Res.X, Res.Y);
        },16), [Settings]() {
            const int32 Width = Settings->GetScreenResolution().X;
            const auto Desktop = Settings->GetDesktopResolution();
            FIntPoint Next = Width < 1600 ? FIntPoint(1600,900) : Width < 1920 ? FIntPoint(1920,1080) : FIntPoint(1280,720);
            if (Next.X > Desktop.X || Next.Y > Desktop.Y) Next = FIntPoint(1280,720);
            Settings->SetScreenResolution(Next);
            Settings->SetFullscreenMode(EWindowMode::Windowed);
            Settings->ApplySettings(false);
        }));
        Add(Button(Live([Settings]() {
            const TCHAR* Names[] = {TEXT("ต่ำ"),TEXT("กลาง"),TEXT("สูง"),TEXT("สูงมาก"),TEXT("พิเศษ")};
            const int32 Quality = Settings->GetOverallScalabilityLevel();
            return FString(TEXT("กราฟิก     ")) + (Quality >= 0 && Quality < 5 ? Names[Quality] : TEXT("กำหนดเอง"));
        },16), [Settings]() {
            Settings->SetOverallScalabilityLevel((Settings->GetOverallScalabilityLevel()+1)%4);
            Settings->ApplySettings(false);
        }));
        Item(TEXT("เสร็จสิ้น"), [this]() { Escape(); }, true);
    }
    else if (Screen == EScreen::Results)
    {
        Add(Live([this]() -> FString {
            const auto* Me = GetPlayerState<AD2PlayerState>();
            const auto* Them = Opponent();
            if (!Me || !Them) return TEXT("จบการแข่งขัน");
            return Me->Points == Them->Points ? TEXT("เสมอ") : Me->Points > Them->Points ? TEXT("คุณชนะ") : TEXT("คุณแพ้");
        },26));
        Add(Live([this]() { return ScoreLine(); },30,Amber,true));
        Add(Live([GI]() { return GI->Receipt; },16,Amber));
        Add(Live([GI]() { return FString::Printf(TEXT("Lv.%d   %s   •   %d / 500 XP"),GI->Stats().Level(),
            *Dock::RankName(GI->Stats().Rank()),GI->Stats().Level()==50 ? 500 : GI->Stats().XP%500); },14,Mist));
        Item(TEXT("จัดชุดก่อนเล่นต่อ"),[this]() {
            const auto* PS = GetPlayerState<AD2PlayerState>();
            if (PS && !PS->bReadyAgain) Browse(EScreen::Locker,0);
        });
        Add(Button(Live([this]() {
            const auto* Me = GetPlayerState<AD2PlayerState>();
            return FString(Me && Me->bReadyAgain ? TEXT("รอเพื่อนยืนยัน…") : TEXT("เล่นอีกครั้ง"));
        },16,Ink), [this]() { ServerReady(); }, true));
        Item(TEXT("กลับเมนูหลัก"), [GI]() { GI->Leave(); });
    }
    else
    {
        Add(Label(TEXT("การแข่งขันยังดำเนินอยู่"),14,Mist));
        Item(TEXT("เล่นต่อ"), [this]() { Show(EScreen::Play); }, true);
        Item(TEXT("ตั้งค่า"), [this]() { Show(EScreen::Options); });
        Item(TEXT("กลับเมนูหลัก"), [GI]() { GI->Leave(); });
    }
    Add(Live([GI]() { return GI->Message; },13,Amber), 8);
    Add(Label(TEXT("1 V 1     /     05:00     /     V 1.1.0"), 11, Mist, true));
    return SNew(SOverlay)
        + SOverlay::Slot()[Panel(SNew(SBox), FMargin(0), FLinearColor(.003f,.009f,.014f,.28f))]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(55,18)
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [SNew(SBox).WidthOverride(426)[Panel(List,FMargin(34,25))]]];
}

TSharedRef<SWidget> AD2PlayerController::BuildHUD()
{
    const FMargin Edge(28,24);
    auto Status = Live([this]() -> FString {
        const auto* State = GetWorld()->GetGameState<AD2GameState>();
        if (!State) return TEXT("กำลังเชื่อมต่อ");
        if (State->Phase == EDuelPhase::Waiting)
            return State->bSolo ? TEXT("สนามฝึกซ้อม") : TEXT("รอเพื่อนเข้าห้อง • ซ้อมได้เลย");
        const int32 Seconds = State->SecondsLeft();
        return FString::Printf(TEXT("%02d:%02d"),Seconds/60,Seconds%60);
    },17,Amber);
    auto Center = Live([this]() -> FString {
        const auto* State = GetWorld()->GetGameState<AD2GameState>();
        const auto* Me = GetPlayerState<AD2PlayerState>();
        if (!State || !Me) return TEXT("");
        if (State->Phase == EDuelPhase::Countdown)
            return FString::Printf(TEXT("เริ่มใน %d"),State->SecondsLeft());
        if (Me->RespawnAt > 0)
            return FString::Printf(TEXT("เกิดใหม่ใน %d"), FMath::Clamp(FMath::CeilToInt32(Me->RespawnAt-State->GetServerWorldTimeSeconds()), 0, Duel::Respawn));
        return TEXT("");
    },24,Amber);
    auto Reticle = SNew(STextBlock).Font(Font(21,true)).Text(FText::FromString(TEXT("+")))
        .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(FLinearColor::Black)
        .ColorAndOpacity_Lambda([this]() -> FSlateColor {
            const auto* Avatar = GetPawn<AD2Character>();
            if (!Avatar || Avatar->Health <= 0) return FLinearColor::Transparent;
            return Avatar->ConfirmUntil > GetWorld()->GetTimeSeconds() ? Amber : FLinearColor::White;
        });
    return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(Edge)
        [Panel(SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Status]
            + SVerticalBox::Slot().AutoHeight()[Live([this]() { return ScoreLine(); },21,FLinearColor::White,true)], FMargin(22,8))]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(Edge)
        [Panel(Live([this]() {
            const auto* Me = GetPlayerState<AD2PlayerState>();
            const auto* PingSource = HasAuthority() ? Opponent() : Me;
            return FString::Printf(TEXT("ESC    /    %d ms"), PingSource ? FMath::RoundToInt(PingSource->GetPingInMilliseconds()) : 0);
        },12,Mist,true), FMargin(14,9))]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Reticle]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0,0,0,149)[Center]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(Edge)
        [Panel(Live([this]() {
            const auto* Avatar = GetPawn<AD2Character>();
            return FString::Printf(TEXT("+   %03d   HP"), Avatar ? Avatar->Health : 0);
        },21,FLinearColor::White,true), FMargin(20,12))]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(Edge)
        [Panel(SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Live([this]() {
                const auto* Avatar = GetPawn<AD2Character>();
                const auto* Item = Avatar ? Avatar->ActiveItem() : nullptr;
                return Item ? FString::Printf(TEXT("%s    /    %s"),Avatar->Secondary() ? TEXT("1   [2]") : TEXT("[1]   2"), *Item->Title) : FString();
            },13,Mist,true)]
            + SVerticalBox::Slot().AutoHeight()[Live([this]() {
                const auto* Avatar = GetPawn<AD2Character>();
                return FString::Printf(TEXT("%02d  /  %02d     [ R ]"),Avatar ? Avatar->CurrentAmmo : 0,Avatar ? Avatar->MaxAmmo : 0);
            },21,Amber,true)], FMargin(20,12))]
        + SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Edge)
        [Panel(Live([this]() {
            const auto* Opp = Opponent();
            if (Opp) return FString(TEXT("คู่แข่ง   /   ")) + Dock::RankName(Opp->Rank);
            const auto& P = GetGameInstance<UD2GameInstance>()->Stats();
            const int64 Wait = FMath::Max<int64>(0,P.NextPractice-FDateTime::UtcNow().ToUnixTimestamp());
            return FString::Printf(TEXT("%d GP   •   ซ้อม %d / 20"),P.GP,P.Practice)
                + (Wait ? FString::Printf(TEXT("   •   รอ %d วิ"),int32(Wait)) : FString());
        },15),FMargin(14,9))];
}
