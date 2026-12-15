#include "D2PlayerController.h"
#include "D2GameInstance.h"
#include "D2Match.h"
#include "D2Showroom.h"
#include "D2UI.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SUniformGridPanel.h"

using namespace DockUI;

namespace
{
	const FLinearColor Black(.004f,.011f,.016f);
	const FLinearColor Teal(.22f,.91f,.79f);

	TSharedRef<SWidget> PageFrame(TSharedRef<SWidget> Content)
	{
		return SNew(SOverlay)
			+ SOverlay::Slot()[Panel(SNew(SBox),FMargin(0),FLinearColor(.005f,.009f,.016f,.4f))]
			+ SOverlay::Slot().Padding(22)
			[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
				[SNew(SBox).WidthOverride(1200).HeightOverride(652)[Content]]];
	}

	TSharedRef<SWidget> Action(FString Text,TFunction<void()> Click,bool Primary=false,int32 Size=15)
	{
		return Button(Label(Text,Size,Primary ? Black : FLinearColor::White),Click,Primary);
	}

	TSharedRef<SWidget> Bar(float Percent)
	{
		return SNew(SBox).HeightOverride(8)[SNew(SProgressBar)
			.Percent(Percent).FillColorAndOpacity(Amber).BorderPadding(FVector2D::ZeroVector)];
	}

	TSharedRef<SWidget> Badge(const FD2Progress& P)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(FString::Printf(TEXT("R%02d   /   %s"),
				P.Rank()+1,*Dock::RankName(P.Rank()).ToUpper()),20,Amber,true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,6)[Label(FString::Printf(TEXT("LV. %02d      %d / 500 XP"),
				P.Level(),P.Level()==50 ? 500 : P.XP%500),13,Mist,true)]
			+ SVerticalBox::Slot().AutoHeight()[Bar(P.Level()==50 ? 1.f : (P.XP%500)/500.f)];
	}

	TSharedRef<SWidget> MissionRows(UD2GameInstance* GI)
	{
		static const TCHAR* Titles[] = {TEXT("เล่นจนจบแมตช์"),TEXT("เก็บแต้มในการแข่งขัน"),TEXT("แตะเป้าในสนามซ้อม")};
		auto Rows = SNew(SVerticalBox);
		for (int32 I=0;I<3;++I)
		{
			Rows->AddSlot().AutoHeight().Padding(0,8)
			[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().VAlign(VAlign_Center)[Label(Titles[I],15)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Live([GI,I]()
				{
					const int32 Done = GI->Stats().Mission(I);
					return Done >= Dock::Goals[I] ? FString(TEXT("รับแล้ว")) :
						FString::Printf(TEXT("%d / %d"),Done,Dock::Goals[I]);
				},14,Teal)]];
			Rows->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(5)[SNew(SProgressBar)
				.Percent_Lambda([GI,I]() -> TOptional<float> { return float(GI->Stats().Mission(I))/Dock::Goals[I]; })
				.FillColorAndOpacity(Teal)]];
		}
		return Rows;
	}

	FString UntilTomorrow()
	{
		const auto Now = FDateTime::UtcNow() + FTimespan::FromHours(7);
		const int32 Time = 86400 - int32(Now.GetTimeOfDay().GetTotalSeconds());
		return FString::Printf(TEXT("เริ่มวันใหม่ใน  %02d:%02d:%02d"),Time/3600,Time/60%60,Time%60);
	}

	FString ItemName(const FD2Item& Item)
	{
		return Dock::FamilyName(Item.Family) + TEXT("  /  ") + Item.Title;
	}
}

