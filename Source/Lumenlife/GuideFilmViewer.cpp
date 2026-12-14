#include "GuideFilmViewer.h"
#if UE_BUILD_SHIPPING
#line 4 "GuideFilmViewer.cpp"
#endif
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace LumeGuide
{
namespace
{
const FLinearColor Paper(.93f, .97f, .95f);
const FLinearColor SeaGlass(.42f, .96f, .84f);
const FLinearColor Sand(1.f, .78f, .49f);

FString Words(const std::string& Value)
{
    return UTF8_TO_TCHAR(Value.c_str());
}

FString ShotName(const FEntry& Item)
{
    const auto& Key = Item.Subject;
    const FString Date = FString::Printf(TEXT("Tick %d · "), Item.Tick);
    switch (Key.Kind)
    {
    case ESubject::Life: return Date + FString::Printf(TEXT("Lume #%d"), Key.Key);
    case ESubject::Piece: return Date + FString::Printf(TEXT("Frond #%d"), Key.Key);
    case ESubject::Place: return Date + FString::Printf(TEXT("Place at %.1f, %.1f"), Key.X, Key.Y);
    default: return Date + FString::Printf(TEXT("Encounter with #%d"), Item.Actor.Id);
    }
}

FString FilmError(EResult Result)
{
    switch (Result)
    {
    case EResult::Ok: return {};
    case EResult::Missing: return TEXT("No saved edit or record available here.");
    case EResult::Stale: return TEXT("The source or review changed. Reopen this page or All pages.");
    case EResult::Full: return TEXT("Shorten the film or choose fewer pictures.");
    case EResult::Invalid: return TEXT("Check the text length, line breaks and paths.");
    case EResult::Unsaved: return TEXT("Could not save. Check local storage.");
    case EResult::Cancelled: return TEXT("Cancelled.");
    default: return TEXT("This source or saved edit could not be verified.");
    }
}

class SGuideFilm final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SGuideFilm) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, TSharedRef<FFilm> Model, FSimpleDelegate OnBack, float TextScale)
    {
        Film = Model;
        Back = MoveTemp(OnBack);
        Scale = FMath::Clamp(TextScale, 1.f, 2.f);
        ChildSlot
        [
            SNew(SBorder).Padding(16).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(.005f, .022f, .034f))
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [
                    SNew(SBox).WidthOverride(1400).HeightOverride(770)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(2).Padding(16)
                            [SAssignNew(Screen, SBox)]
                        + SHorizontalBox::Slot().FillWidth(1).Padding(16)
                            [SAssignNew(Panel, SBox)]
                    ]
                ]
            ]
        ];
        Display(Film->Show(0));
    }

    virtual bool SupportsKeyboardFocus() const override { return true; }

    virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
    {
        if (Event.GetKey() != EKeys::Escape)
            return SCompoundWidget::OnPreviewKeyDown(Geometry, Event);
        if (Film->InPage())
            Display(Film->BackToEdit());
        else if (Editing || Busy || !Film->Reviewed().empty())
            Cancel();
        else
            Leave();
        return FReply::Handled();
    }

    virtual void Tick(const FGeometry& Geometry, double Now, float Delta) override
    {
        SCompoundWidget::Tick(Geometry, Now, Delta);
        if (Busy)
        {
            NextCard();
            return;
        }
        if (!Film->Playing())
            return;
        const int Previous = Film->Index();
        const auto Result = Film->Advance(Delta);
        if (Previous != Film->Index() || !Film->Playing())
            Display(Result);
    }

