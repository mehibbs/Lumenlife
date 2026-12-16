#include "Landfall.h"
#if UE_BUILD_SHIPPING
// Slate stores the file name in widget metadata, including Shipping builds.
#line 5 "GuideShelfEditor.cpp"
#endif
#include "GuideHost.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void ALumeStage::StartGuideEdit()
{
    using LumeGuide::EField;
    auto& Host = *Guide;
    auto* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport || Host.Editor)
        return;
    const auto Field = Host.Shelf.Field;
    const bool QuestionField = Field == EField::Question || Field == EField::Ask;
    const TCHAR* Heading = Field == EField::Search ? TEXT("Search pages")
        : Field == EField::Title ? TEXT("Page title") : Field == EField::Note ? TEXT("Your note") : TEXT("Your question");
    const TCHAR* Hint = Field == EField::Search ? TEXT("Search names, #numbers, worlds or your own words.")
        : QuestionField ? TEXT("Choose a starting point or write your own question.")
        : TEXT("Your words stay on this device.");
    const float Scale = StudyTextScale();
    const auto Font = FCoreStyle::GetDefaultFontStyle("Regular", int32(16 * Scale));
    const FLinearColor Text(.92f, .97f, 1.f);
    const FLinearColor Accent(.35f, .98f, .85f);
    const TWeakPtr<FGuideHost> Weak = Guide;
    const auto Action = [&](const TCHAR* Caption, bool Save)
    {
        return SNew(SButton)
            .ContentPadding(FMargin(24, 10))
            .ButtonColorAndOpacity(Save ? FLinearColor(.02f, .26f, .25f) : FLinearColor(.06f, .11f, .17f))
            .OnClicked_Lambda([Weak, Save]()
            {
                if (auto Current = Weak.Pin())
                {
                    Current->Submit = Save;
                    Current->Discard = !Save;
                }
                return FReply::Handled();
            })
            [SNew(STextBlock).Text(FText::FromString(Caption)).Font(Font).ColorAndOpacity(Text)];
    };
    const auto Fields = SNew(SVerticalBox);
    Fields->AddSlot().AutoHeight().Padding(0, 0, 0, 14)
        [SNew(STextBlock).Text(FText::FromString(Heading)).Font(FCoreStyle::GetDefaultFontStyle("Bold", int32(22 * Scale))).ColorAndOpacity(Accent)];
    Fields->AddSlot().AutoHeight().Padding(0, 0, 0, 14)
        [SNew(STextBlock).Text(FText::FromString(Hint)).Font(Font).ColorAndOpacity(Text).AutoWrapText(true)];
    Fields->AddSlot().FillHeight(1.f)
    [
        SAssignNew(Host.TextBox, SMultiLineEditableTextBox)
        .Text(FText::FromString(UTF8_TO_TCHAR(Host.Shelf.Draft.c_str())))
        .AutoWrapText(true).Font(Font).SelectAllTextWhenFocused(true)
        .BackgroundColor(FLinearColor(.025f, .07f, .11f)).ForegroundColor(Text).FocusedForegroundColor(Text)
        .OnTextChanged_Lambda([Weak](const FText& Value)
        {
            if (auto Current = Weak.Pin())
                Current->Shelf.Draft = TCHAR_TO_UTF8(*Value.ToString());
        })
        .OnKeyDownHandler_Lambda([Weak](const FGeometry&, const FKeyEvent& Event)
        {
            if (auto Current = Weak.Pin())
            {
                if (Event.GetKey() == EKeys::Escape)
                    Current->Discard = true;
                else if (Event.GetKey() == EKeys::Enter && !Event.IsShiftDown() && !Event.IsAltDown())
                    Current->Submit = true;
                else
                    return FReply::Unhandled();
                return FReply::Handled();
            }
            return FReply::Unhandled();
        })
    ];
    if (QuestionField)
    {
        const auto Templates = SNew(SHorizontalBox);
        const auto Add = [&](const TCHAR* Name, const TCHAR* Question)
        {
            Templates->AddSlot().FillWidth(1.f).Padding(3)
            [
                SNew(SButton).HAlign(HAlign_Center).ContentPadding(8)
                .OnClicked_Lambda([Weak, Question]()
                {
                    if (auto Current = Weak.Pin())
                    {
                        Current->TextBox->SetText(FText::FromString(Question));
                        FSlateApplication::Get().SetKeyboardFocus(Current->TextBox);
                    }
                    return FReply::Handled();
                })
                [SNew(STextBlock).Font(Font).Text(FText::FromString(Name))]
            ];
        };
        Add(TEXT("This place"), TEXT("Does anyone still come here?"));
        Add(TEXT("This piece"), TEXT("Who picked this up next?"));
        Add(TEXT("This life"), TEXT("What happened to this life?"));
        Fields->AddSlot().AutoHeight().Padding(0, 10)[Templates];
    }
    Fields->AddSlot().AutoHeight().Padding(0, 14)
    [
        SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", int32(14 * Scale)))
        .ColorAndOpacity(Accent).AutoWrapText(true)
        .Text_Lambda([Weak]()
        {
            if (auto Current = Weak.Pin())
            {
                if (!Current->Status.IsEmpty())
                    return FText::FromString(Current->Status);
                return FText::FromString(TEXT("Enter to apply    /    Escape to cancel"));
            }
            return FText::GetEmpty();
        })
    ];
    Fields->AddSlot().AutoHeight()
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 14, 0)
            [Action(Field == EField::Search ? TEXT("Search") : TEXT("Save"), true)]
        + SHorizontalBox::Slot().AutoWidth()[Action(TEXT("Cancel"), false)]
    ];
    Host.Editor = SNew(SBorder)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.002f, .007f, .016f, .85f))
        .Padding(18)
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [
                SNew(SBox).WidthOverride(1060).HeightOverride(580)
                [
                    SNew(SBorder).Padding(32).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(.009f, .035f, .055f))[Fields]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(Host.Editor.ToSharedRef(), 120);
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Host.TextBox);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Observer->SetInputMode(Mode);
    Observer->FlushPressedKeys();
    FSlateApplication::Get().SetKeyboardFocus(Host.TextBox, EFocusCause::Navigation);
}

void ALumeStage::EndGuideEdit()
{
    if (!Guide || !Guide->Editor)
        return;
    auto& Host = *Guide;
    if (auto* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
        Viewport->RemoveViewportWidgetContent(Host.Editor.ToSharedRef());
    Host.Editor.Reset();
    Host.EndFilm();
    Host.TextBox.Reset();
    Host.Submit = false;
    Host.Discard = false;
    Host.Shelf.Field = LumeGuide::EField::None;
    Host.Shelf.Draft.clear();
    Host.Status.Reset();
    if (Observer && FSlateApplication::IsInitialized())
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockOnCapture);
        Observer->SetInputMode(Mode);
        Observer->FlushPressedKeys();
        FSlateApplication::Get().SetUserFocusToGameViewport(0);
    }
}