TSharedRef<SWidget> AD2PlayerController::BuildLobby()
{
	auto* GI = GetGameInstance<UD2GameInstance>();
	const auto& P = GI->Stats();
	const auto& Main = *GI->Catalog->Find(P.Kit.Primary);
	const auto& Side = *GI->Catalog->Find(P.Kit.Secondary);
	auto Nav = SNew(SVerticalBox);
	auto Add = [Nav](TSharedRef<SWidget> Row,float Padding=3) { Nav->AddSlot().AutoHeight().Padding(0,Padding)[Row]; };
	Add(Label(TEXT("01    /    INDUSTRIAL DISTRICT"),12,Amber,true));
	Add(Label(TEXT("WAREHOUSE"),33,FLinearColor::White,true),0);
	Add(Label(TEXT("DUEL"),33,Amber,true),0);
	Add(Label(TEXT("1 V 1    /    05:00    /    V 1.3.0"),12,Mist,true),9);
	Add(Action(TEXT("สร้างห้อง      /    HOST"),[GI](){GI->Host(false);},true));
	Add(Action(TEXT("เข้าร่วมห้อง   /    JOIN"),[this,GI](){GI->Message.Reset(); Show(EScreen::Join);}));
	Add(Action(TEXT("สนามฝึกซ้อม"),[GI](){GI->Host(true);}));
	Add(SNew(SBox).HeightOverride(6));
	Add(Action(TEXT("ร้านค้า"),[this](){Browse(EScreen::Store,0);}));
	Add(Action(TEXT("คลังของฉัน"),[this](){Browse(EScreen::Locker,0);}));
	Add(Action(TEXT("ภารกิจรายวัน"),[this](){Show(EScreen::Missions);}));
	Add(Action(TEXT("โปรไฟล์"),[this](){Show(EScreen::Profile);}));
	Add(Action(TEXT("ตั้งค่า"),[this](){Show(EScreen::Options);}));
	Add(Action(TEXT("ออกจากเกม"),[this](){UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);}));
	auto Layout = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[SNew(SBox).WidthOverride(332)[Panel(Nav,FMargin(26,18))]]
		+ SHorizontalBox::Slot().Padding(14,0)
		[Panel(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("LOADOUT     /     01"),13,Amber,true)]
			+ SVerticalBox::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[SNew(SBox).WidthOverride(440).HeightOverride(440)[SNew(SImage).Image(Stage->Display(Main,P.Kit.Finish,true))]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,6)[Label(TEXT("01     ")+ItemName(Main),18,FLinearColor::White,true)]
			+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("02     ")+ItemName(Side),15,Mist,true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,8)[Label(TEXT("FINISH   /   ")+Dock::SkinName(P.Kit.Finish),12,Teal,true)]
			,FMargin(18),FLinearColor(.004f,.009f,.013f,.85f))]
		+ SHorizontalBox::Slot().AutoWidth()
		[SNew(SBox).WidthOverride(336)[Panel(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("DOCK    /    PROFILE"),12,Mist,true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,15)[Badge(P)]
			+ SVerticalBox::Slot().AutoHeight()[Label(FString::Printf(TEXT("%s  GP"),*FText::AsNumber(P.GP).ToString()),27,Teal,true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,20)[Panel(SNew(SBox).HeightOverride(2),0,FLinearColor(.14f,.19f,.22f))]
			+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("ภารกิจรายวัน"),19)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,8)[MissionRows(GI)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0,10)[Live(&UntilTomorrow,14,Mist)]
			+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("+100 GP    /    +75 XP"),15,Amber,true)]
			+ SVerticalBox::Slot().VAlign(VAlign_Bottom)[SNew(STextBlock).Font(Font(14)).AutoWrapText(true)
				.ColorAndOpacity(Amber).Text_Lambda([GI](){return FText::FromString(GI->SaveNotice.IsEmpty()?GI->Message:GI->SaveNotice);})]
			,FMargin(24,28))]];
	return PageFrame(Layout);
}

