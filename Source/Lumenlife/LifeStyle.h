#pragma once
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SWidget.h"

namespace LifeStyle
{
    inline const FLinearColor Night(.002f,.007f,.016f);
    inline const FLinearColor Navy(.004f,.015f,.028f);
    inline const FLinearColor Panel(.008f,.029f,.045f);
    inline const FLinearColor Rail(.014f,.057f,.077f);
    inline const FLinearColor Active(.018f,.129f,.14f);
    inline const FLinearColor Edge(.035f,.096f,.124f);
    inline const FLinearColor White(.90f,.955f,1.f);
    inline const FLinearColor Muted(.46f,.61f,.71f);
    inline const FLinearColor Mint(.31f,.95f,.82f);
    inline const FLinearColor Gold(1.f,.71f,.35f);
    FSlateFontInfo Font(int32 Size=14,bool Bold=false);
    const FButtonStyle& Style(bool Selected=false);
    TSharedRef<SWidget> Text(const FString& Caption,int32 Size=14,FLinearColor Ink=White,bool Bold=false);
    TSharedRef<SWidget> Button(const FString& Caption,TFunction<void()> Click,bool Selected=false,int32 Size=14,FName Tag=NAME_None);
    TSharedRef<SWidget> Box(TSharedRef<SWidget> Content,FLinearColor Colour=Panel,FMargin Padding=FMargin(10.f));
}
