#pragma once

#include "Brushes/SlateColorBrush.h"
#include "Misc/Paths.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace DockUI
{
    const FLinearColor Amber(1.f, .52f, .065f);
    const FLinearColor Mist(.68f, .77f, .81f);
    const FLinearColor Ink(.009f, .021f, .031f, .94f);

    inline FSlateFontInfo Font(int32 Size, bool bLatin = false)
    {
        if (bLatin) return FCoreStyle::GetDefaultFontStyle("Bold", Size);
        static const TSharedPtr<const FCompositeFont> Face = [] {
            const FString Dir = FPaths::EngineContentDir() / TEXT("Slate/Fonts");
            auto Composite = MakeShared<FCompositeFont>(NAME_None, Dir / TEXT("Roboto-Regular.ttf"),
                EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            auto& Thai = Composite->SubTypefaces.AddDefaulted_GetRef();
            Thai.CharacterRanges.Emplace(0x0E00, 0x0E80);
            Thai.Typeface.AppendFont(NAME_None, Dir / TEXT("NotoSansThai-Regular.ttf"),
                EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            return Composite;
        }();
        return FSlateFontInfo(Face, float(Size));
    }

    inline TSharedRef<SWidget> Label(const FString& Line, int32 Size, FLinearColor Color = FLinearColor::White, bool bLatin = false)
    {
        return SNew(STextBlock).Font(Font(Size, bLatin)).ColorAndOpacity(Color).Text(FText::FromString(Line));
    }

    inline TSharedRef<SWidget> Live(TFunction<FString()> Read, int32 Size, FLinearColor Color = FLinearColor::White, bool bLatin = false)
    {
        return SNew(STextBlock).Font(Font(Size, bLatin)).ColorAndOpacity(Color)
            .Justification(ETextJustify::Center)
            .Text_Lambda([Read]() { return FText::FromString(Read()); });
    }

    inline TSharedRef<SWidget> Panel(TSharedRef<SWidget> Content, FMargin Pad, FLinearColor Color = Ink)
    {
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(Color).Padding(Pad)[Content];
    }

    inline TSharedRef<SWidget> Button(TSharedRef<SWidget> Content, TFunction<void()> Action, bool bPrimary = false)
    {
        static const FButtonStyle Regular = FButtonStyle()
            .SetNormal(FSlateColorBrush(FLinearColor(.036f,.068f,.095f)))
            .SetHovered(FSlateColorBrush(FLinearColor(.08f,.15f,.20f)))
            .SetPressed(FSlateColorBrush(FLinearColor(.06f,.105f,.135f)));
        static const FButtonStyle Primary = FButtonStyle()
            .SetNormal(FSlateColorBrush(Amber))
            .SetHovered(FSlateColorBrush(FLinearColor(1.f,.71f,.2f)))
            .SetPressed(FSlateColorBrush(FLinearColor(.83f,.36f,.025f)));
        return SNew(SButton).ButtonStyle(bPrimary ? &Primary : &Regular)
            .ContentPadding(FMargin(20,8)).HAlign(HAlign_Left)
            .OnClicked_Lambda([Action]() { Action(); return FReply::Handled(); })[Content];
    }
}