TSharedRef<SWidget> AD2PlayerController::BuildProgress()
{
	auto* GI = GetGameInstance<UD2GameInstance>();
	const auto& P = GI->Stats();
	const bool Daily = Screen==EScreen::Missions;
	auto List = SNew(SVerticalBox);
	auto Add = [List](TSharedRef<SWidget> W){List->AddSlot().AutoHeight().Padding(0,7)[W];};
	Add(Label(Daily ? TEXT("ภารกิจรายวัน") : TEXT("โปรไฟล์ของฉัน"),26,Amber));
	Add(Badge(P));
	if (Daily)
	{
		Add(MissionRows(GI));
		Add(Label(TEXT("รับอัตโนมัติภารกิจละ 100 GP และ 75 XP"),15,Teal));
		Add(Live(&UntilTomorrow,15,Mist));
		Add(Label(TEXT("รีเซ็ตเวลา 00:00 น. ตามเวลาประเทศไทย"),14,Mist));
	}
	else
	{
		Add(Label(FString::Printf(TEXT("%d GP     /     %d XP"),P.GP,P.XP),22,Teal,true));
		Add(Label(FString::Printf(TEXT("แข่งขัน %d แมตช์     อัตราชนะ %.1f%%"),P.Played(),100.f*P.Wins/FMath::Max(1,P.Played())),17));
		Add(Label(FString::Printf(TEXT("ชนะ %d     แพ้ %d     เสมอ %d"),P.Wins,P.Losses,P.Draws),17));
		Add(Label(FString::Printf(TEXT("สะสม %d / 24 รุ่น     สกิน %d / %d"),P.Owned.Num(),P.Skins.Num(),Dock::SkinCount),16,Mist));
		Add(Label(TEXT("ซ้อมครบ 20 เป้ารับ 50 GP และ 25 XP ทุก 2 นาที"),15,Mist));
	}
	auto Ranks = SNew(SVerticalBox);
	Ranks->AddSlot().AutoHeight().Padding(0,6)[Label(TEXT("รางวัลเลื่อนยศ   /   500 GP และสกิน"),18,Amber)];
	for(int32 R=0;R<=9;++R)
	{
		Ranks->AddSlot().AutoHeight().Padding(0,7)
		[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(56)
				[Panel(Label(FString::Printf(TEXT("%02d"),R+1),13,Black,true),FMargin(10,3),Dock::Color(R?R+3:0))]]
			+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(12,0)
				[Label(FString::Printf(TEXT("Lv.%02d    %s"),R?R*5:1,*Dock::RankName(R)),15,R<=P.Rank()?FLinearColor::White:Mist,true)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Dock::SkinName(R?R+3:0),14,Dock::Color(R?R+3:0),true)]];
	}
	return PageFrame(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()[Panel(SNew(SVerticalBox)
			+ SVerticalBox::Slot()[List]
			+ SVerticalBox::Slot().AutoHeight()[Action(TEXT("กลับ    /    Esc"),[this](){Escape();},true)],FMargin(40))]
		+ SHorizontalBox::Slot().Padding(16,0,0,0)[Panel(Ranks,FMargin(38))]);
}

void AD2PlayerController::Browse(EScreen Page,int32 Category)
{
	auto* GI = GetGameInstance<UD2GameInstance>();
	Filter = Category;
	bConfirm = false;
	ShopMessage.Reset();
	Selected = INDEX_NONE;
	Swatch = GI->Stats().Kit.Finish;
	for (int32 I=0; I<GI->Catalog->Items.Num(); ++I)
	{
		const auto& Item = GI->Catalog->Items[I];
		if (Item.Family != Category || (Page==EScreen::Locker && !GI->Stats().Owned.Contains(Item.Code))) continue;
		if (Selected == INDEX_NONE || GI->Stats().Kit.Primary==Item.Code || GI->Stats().Kit.Secondary==Item.Code) Selected=I;
	}
	Show(Page);
}

void AD2PlayerController::BuyOrEquip()
{
	auto* GI = GetGameInstance<UD2GameInstance>();
	FD2Progress Next = GI->Stats();
	const bool Skin = Filter == 6;
	if (!Skin && !GI->Catalog->Items.IsValidIndex(Selected)) return;
	const auto* Item = Skin ? nullptr : &GI->Catalog->Items[Selected];
	const bool Owned = Skin ? Next.Skins.Contains(Swatch) : Next.Owned.Contains(Item->Code);
	ShopMessage.Reset();
	if (Owned)
	{
		if (Skin) Next.Kit.Finish = Swatch;
		else if (Item->Secondary()) Next.Kit.Secondary = Item->Code;
		else Next.Kit.Primary = Item->Code;
		if (GI->Commit(Next))
		{
			if (!bAtMenu) ServerKit(Next.Kit,Next.Rank());
			ShopMessage = TEXT("สวมใส่แล้ว");
		}
	}
	else if (Skin && !Dock::SkinPrice(Swatch)) ShopMessage = TEXT("ปลดล็อกเมื่อเลื่อนยศ");
	else if (Next.GP < (Skin ? Dock::SkinPrice(Swatch) : Item->Price)) ShopMessage = TEXT("GP ไม่พอ");
	else if (!bConfirm) { bConfirm = true; Show(Screen); return; }
	else if ((Skin ? Next.BuySkin(Swatch) : Next.Purchase(*Item)) && GI->Commit(Next))
		ShopMessage = TEXT("ซื้อสำเร็จ   •   กดสวมใส่เพื่อใช้งาน");
	bConfirm = false;
	Show(Screen);
}

