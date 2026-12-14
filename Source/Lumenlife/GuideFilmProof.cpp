#include "GuideFilmProof.h"
#include "Landfall.h"
#include "FieldGuideStorage.h"
#include "GuideFilm.h"
#include "GuideHost.h"
#include "Camera/CameraComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
// Operate the actual Slate controls in packaged builds too. SimulateClick
// is editor-only, so send the same Space press as keyboard navigation.
TSharedPtr<SWidget> FilmControl(const TSharedRef<SWidget>& Widget, const TCHAR* Label)
{
    if (!Label && Widget->GetType() == FName(TEXT("SEditableTextBox")))
        return Widget;
    if (Label && Widget->GetType() == FName(TEXT("SButton")) && Widget->IsEnabled())
    {
        auto Content = StaticCastSharedRef<SButton>(Widget)->GetContent();
        // Short labels stay on one line inside a scale box. Activate the button itself.
        if (Content->GetType() == FName(TEXT("SScaleBox")))
        {
            auto* Children = Content->GetChildren();
            if (!Children || Children->Num() != 1)
                return nullptr;
            Content = Children->GetChildAt(0);
        }
        if (Content->GetType() == FName(TEXT("STextBlock"))
            && StaticCastSharedRef<STextBlock>(Content)->GetText().ToString() == Label)
            return Widget;
    }
    if (auto* Children = Widget->GetChildren())
        for (int32 Index = 0; Index < Children->Num(); ++Index)
            if (const auto Found = FilmControl(Children->GetChildAt(Index), Label))
                return Found;
    return nullptr;
}

bool FilmPress(const TSharedPtr<SWidget>& Widget, FKey Key)
{
    if (!Widget)
        return false;
    auto& Slate = FSlateApplication::Get();
    Slate.SetKeyboardFocus(Widget, EFocusCause::Navigation);
    if (Slate.GetKeyboardFocusedWidget() != Widget)
        return false;
    const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
    const bool Handled = Slate.ProcessKeyDownEvent(Event);
    const bool Released = Slate.ProcessKeyUpEvent(Event);
    return Handled || Released;
}
}

