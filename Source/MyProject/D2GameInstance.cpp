#include "D2GameInstance.h"
#include "D2Match.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"

void UD2GameInstance::Init()
{
    Super::Init();
    Catalog = UD2Catalog::LoadCatalog();
    checkf(Catalog && Catalog->Items.Num() == 24, TEXT("Missing Dock catalog"));
    bool bRecovered = false;
    Profile = UD2ProfileSave::Read(*Catalog, bRecovered, bReadOnlyProfile);
    if (bReadOnlyProfile) SaveNotice = TEXT("อ่านเซฟไม่ได้ เก็บไฟล์เดิมไว้และงดบันทึกชั่วคราว");
    else if (bRecovered) SaveNotice = TEXT("กู้โปรไฟล์จากไฟล์สำรองแล้ว");
    Profile->Data.Refresh(Dock::Today());
    GEngine->OnNetworkFailure().AddUObject(this, &UD2GameInstance::NetworkFailure);
    GEngine->OnTravelFailure().AddUObject(this, &UD2GameInstance::TravelFailure);
    GConfig->GetFloat(TEXT("WarehouseDuel"), TEXT("Sensitivity"), Sensitivity, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("WarehouseDuel"), TEXT("Volume"), Volume, GGameUserSettingsIni);
    Sensitivity = FMath::Clamp(Sensitivity, .25f, 3.f);
    Volume = FMath::Clamp(Volume, 0.f, 1.f);
    FApp::SetVolumeMultiplier(Volume);
}

void UD2GameInstance::Shutdown()
{
    GEngine->OnNetworkFailure().RemoveAll(this);
    GEngine->OnTravelFailure().RemoveAll(this);
    Super::Shutdown();
}

bool UD2GameInstance::Commit(const FD2Progress& Next)
{
    if (bReadOnlyProfile) return false;
    const FD2Progress Previous = Stats();
    Profile->Data = Next;
    if (!Profile->Write())
    {
        Profile->Data = Previous;
        SaveNotice = TEXT("บันทึกไม่ได้ กรุณาตรวจพื้นที่ว่าง");
        return false;
    }
    SaveNotice.Reset();
    return true;
}

void UD2GameInstance::RewardMatch(FGuid Id, int32 Mine, int32 Theirs)
{
    FD2Progress Next = Stats();
    Next.Refresh(Dock::Today());
    if (!Next.Match(Id, Mine, Theirs)) return;
    const int32 Bonus = Next.GP - Stats().GP;
    const int32 Gained = Next.XP - Stats().XP;
    const bool bPromoted = Next.Rank() > Stats().Rank();
    if (!Commit(Next)) { Receipt = SaveNotice; return; }
    Receipt = FString::Printf(TEXT("+%d GP    /    +%d XP"), Bonus, Gained);
    if (bPromoted) Receipt += TEXT("   •   ยศใหม่ ") + Dock::RankName(Next.Rank());
}

void UD2GameInstance::RewardPractice()
{
    FD2Progress Next = Stats();
    Next.Refresh(Dock::Today());
    Next.Target(FDateTime::UtcNow().ToUnixTimestamp());
    Commit(Next);
}

void UD2GameInstance::RefreshDaily()
{
    FD2Progress Next = Stats();
    if (Next.Refresh(Dock::Today())) Commit(Next);
}

void UD2GameInstance::SaveOptions()
{
    GConfig->SetFloat(TEXT("WarehouseDuel"), TEXT("Sensitivity"), Sensitivity, GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("WarehouseDuel"), TEXT("Volume"), Volume, GGameUserSettingsIni);
    GConfig->Flush(false, GGameUserSettingsIni);
    FApp::SetVolumeMultiplier(Volume);
}

void UD2GameInstance::Host(bool bPractice)
{
    if (bConnecting) return;
    Message.Reset();
    UGameplayStatics::OpenLevel(this, FName(Duel::Arena), true, bPractice ? TEXT("") : TEXT("listen"));
}

void UD2GameInstance::Join(APlayerController* Player, FString Address)
{
    if (!Player || bConnecting) return;
    Address.TrimStartAndEndInline();
    if (!Duel::ValidHost(Address))
    {
        Message = TEXT("กรอก IPv4 ของโฮสต์จาก Tailscale");
        return;
    }
    bConnecting = true;
    LastAddress = Address;
    Message = TEXT("กำลังเชื่อมต่อ…");
    Player->ClientTravel(Address + TEXT(":7777"), TRAVEL_Absolute);
}

void UD2GameInstance::Leave()
{
    bConnecting = false;
    Message.Reset();
    UGameplayStatics::OpenLevel(this, FName(Duel::Menu), true);
}

void UD2GameInstance::NetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error)
{
    if (World && World->GetGameInstance() != this) return;
    if (World && World->GetNetMode() == NM_ListenServer && (Type == ENetworkFailure::ConnectionLost || Type == ENetworkFailure::ConnectionTimeout)) return;
    bConnecting = false;
    if (Error.Contains(TEXT("ROOM_FULL")) || Error.Contains(TEXT("Server full")))
        Message = TEXT("ห้องนี้มีผู้เล่นครบแล้ว");
    else if (Error.Contains(TEXT("PRIVATE_ROOM")))
        Message = TEXT("ห้องนี้รับเฉพาะการเชื่อมต่อผ่าน Tailscale");
    else if (Type == ENetworkFailure::ConnectionLost)
        Message = TEXT("ขาดการเชื่อมต่อกับโฮสต์");
    else
        Message = TEXT("เชื่อมต่อไม่ได้ ตรวจสอบ IP และ Tailscale");
    // The engine's disconnect handler travels back to GameDefaultMap.
}

void UD2GameInstance::TravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
    if (World && World->GetGameInstance() != this) return;
    bConnecting = false;
    Message = TEXT("เปิดฉากไม่ได้ โปรดตรวจสอบไฟล์เกม");
}
