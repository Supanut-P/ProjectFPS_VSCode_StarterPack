#include "D2Profile.h"
#include "D2Match.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

UD2Catalog* UD2Catalog::LoadCatalog()
{
	return LoadObject<UD2Catalog>(nullptr, TEXT("/Game/Dawn/Kit/DA_Dawn.DA_Dawn"));
}

const FD2Item* UD2Catalog::Find(FName Code) const
{
	return Items.FindByPredicate([Code](const FD2Item& Item){ return Item.Code == Code; });
}

bool FD2Kit::Valid(const UD2Catalog& Catalog) const
{
	const FD2Item* A = Catalog.Find(Primary);
	const FD2Item* B = Catalog.Find(Secondary);
	return A && !A->Secondary() && B && B->Secondary() && Finish >= 0 && Finish < Dock::SkinCount;
}

int32 Dock::Today()
{
	const FDateTime Date = FDateTime::UtcNow() + FTimespan::FromHours(7);
	return Date.GetYear()*10000 + Date.GetMonth()*100 + Date.GetDay();
}

FString Dock::RankName(int32 Rank)
{
	static const TCHAR* Names[] = {TEXT("Recruit"),TEXT("Operator"),TEXT("Specialist"),TEXT("Veteran"),
		TEXT("Elite"),TEXT("Captain"),TEXT("Commander"),TEXT("Master"),TEXT("Grandmaster"),TEXT("Legend")};
	return Names[FMath::Clamp(Rank, 0, 9)];
}

FString Dock::FamilyName(int32 Family)
{
	static const TCHAR* Names[] = {TEXT("Vanguard"),TEXT("Swift"),TEXT("Titan"),TEXT("Specter"),TEXT("Spark"),TEXT("Nova")};
	return Names[FMath::Clamp(Family, 0, 5)];
}

FString Dock::SkinName(int32 Skin)
{
	static const TCHAR* Names[] = {TEXT("Foundry"),TEXT("Lagoon"),TEXT("Inferno"),TEXT("Orchid"),
		TEXT("Cobalt"),TEXT("Oxide"),TEXT("Jade"),TEXT("Circuit"),TEXT("Cinder"),TEXT("Frost"),
		TEXT("Ultraviolet"),TEXT("Pearl"),TEXT("Aurum")};
	return Names[FMath::Clamp(Skin, 0, SkinCount-1)];
}

int32 Dock::SkinPrice(int32 Skin)
{
	return (Skin >= 1 && Skin <= 3) ? 200 + 200*Skin : 0;
}

FLinearColor Dock::Color(int32 Skin)
{
	static const FColor Palette[] = {
		{255,155,38},{32,213,207},{227,39,52},{248,109,229},{57,103,222},{183,97,50},{20,169,110},
		{171,235,39},{250,71,18},{110,189,245},{139,76,245},{246,245,224},{253,206,36}
	};
	return FLinearColor::FromSRGBColor(Palette[FMath::Clamp(Skin,0,SkinCount-1)]);
}

int32 FD2Progress::Mission(int32 Index) const
{
	return Index == 0 ? MatchesToday : Index == 1 ? PointsToday : TargetsToday;
}

bool FD2Progress::Refresh(int32 NewDay)
{
	if (NewDay <= Day) return false;
	Day = NewDay;
	MatchesToday = PointsToday = TargetsToday = 0;
	return true;
}

bool FD2Progress::Purchase(const FD2Item& Item)
{
	if (Item.Price <= 0 || GP < Item.Price || Owned.Contains(Item.Code)) return false;
	GP -= Item.Price;
	Owned.Add(Item.Code);
	return true;
}

bool FD2Progress::BuySkin(int32 Skin)
{
	const int32 Price = Dock::SkinPrice(Skin);
	if (!Price || GP < Price || Skins.Contains(Skin)) return false;
	GP -= Price;
	Skins.Add(Skin);
	return true;
}

void FD2Progress::Earn(int32 Coins, int32 Experience)
{
	const int32 Before = Rank();
	GP = FMath::Min(GP + Coins, 99999999);
	XP = FMath::Min(24500, XP + Experience);
	for (int32 R = Before + 1; R <= Rank(); ++R)
	{
		GP = FMath::Min(GP + 500, 99999999);
		Skins.AddUnique(3 + R);
	}
}