void FGuideFilmProof::Step(ALumeStage& Stage, UCameraComponent& Camera, const FString& Folder,
                           TFunctionRef<bool(FKey)> Click, TFunctionRef<void(const TCHAR*)> Fail,
                           TFunctionRef<void()> AdvanceOneSecond)
{
    using namespace LumeGuide;
    if (!Stage.Guide || Stage.Directing())
        return Fail(TEXT("missing film host or live director running"));
    auto& Host = *Stage.Guide;
    auto& Shelf = Host.Shelf;
    auto& Clock = Stage.Simulation;
    const auto& Player = Host.Playback;
    const auto Press = [&](const TCHAR* Label)
    {
        return Host.Editor && FilmPress(FilmControl(Host.Editor.ToSharedRef(), Label), EKeys::SpaceBar);
    };
    const auto Type = [&](const TCHAR* Text)
    {
        if (!Host.Editor)
            return false;
        const auto Field = FilmControl(Host.Editor.ToSharedRef(), nullptr);
        if (!Field)
            return false;
        StaticCastSharedPtr<SEditableTextBox>(Field)->SetText(FText::FromString(Text));
        return Press(TEXT("Apply"));
    };
    const auto Shot = [&](const TCHAR* Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder, Name), true, false);
    };
    const auto Outputs = [&]()
    {
        TArray<FString> Files;
        IFileManager::Get().FindFiles(Files, *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ProofFilms1/*.html")), true, false);
        return Files.Num();
    };
    const auto SameView = [&]()
    {
        const auto Now = Host.Book.View(Clock, Clock.Frame.Tick, Clock.Frame.Tick);
        const auto Actual = FGuideHost::ReadLens(Camera, Shelf.Lens.Orbit, Stage.DisplayGain);
        return Storage::SameFrame(Held, Now) && Storage::SameLens(Lens, Actual)
            && Clock.Frame.Focus == Focus && Stage.bFreeze && Stage.Rate == Speed && Stage.bSilent == Silent;
    };
    if (At >= EStep::Title && At <= EStep::Close && (!Player || !Host.Editor || !SameView()))
        return Fail(TEXT("film lost the held view or input ownership"));
    switch (At)
    {
    case EStep::First:
        if (!Stage.GuideOpen() || Host.Editor || !Shelf.Entry() || !Stage.GuidePhoto
            || Shelf.Page.Text.Note != "Near the waterline" || Clock.Frame.Tick != 277)
            return Fail(TEXT("first film picture or private text"));
        Page = Shelf.Page.Id;
        Run = Clock.Ledger.RunId();
        FirstImage = Shelf.Entry()->Picture.Digest;
        break;
    case EStep::Leave:
        Stage.Act(EKeys::Escape);
        Stage.Act(EKeys::Escape);
        if (Stage.GuideOpen() || !Stage.bFreeze)
            return Fail(TEXT("leave before next observation"));
        break;
    case EStep::Advance:
        Stage.Act(EKeys::SpaceBar);
        AdvanceOneSecond();
        Stage.Act(EKeys::SpaceBar);
        if (!Stage.bFreeze || Clock.Frame.Tick != 277 + Count * 16 || Clock.Ledger.RunId() != Run)
            return Fail(TEXT("advance by one observed second"));
        break;
    case EStep::Open:
        if (!Click(EKeys::Zero) || !Stage.GuideOpen())
            return Fail(TEXT("reopen shelf"));
        break;
    case EStep::Page:
        if (!Click(EKeys::One) || Shelf.Page.Id != Page)
            return Fail(TEXT("find the same page"));
        break;
    case EStep::Add:
        ++Count;
        if (!Click(EKeys::K) || Shelf.Entries() != Count || !Shelf.Entry()
            || Shelf.Entry()->Frame != Clock.Frame.Tick)
            return Fail(TEXT("append film observation"));
        if (Count == 2)
        {
            At = EStep::Leave;
            return;
        }
        break;
    case EStep::Capture:
        if (!Click(EKeys::P) || !Host.Capture.Pending())
            return Fail(TEXT("pin final film photograph"));
        break;
    case EStep::Delivered:
        if (!Stage.GuidePhoto || Host.Capture.Pending() || !Shelf.Entry())
            return Fail(TEXT("deliver final film photograph"));
        LastImage = Shelf.Entry()->Picture.Digest;
        Selected = Shelf.Entry()->Id;
        Held = Shelf.Here;
        Lens = Shelf.Lens;
        Focus = Clock.Frame.Focus;
        Speed = Stage.Rate;
        Silent = Stage.bSilent;
        if (LastImage == FHash{} || FirstImage == LastImage || !SameView())
            return Fail(TEXT("distinct film frames"));
        break;
    case EStep::Tools:
        if (!Click(EKeys::M) || Shelf.Pane != EPane::Tools)
            return Fail(TEXT("film tools"));
        break;
    case EStep::Launch:
        if (!Click(EKeys::I) || !Player || Player->Shots().size() != 3 || Player->Frame().Bgra.empty())
            return Fail(TEXT("open film viewer"));
        break;
    case EStep::Title:
        if (!Press(TEXT("Title")))
            return Fail(TEXT("film title"));
        break;
    case EStep::TypeTitle:
        if (!Type(TEXT("Two seconds in the bay")) || Player->Title() != "Two seconds in the bay")
            return Fail(TEXT("apply film title"));
        break;
    case EStep::Next:
        if (!Press(TEXT("Next")) || Player->Index() != 1 || !Player->Frame().Bgra.empty())
            return Fail(TEXT("record-only middle shot"));
        break;
    case EStep::Caption:
        if (!Press(TEXT("Caption")))
            return Fail(TEXT("film caption"));
        break;
    case EStep::TypeCaption:
        if (!Type(TEXT("Between two pictures")) || Player->Frame().Caption != "Between two pictures")
            return Fail(TEXT("apply film caption"));
        break;
    case EStep::Save:
        if (!Press(TEXT("Save film here")) || !Press(TEXT("Restart")) || !Player->Playing() || Player->Index())
            return Fail(TEXT("save and play"));
        break;
    case EStep::Preview:
        Shot(TEXT("Film.png"));
        break;
    case EStep::Gap:
        if (Player->Index() == 0 && Player->Playing())
            return;
        if (Player->Index() != 1 || !Player->Frame().Bgra.empty() || !Press(TEXT("Stop")))
            return Fail(TEXT("timed cut to dated gap"));
        Shot(TEXT("Gap.png"));
        break;
    case EStep::Last:
        if (!Press(TEXT("Next")) || Player->Index() != 2 || Player->Frame().Bgra.empty())
            return Fail(TEXT("final photograph"));
        break;
    case EStep::PagePlay:
        if (!Press(TEXT("Play my page")) || !Player->InPage() || !Player->Playing() ||
            Player->PlaybackCount() != 3 || Player->Index() != 0 || Player->Frame().Bgra.empty())
            return Fail(TEXT("chronological page playback"));
        break;
    case EStep::PageStop:
        if (!Press(TEXT("Stop")) || Player->Playing() || !Press(TEXT("Next")) ||
            Player->Index() != 1 || !Player->Frame().Bgra.empty() || !Player->Frame().Caption.empty())
            return Fail(TEXT("page stop and dated middle record"));
        break;
    case EStep::PageBack:
        if (!Press(TEXT("Back to edit")) || Player->InPage() || Player->Playing() ||
            Player->Index() != 2 || Player->Frame().Bgra.empty() || Outputs())
            return Fail(TEXT("restore edit without starting playback"));
        break;
    case EStep::Read:
        if (!Press(TEXT("Read as text")))
            return Fail(TEXT("open transcript"));
        break;
    case EStep::Back:
        if (Player->Reviewed().size() != 3)
            return;
        if (Player->Transcript().find("Between two pictures") == std::string::npos
            || !Press(TEXT("Back to film")) || Player->Index() != 2 || Outputs())
            return Fail(TEXT("readable cut or return to final shot"));
        break;
    case EStep::Review:
    case EStep::ReviewAgain:
        if (!Press(TEXT("Export picture story")))
            return Fail(TEXT("open story review"));
        break;
    case EStep::Cancel:
        if (Player->Reviewed().size() != 3)
            return;
        if (!FilmPress(Host.Editor, EKeys::Escape) || !Player->Reviewed().empty() || Outputs())
            return Fail(TEXT("cancel export"));
        break;
    case EStep::Confirm:
        if (Player->Reviewed().size() != 3)
            return;
        if (!Press(TEXT("Confirm and save HTML")))
            return Fail(TEXT("confirm story export"));
        break;
    case EStep::Written:
        if (!Player->Reviewed().empty())
            return;
        if (Outputs() != 1)
            return Fail(TEXT("one local story"));
        break;
    case EStep::Close:
        if (!Press(TEXT("Return to page")))
            return Fail(TEXT("close film"));
        break;
    case EStep::Return:
        if (Host.Editor || Player || !Host.HeldVoices.IsEmpty() || Shelf.Pane != EPane::Detail
            || Shelf.Page.Id != Page || !Shelf.Entry() || Shelf.Entry()->Id != Selected
            || Shelf.Entry()->Picture.Digest != LastImage || Shelf.Page.Text.Note != "Near the waterline"
            || !Stage.GuidePhoto || !SameView())
            return Fail(TEXT("exact film return"));
        Shot(TEXT("Return.png"));
        break;
    case EStep::Exit:
    {
        const FString Receipt = TEXT("LUMEN_FILM_DONE seed=709 ticks=277,293,309 photos=2 records=1 return=exact");
        const FString Images = FString(UTF8_TO_TCHAR(Storage::Hex(FirstImage).c_str())) + TEXT("\n")
            + UTF8_TO_TCHAR(Storage::Hex(LastImage).c_str());
        if (!FFileHelper::SaveStringToFile(Images, *FPaths::Combine(Folder, TEXT("FilmImages.txt"))))
            return Fail(TEXT("film image hashes"));
        if (!FFileHelper::SaveStringToFile(Receipt, *FPaths::Combine(Folder, TEXT("FilmVerified.txt"))))
            return Fail(TEXT("film receipt"));
        UE_LOG(LogTemp, Display, TEXT("%s"), *Receipt);
        Stage.SetActorTickEnabled(false);
        FPlatformMisc::RequestExit(false);
        return;
    }
    }
    At = EStep(int32(At) + 1);
}
