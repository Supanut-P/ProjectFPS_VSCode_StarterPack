#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/SaveGame.h"
#include "D2Profile.generated.h"

class UStaticMesh;

// IDs survive catalog reorderings. Family 0..3 is primary, 4..5 is secondary.
USTRUCT(BlueprintType)
struct FD2Item
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere) FName Code;
	UPROPERTY(EditAnywhere) FString Title;
	UPROPERTY(EditAnywhere) int32 Family = 0;
	UPROPERTY(EditAnywhere) int32 Price = 0;
	UPROPERTY(EditAnywhere) int32 Power = 25;
	UPROPERTY(EditAnywhere) int32 Capacity = 30;
	UPROPERTY(EditAnywhere) float Interval = .12f;
	UPROPERTY(EditAnywhere) float Spread = 0;
	UPROPERTY(EditAnywhere) TObjectPtr<UStaticMesh> Model;
	bool Secondary() const { return Family >= 4; }
};

UCLASS()
class UD2Catalog : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere) TArray<FD2Item> Items;
	UPROPERTY(EditAnywhere) TObjectPtr<UStaticMesh> Gloves;
	const FD2Item* Find(FName Code) const;
	static UD2Catalog* LoadCatalog();
};

namespace Dock
{
	inline constexpr int32 SkinCount = 13;
	inline constexpr int32 Goals[] = { 2, 5, 30 };
	int32 Today();
	int32 SkinPrice(int32 Skin);
	FLinearColor Color(int32 Skin);
	FString SkinName(int32 Skin);
	FString RankName(int32 Rank);
	FString FamilyName(int32 Family);
}

USTRUCT()
struct FD2Kit
{
	GENERATED_BODY()
	UPROPERTY() FName Primary = TEXT("V01");
	UPROPERTY() FName Secondary = TEXT("S01");
	UPROPERTY() int32 Finish = 0;
	bool Valid(const UD2Catalog& Catalog) const;
};

USTRUCT()
struct FD2Progress
{
	GENERATED_BODY()
	UPROPERTY() int32 GP = 1000;
	UPROPERTY() int32 XP = 0;
	UPROPERTY() TArray<FName> Owned = { FName(TEXT("V01")), FName(TEXT("S01")) };
	UPROPERTY() TArray<int32> Skins = { 0 };
	UPROPERTY() FD2Kit Kit;
	UPROPERTY() int32 Wins = 0;
	UPROPERTY() int32 Draws = 0;
	UPROPERTY() int32 Losses = 0;
	UPROPERTY() int32 Day = 0;
	UPROPERTY() int32 MatchesToday = 0;
	UPROPERTY() int32 PointsToday = 0;
	UPROPERTY() int32 TargetsToday = 0;
	UPROPERTY() int32 Practice = 0;
	UPROPERTY() int64 NextPractice = 0;
	UPROPERTY() FGuid LastRound;

	int32 Level() const { return FMath::Min(50, 1 + XP / 500); }
	int32 Rank() const { return FMath::Min(9, Level() / 5); }
	int32 Played() const { return Wins + Draws + Losses; }
	int32 Mission(int32 Index) const;
	bool Refresh(int32 NewDay);
	bool Purchase(const FD2Item& Item);
	bool BuySkin(int32 Skin);
	bool Match(FGuid Id, int32 Mine, int32 Theirs);
	void Target(int64 Now);
private:
	void AdvanceMission(int32& Value, int32 Add, int32 Goal);
	void Earn(int32 Coins, int32 Experience);
};

UCLASS()
class UD2ProfileSave : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 Version = 1;
	UPROPERTY() FD2Progress Data;
	static UD2ProfileSave* Read(const UD2Catalog& Catalog, bool& bRecovered, bool& bUnreadable);
	bool Write() const;
};