void FD2Progress::AdvanceMission(int32& Value, int32 Add, int32 Goal)
{
	if (Value >= Goal) return;
	Value = FMath::Min(Goal, Value + Add);
	if (Value == Goal) Earn(100,75);
}

bool FD2Progress::Match(FGuid Id, int32 Mine, int32 Theirs)
{
	if (!Id.IsValid() || Id == LastRound || !FMath::IsWithinInclusive(Mine,0,Duel::Goal)
		|| !FMath::IsWithinInclusive(Theirs,0,Duel::Goal)) return false;
	LastRound = Id;
	if (Mine > Theirs) { ++Wins; Earn(300,150); }
	else if (Mine < Theirs) { ++Losses; Earn(250,100); }
	else { ++Draws; Earn(275,120); }
	AdvanceMission(MatchesToday, 1, Dock::Goals[0]);
	AdvanceMission(PointsToday, Mine, Dock::Goals[1]);
	return true;
}

void FD2Progress::Target(int64 Now)
{
	AdvanceMission(TargetsToday, 1, Dock::Goals[2]);
	Practice = FMath::Min(20, Practice + 1);
	if (Practice == 20 && Now >= NextPractice)
	{
		Practice = 0;
		NextPractice = Now + 120;
		Earn(50,25);
	}
}

namespace
{
	FString ProfilePath()
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames/DockProfile.sav");
	}

	UD2ProfileSave* LoadChecked(const FString& Path, const UD2Catalog& Catalog)
	{
		TArray<uint8> Bytes;
		const int64 Size = IFileManager::Get().FileSize(*Path);
		if (Size < 12 || Size > 1024*1024 || !FFileHelper::LoadFileToArray(Bytes,*Path)
			|| Bytes.Num() != Size) return nullptr;
		uint32 Expected;
		FMemory::Memcpy(&Expected, Bytes.GetData() + Bytes.Num()-sizeof(Expected), sizeof(Expected));
		Bytes.SetNum(Bytes.Num() - sizeof(Expected));
		if (Expected != FCrc::MemCrc32(Bytes.GetData(), Bytes.Num())) return nullptr;
		auto* Save = Cast<UD2ProfileSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
		if (!Save || Save->Version != 1) return nullptr;
		const auto& P = Save->Data;
		if (!P.Kit.Valid(Catalog) || !P.Owned.Contains(P.Kit.Primary) || !P.Owned.Contains(P.Kit.Secondary)
			|| !P.Skins.Contains(P.Kit.Finish) || !FMath::IsWithinInclusive(P.GP,0,99999999)
			|| !FMath::IsWithinInclusive(P.XP,0,24500)) return nullptr;
		return Save;
	}
}

UD2ProfileSave* UD2ProfileSave::Read(const UD2Catalog& Catalog, bool& bRecovered, bool& bUnreadable)
{
	const FString Path = ProfilePath();
	bRecovered = bUnreadable = false;
	if (auto* Current = LoadChecked(Path, Catalog)) return Current;
	if (auto* Backup = LoadChecked(Path + TEXT(".bak"), Catalog))
	{
		bRecovered = true;
		return Backup;
	}
	bUnreadable = FPaths::FileExists(Path) || FPaths::FileExists(Path+TEXT(".bak"));
	return NewObject<UD2ProfileSave>();
}

bool UD2ProfileSave::Write() const
{
	TArray<uint8> Bytes;
	if (!UGameplayStatics::SaveGameToMemory(const_cast<UD2ProfileSave*>(this), Bytes)) return false;
	const uint32 Sum = FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
	Bytes.Append(reinterpret_cast<const uint8*>(&Sum),sizeof(Sum));
	const FString Path = ProfilePath();
	auto& Files = IFileManager::Get();
	Files.MakeDirectory(*FPaths::GetPath(Path),true);
	auto Commit = [&](const FString& Dest)
	{
		const FString Temp = Dest + TEXT(".tmp");
		return FFileHelper::SaveArrayToFile(Bytes,*Temp) && Files.Move(*Dest,*Temp,true);
	};
	if (!Commit(Path)) return false;
	if (!Commit(Path + TEXT(".bak"))) UE_LOG(LogTemp, Warning, TEXT("Dock profile backup unavailable"));
	return true;
}