TSharedRef<SWidget> AD2PlayerController::BuildArmory()
{
	auto* GI = GetGameInstance<UD2GameInstance>();
	const auto& P = GI->Stats();
	const bool Shop = Screen==EScreen::Store;
	const bool Skin = Filter==6;
	auto Left = SNew(SVerticalBox);
	Left->AddSlot().AutoHeight().Padding(0,4)[Action(TEXT("ร้านค้า"),[this](){Browse(EScreen::Store,Filter);},Shop)];
	Left->AddSlot().AutoHeight().Padding(0,4)[Action(TEXT("คลังของฉัน"),[this](){Browse(EScreen::Locker,Filter);},!Shop)];
	for (int32 I=0; I<7; ++I)
	{
		if (I==0 || I==4) Left->AddSlot().AutoHeight().Padding(2,9)
			[Label(I==0?TEXT("01    /    หลัก"):TEXT("02    /    รอง"),13,Mist)];
		Left->AddSlot().AutoHeight().Padding(0,I==6?10:3)
			[Action(I==6?TEXT("สกิน"):Dock::FamilyName(I),[this,I](){Browse(Screen,I);},I==Filter,14)];
	}
	Left->AddSlot().VAlign(VAlign_Bottom)[Action(TEXT("กลับ    /    Esc"),[this](){Escape();})];
	auto Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(4));
	int32 Index=0;
	if (Skin)
	{
		for(int32 I=0;I<Dock::SkinCount;++I)
		{
			const bool Owned = P.Skins.Contains(I);
			if (!Owned && !Shop) continue;
			const FString Price = Owned ? (P.Kit.Finish==I ? TEXT("ใช้อยู่") : TEXT("มีแล้ว")) :
				(I>3 ? Dock::RankName(I-3) : FString::Printf(TEXT("%d GP"),Dock::SkinPrice(I)));
			Grid->AddSlot(Index%3,Index/3)
			[Button(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Panel(SNew(SBox).WidthOverride(96).HeightOverride(9),0,Dock::Color(I))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,4)[Label(Dock::SkinName(I),13,I==Swatch?Black:FLinearColor::White,true)]
				+ SVerticalBox::Slot().AutoHeight()[Label(Price,12,I==Swatch?Black:Mist)],
				[this,I](){Swatch=I;bConfirm=false;ShopMessage.Reset();Show(Screen);},Swatch==I)];
			++Index;
		}
	}
	else
	{
		for(int32 I=0;I<GI->Catalog->Items.Num();++I)
		{
			const auto& Item = GI->Catalog->Items[I];
			const bool Owned = P.Owned.Contains(Item.Code);
			if (Item.Family!=Filter || (!Owned && !Shop)) continue;
			const bool Wearing = Item.Code==P.Kit.Primary || Item.Code==P.Kit.Secondary;
			const FString Price = Owned ? (Wearing?TEXT("ใช้อยู่"):TEXT("มีแล้ว")) : FString::Printf(TEXT("%d GP"),Item.Price);
			Grid->AddSlot(Index%2,Index/2)
			[Button(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0,6)[Label(Item.Code.ToString(),11,Selected==I?Black:Mist,true)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(174).HeightOverride(80)
					[SNew(SImage).Image(Stage->Thumbnail(Item))]]
				+ SVerticalBox::Slot().AutoHeight().Padding(0,7)[Label(Item.Title,17,Selected==I?Black:FLinearColor::White,true)]
				+ SVerticalBox::Slot().AutoHeight()[Label(Price,14,Selected==I?Black:Teal)],
				[this,I](){Selected=I;bConfirm=false;ShopMessage.Reset();Show(Screen);},Selected==I)];
			++Index;
		}
	}
	auto Detail = SNew(SVerticalBox);
	auto Add = [Detail](TSharedRef<SWidget> W, float Space=3) { Detail->AddSlot().AutoHeight().Padding(0,Space)[W]; };
	if (Index)
	{
		const auto& Item = Skin ? *GI->Catalog->Find(P.Kit.Primary) : GI->Catalog->Items[Selected];
		const bool Owned = Skin ? P.Skins.Contains(Swatch) : P.Owned.Contains(Item.Code);
		const int32 Price = Skin ? Dock::SkinPrice(Swatch) : Item.Price;
		Add(Label(Skin?Dock::SkinName(Swatch):ItemName(Item),21,Amber,true));
		Add(SNew(SBox).HeightOverride(197)[SNew(SImage).Image(Stage->Display(Item,Swatch,false))]);
		Add(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Action(TEXT("<"),[this](){Stage->Turn(-30);})]
			+ SHorizontalBox::Slot().VAlign(VAlign_Center).HAlign(HAlign_Center)[Label(TEXT("หมุนโมเดล  360°"),13,Mist)]
			+ SHorizontalBox::Slot().AutoWidth()[Action(TEXT(">"),[this](){Stage->Turn(30);})]);
		if (Skin)
		{
			Add(Label(TEXT("ใช้สีเดียวกันทั้งช่องหลักและรอง"),15,Mist));
			if (!Owned && !Price) Add(Label(TEXT("รางวัลยศ ")+Dock::RankName(Swatch-3),15,Amber));
		}
		else
		{
			const auto& Other = *GI->Catalog->Find(Item.Secondary()?P.Kit.Secondary:P.Kit.Primary);
			Add(Label(TEXT("เทียบกับรุ่นที่ใช้อยู่   /   ")+Other.Title,13,Mist));
			auto Compare = [&Add](const FString& Stat,int32 Value,int32 Base)
			{
				Add(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()[Label(Stat,13)]
					+ SHorizontalBox::Slot().AutoWidth()[Label(FString::Printf(TEXT("%d    (%+d)"),Value,Value-Base),14,Teal,true)],1);
			};
			Compare(TEXT("พลังพัลส์"),Item.Power,Other.Power);
			Compare(TEXT("ความจุ"),Item.Capacity,Other.Capacity);
			Compare(TEXT("ความเร็ว"),FMath::RoundToInt(10/Item.Interval),FMath::RoundToInt(10/Other.Interval));
			Compare(TEXT("ความแม่นยำ"),FMath::RoundToInt(100-Item.Spread*60),FMath::RoundToInt(100-Other.Spread*60));
		}
		Detail->AddSlot().VAlign(VAlign_Bottom)
			[Label(GI->SaveNotice.IsEmpty()?ShopMessage:GI->SaveNotice,14,Teal)];
		const FString Cost = FString::Printf(TEXT("   %d GP"),Price);
		if (bConfirm)
		{
			Add(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()[Action(TEXT("ยืนยันซื้อ")+Cost,[this](){BuyOrEquip();},true)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)[Action(TEXT("ยกเลิก"),[this](){Escape();})]);
		}
		else if (Owned || Price>0)
			Add(Action(Owned?FString(TEXT("สวมใส่")):TEXT("ซื้อถาวร")+Cost,[this](){BuyOrEquip();},true));
	}
	else
	{
		Add(Label(TEXT("ยังไม่มีของในหมวดนี้"),20));
		Add(Action(TEXT("เปิดร้านค้า"),[this](){Browse(EScreen::Store,Filter);},true));
	}
	return PageFrame(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(201)[Panel(Left,FMargin(15,18))]]
		+ SHorizontalBox::Slot().Padding(12,0)[Panel(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(4,4,4,12)
				[Label(FString::Printf(TEXT("%s     /     %d GP"),Shop?TEXT("STORE"):TEXT("LOCKER"),P.GP),21,Teal,true)]
			+ SVerticalBox::Slot().VAlign(VAlign_Top)[Grid]
			+ SVerticalBox::Slot().AutoHeight()[Label(FString::Printf(TEXT("สะสมแล้ว %d / 24    •    สกิน %d / 13"),P.Owned.Num(),P.Skins.Num()),14,Mist)],FMargin(14))]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(446)[Panel(Detail,FMargin(22))]]);
}