private:
    TSharedPtr<FFilm> Film;
    FSimpleDelegate Back;
    TSharedPtr<SBox> Screen;
    TSharedPtr<SBox> Panel;
    TSharedPtr<SEditableTextBox> Editing;
    TSharedPtr<STextBlock> Message;
    TStrongObjectPtr<UTexture2D> Texture;
    FSlateBrush Brush;
    float Scale = 1.f;
    bool Recipe = false;
    bool Busy = false;
    bool Writing = false;
    bool Reading = false;
    int ReturnShot = 0;
    int Completed = 0;

    FSlateFontInfo Font(int32 Size) const
    {
        return FCoreStyle::GetDefaultFontStyle("Regular", FMath::RoundToInt(Size * Scale));
    }

    TSharedRef<SWidget> Line(const FString& Text, int32 Size = 16, FLinearColor Ink = Paper) const
    {
        return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Ink).Font(Font(Size))
            .AutoWrapText(true).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
    }

    template<class Action>
    TSharedRef<SWidget> Button(const FString& Text, Action Press, bool Enabled = true)
    {
        // Let the wrap box move the whole button to the next row.
        return SNew(SButton).ContentPadding(FMargin(8, 8)).IsEnabled(Enabled)
            .HAlign(HAlign_Center)
            .PressedSoundOverride(FSlateSound()).ClickedSoundOverride(FSlateSound()).HoveredSoundOverride(FSlateSound())
            .ButtonColorAndOpacity(FLinearColor(.025f, .16f, .18f))
            .OnClicked_Lambda([Press]()
            {
                Press();
                return FReply::Handled();
            })
            [
                SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [
                    SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Paper).Font(Font(15))
                ]
            ];
    }

    void Leave()
    {
        Film->Close();
        Back.ExecuteIfBound();
    }

    void Cancel()
    {
        Editing.Reset();
        Busy = false;
        Recipe = false;
        Film->CancelReview();
        const int Index = Reading ? ReturnShot : FMath::Max(0, Film->Index());
        Reading = false;
        Display(Film->Show(Index));
    }

    void Picture(const FFilmFrame& Card, SVerticalBox& Column)
    {
        Brush.SetResourceObject(nullptr);
        Texture.Reset();
        if (!Card.Bgra.empty())
        {
            Texture.Reset(UTexture2D::CreateTransient(Card.Width, Card.Height, PF_B8G8R8A8, NAME_None,
                TConstArrayView64<uint8>(Card.Bgra.data(), int64(Card.Bgra.size()))));
        }
        if (!Texture.IsValid())
        {
            const FString Reason = Card.Bgra.empty() ? Words(Card.Status) : TEXT("Could not display this photo.");
            Column.AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Line(Reason, 22, Sand)];
            return;
        }
        Texture->UpdateResource();
        Brush.SetImageSize(FVector2f(float(Card.Width), float(Card.Height)));
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Brush.SetResourceObject(Texture.Get());
        Column.AddSlot().FillHeight(1).Padding(0, 12)
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [SNew(SImage).Image(&Brush)]
        ];
        Column.AddSlot().AutoHeight()[Line(Words(Card.Status), 15, Sand)];
    }

    void Display(EResult Result, const FString& Notice = {})
    {
        // Replacing the controls removes the focused button or text field.
        // Keep keyboard navigation inside the modal until the shelf detaches it.
        const bool Refocus = HasFocusedDescendants();
        auto Column = SNew(SVerticalBox);
        const auto& Card = Film->Frame();
        Column->AddSlot().AutoHeight()[Line(Film->InPage() ? FString(TEXT("My page")) : Words(Film->Title()), 23)];
        Column->AddSlot().AutoHeight()[Line(Words(Card.Source), 14, SeaGlass)];
        Picture(Card, *Column);
        Column->AddSlot().AutoHeight()[Line(Words(Card.Date), 17, SeaGlass)];
        Column->AddSlot().AutoHeight()[Line(Words(Card.Subject))];
        if (!Card.Caption.empty())
        {
            Column->AddSlot().MaxHeight(140).AutoHeight()
                [SNew(SScrollBox) + SScrollBox::Slot()[Line(TEXT("Personal caption · ") + Words(Card.Caption), 16, Sand)]];
        }
        Screen->SetContent(Column);
        auto Menu = SNew(SScrollBox);
        Menu->AddSlot().Padding(0, 0, 0, 12)[Button(TEXT("Return to page"), [this]() { Leave(); })];
        Menu->AddSlot()[SAssignNew(Message, STextBlock).Font(Font(15)).AutoWrapText(true)
            .ColorAndOpacity(Sand).Text(FText::FromString(Result == EResult::Ok ? Notice : FilmError(Result)))];
        if (Film->InPage())
            PageMenu(*Menu);
        else if (!Film->Reviewed().empty())
            ReviewMenu(*Menu);
        else if (Film->Index() >= 0)
            EditMenu(*Menu);
        Panel->SetContent(Menu);
        if (Refocus)
            FSlateApplication::Get().SetKeyboardFocus(AsShared(), EFocusCause::Navigation);
    }

    void Changed(EResult Result, FId Select)
    {
        if (Result != EResult::Ok)
        {
            Message->SetText(FText::FromString(FilmError(Result)));
            return;
        }
        const auto& Shots = Film->Shots();
        int Next = 0;
        for (int i = 0; i < int(Shots.size()); ++i)
            if (Shots[i].Entry == Select)
                Next = i;
        Display(Film->Show(Next));
    }

    void EditText(bool Title)
    {
        Film->Stop();
        const auto& Shot = Film->Shots()[Film->Index()];
        const auto Id = Shot.Entry;
        const auto Initial = Words(Title ? Film->Title() : Shot.Caption);
        auto Form = SNew(SVerticalBox);
        Form->AddSlot().AutoHeight()[Line(Title ? TEXT("Film title") : TEXT("Personal caption"), 20, SeaGlass)];
        Form->AddSlot().AutoHeight().Padding(0, 12)
            [Line(TEXT("These words appear in the picture story. Leave out private details."))];
        Form->AddSlot().AutoHeight()[SAssignNew(Editing, SEditableTextBox)
            .Font(Font(16)).Text(FText::FromString(Initial)).SelectAllTextWhenFocused(true)];
        Form->AddSlot().AutoHeight().Padding(0, 12)[Button(TEXT("Apply"), [this, Title, Id]()
        {
            const std::string Text = TCHAR_TO_UTF8(*Editing->GetText().ToString());
            const auto Result = Title ? Film->SetTitle(Text) : Film->SetCaption(Id, Text);
            if (Result == EResult::Ok)
                Editing.Reset();
            Changed(Result, Id);
        })];
        Form->AddSlot().AutoHeight()[Button(TEXT("Cancel"), [this]() { Cancel(); })];
        Form->AddSlot().AutoHeight()[SAssignNew(Message, STextBlock).Font(Font(15)).ColorAndOpacity(Sand).AutoWrapText(true)];
        Panel->SetContent(Form);
        FSlateApplication::Get().SetKeyboardFocus(Editing, EFocusCause::Navigation);
    }

    void PlaybackButtons(SWrapBox& Bar)
    {
        const int At = Film->Index();
        const int Count = Film->PlaybackCount();
        const bool Playing = Film->Playing();
        Bar.AddSlot()[Button(TEXT("Previous"), [this, At]() { Display(Film->Show(At - 1)); }, At > 0)];
        Bar.AddSlot()[Button(TEXT("Next"), [this, At]() { Display(Film->Show(At + 1)); }, At + 1 < Count)];
        Bar.AddSlot()[Button(Playing ? TEXT("Stop") : TEXT("Play from here"), [this, At, Playing]()
        {
            Display(Playing ? Film->Show(At) : Film->Play(At));
        })];
        Bar.AddSlot()[Button(TEXT("Restart"), [this]() { Display(Film->Play()); })];
    }

    void PageMenu(SScrollBox& Menu)
    {
        Menu.AddSlot().Padding(0, 8)[Line(FString::Printf(TEXT("Moment %d of %d"),
            Film->Index() + 1, Film->PlaybackCount()), 19, SeaGlass)];
        Menu.AddSlot().Padding(0, 8)[Line(TEXT("Kept moments in date order. Each photo or dated record holds until the next one."))];
        auto Bar = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6));
        Menu.AddSlot()[Bar];
        PlaybackButtons(*Bar);
        Menu.AddSlot().Padding(0, 12)[Button(TEXT("Back to edit"), [this]() { Display(Film->BackToEdit()); })];
    }

    void EditMenu(SScrollBox& Menu)
    {
        const int At = Film->Index();
        const auto& Shots = Film->Shots();
        const auto& Shot = Shots[At];
        const auto Id = Shot.Entry;
        const int Seconds = Shot.Seconds;
        const bool Playing = Film->Playing();
        const int Count = int(Shots.size());
        Menu.AddSlot().Padding(0, 8)[Line(FString::Printf(TEXT("Shot %d of %d  ·  %d s%s"),
            At + 1, Count, Seconds, Film->Cover() == Id ? TEXT("  ·  Cover") : TEXT("")), 19, SeaGlass)];
        auto Bar = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6));
        Menu.AddSlot()[Bar];
        PlaybackButtons(*Bar);
        if (Playing)
            return;
        Bar->AddSlot()[Button(TEXT("Play my page"), [this]() { Display(Film->PlayPage()); })];
        Bar->AddSlot()[Button(TEXT("Title"), [this]() { EditText(true); })];
        Bar->AddSlot()[Button(TEXT("Caption"), [this]() { EditText(false); })];
        Bar->AddSlot()[Button(TEXT("Shorter"), [this, Id, Seconds]() { Changed(Film->Hold(Id, Seconds - 1), Id); }, Seconds > 1)];
        Bar->AddSlot()[Button(TEXT("Longer"), [this, Id, Seconds]() { Changed(Film->Hold(Id, Seconds + 1), Id); }, Seconds < FFilm::MaxHold)];
        Bar->AddSlot()[Button(TEXT("Set cover"), [this, Id]() { Changed(Film->SetCover(Id), Id); })];
        Bar->AddSlot()[Button(TEXT("Drop"), [this, Id]() { Changed(Film->Drop(Id), {}); }, Count > 1)];
        Bar->AddSlot()[Button(TEXT("Save film here"), [this]()
        {
            const auto Result = Film->Save();
            Message->SetText(FText::FromString(Result == EResult::Ok ? TEXT("Edit saved locally.") : FilmError(Result)));
        })];
        Bar->AddSlot()[Button(TEXT("Load saved edit"), [this]() { Changed(Film->Load(), {}); })];
        Bar->AddSlot()[Button(TEXT("Read as text"), [this]() { StartJob(false, false, true); })];
        Bar->AddSlot()[Button(TEXT("Export picture story"), [this]() { StartJob(false, false); })];
        Menu.AddSlot().Padding(0, 16, 0, 8)[Line(TEXT("Shot list"), 18, SeaGlass)];
        for (int i = 0; i < Count; ++i)
        {
            const auto& Item = *Film->Entry(Shots[i].Entry);
            const auto Label = ShotName(Item) + FString::Printf(TEXT(" · %d s"), Shots[i].Seconds);
            Menu.AddSlot().Padding(0, 3)[Button(Label, [this, i]() { Display(Film->Show(i)); }, i != At)];
        }
        Menu.AddSlot().Padding(0, 16, 0, 8)[Line(TEXT("From this page"), 18, SeaGlass)];
        for (const auto& Entry : Film->Entries())
        {
            const auto Key = Entry.Id;
            const bool Included = std::any_of(Shots.begin(), Shots.end(), [Key](const FFilmShot& Item)
            {
                return Item.Entry == Key;
            });
            if (Included && Key != Id)
                continue;
            auto Row = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6));
            Menu.AddSlot().Padding(0, 4)[Line(ShotName(Entry) + (Key == Id ? TEXT(" · Current shot") : TEXT("")))];
            Menu.AddSlot()[Row];
            if (!Included)
            {
                Row->AddSlot()[Button(TEXT("Add"), [this, Key]() { Changed(Film->Add(Key), Key); })];
                Row->AddSlot()[Button(TEXT("Replace"), [this, Key, Id]() { Changed(Film->Replace(Id, Key), Key); })];
            }
            if (Entry.Actor.Id)
                Row->AddSlot()[Button(FString::Printf(TEXT("Remember #%d"), Entry.Actor.Id),
                    [this, Key]() { Changed(Film->Remember(Key), Key); })];
        }
    }

    void StartJob(bool Include, bool Export, bool TextOnly = false)
    {
        ReturnShot = Film->Index();
        Reading = TextOnly;
        Busy = true;
        Writing = Export;
        Completed = 0;
        Recipe = Include;
        Film->Stop();
        Panel->SetContent(SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()
                [SAssignNew(Message, STextBlock).Font(Font(16)).Text(FText::FromString(TEXT("Checking shots…")))]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 12)
                [Button(TEXT("Cancel"), [this]() { Cancel(); })]);
        FSlateApplication::Get().SetKeyboardFocus(AsShared(), EFocusCause::Navigation);
    }

    void NextCard()
    {
        FPath File;
        const auto Result = Writing ? Film->ExportNext(File) : Film->ReviewNext(Recipe);
        const int Count = int(Film->Shots().size());
        if (Result == EResult::Ok && (Writing ? File.empty() : int(Film->Reviewed().size()) < Count))
        {
            ++Completed;
            Message->SetText(FText::FromString(FString::Printf(TEXT("%s · %d of %d"),
                Writing ? TEXT("Preparing story") : TEXT("Checking shots"), Completed, Count)));
            return;
        }
        Busy = false;
        if (Reading && Result == EResult::Ok)
        {
            const auto Transcript = SNew(SMultiLineEditableTextBox)
                .IsReadOnly(true).AutoWrapText(true).Font(Font(17))
                .ReadOnlyForegroundColor(Paper).FocusedForegroundColor(Paper)
                .ForegroundColor(Paper).BackgroundColor(FLinearColor(.005f, .022f, .034f))
                .Text(FText::FromString(Words(Film->Transcript())));
            Screen->SetContent(Transcript);
            Panel->SetContent(SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[Line(TEXT("Film transcript"), 20, SeaGlass)]
                + SVerticalBox::Slot().AutoHeight().Padding(0, 12)
                    [Button(TEXT("Back to film"), [this]() { Cancel(); })]);
            FSlateApplication::Get().SetKeyboardFocus(Transcript, EFocusCause::Navigation);
            return;
        }
        Reading = false;
        FString Notice = FilmError(Result);
        if (!File.empty())
            Notice = FString(TEXT("Saved locally in ")) + File.parent_path().filename().c_str()
                + TEXT(" · ") + File.filename().c_str();
        Display(Film->Show(0), Notice);
    }

    void ReviewMenu(SScrollBox& Menu)
    {
        Menu.AddSlot()[Line(TEXT("Review picture story"), 20, SeaGlass)];
        Menu.AddSlot()[Line(TEXT("Includes this title and the listed pictures, identities and captions. "
            "Page notes and questions stay private. Saves HTML on this device."))];
        Menu.AddSlot().Padding(0, 8)[Button(Recipe ? TEXT("Omit seed and rule") : TEXT("Include seed and rule"),
            [this]() { StartJob(!Recipe, false); })];
        Menu.AddSlot()[Button(TEXT("Cancel export"), [this]() { Cancel(); })];
        int Index = 0;
        for (const auto& Card : Film->Reviewed())
        {
            Menu.AddSlot().Padding(0, 12, 0, 4)[Button(Words(Card.Date), [this, Index]() { Display(Film->Show(Index)); })];
            Menu.AddSlot()[Line(Words(Card.Source), 14, SeaGlass)];
            Menu.AddSlot()[Line(Words(Card.Subject))];
            Menu.AddSlot()[Line(Words(Card.Status), 15, Sand)];
            if (!Card.Caption.empty())
                Menu.AddSlot()[Line(TEXT("Personal caption · ") + Words(Card.Caption))];
            ++Index;
        }
        Menu.AddSlot().Padding(0, 14)[Button(TEXT("Confirm and save HTML"), [this]() { StartJob(Recipe, true); })];
    }
};
}

TSharedRef<SWidget> FilmViewer(TSharedRef<FFilm> Film, FSimpleDelegate Back, float TextScale)
{
    return SNew(SGuideFilm, Film, Back, TextScale);
}
}
