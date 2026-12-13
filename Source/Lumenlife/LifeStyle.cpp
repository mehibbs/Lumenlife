#include "LifeStyle.h"
#if UE_BUILD_SHIPPING
// Slate captures __FILE__ in each widget. Keep only the source name.
#line 5 "LifeStyle.cpp"
#endif
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

namespace LifeStyle
{
    FSlateFontInfo Font(int32 Size,bool Bold)
    {
        return FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",Size);
    }

    const FButtonStyle& Style(bool Selected)
    {
        const auto Make=[](FLinearColor Base,FLinearColor Accent)
        {
            return FButtonStyle()
                .SetNormal(FSlateRoundedBoxBrush(Base,5.f,Accent,1.f))
                .SetHovered(FSlateRoundedBoxBrush(Active,5.f,Mint,1.6f))
                .SetPressed(FSlateRoundedBoxBrush(Edge,5.f,Gold,2.f))
                .SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
        };
        static const FButtonStyle Plain=Make(Rail,Edge);
        static const FButtonStyle Chosen=Make(Active,Mint);
        return Selected?Chosen:Plain;
    }

    TSharedRef<SWidget> Text(const FString& Caption,int32 Size,FLinearColor Ink,bool Bold)
    {
        return SNew(STextBlock).Text(FText::FromString(Caption)).Font(Font(Size,Bold)).ColorAndOpacity(Ink);
    }

    TSharedRef<SWidget> Button(const FString& Caption,TFunction<void()> Click,bool Selected,int32 Size,FName Tag)
    {
        return SNew(SButton)
            .Tag(Tag).ButtonStyle(&Style(Selected)).ContentPadding(FMargin(12,8))
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            .OnClicked_Lambda([Click=MoveTemp(Click)]{Click();return FReply::Handled();})
            [Text(Caption,Size,Selected?Mint:White,Selected)];
    }

    TSharedRef<SWidget> Box(TSharedRef<SWidget> Content,FLinearColor Colour,FMargin Padding)
    {
        return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(Colour).Padding(Padding)[Content];
    }
}
