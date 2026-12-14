#include "Landfall.h"
#include "GuideHost.h"
#include "GuideFilmViewer.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Widgets/SWidget.h"

void FGuideHost::StartFilm(ALumeStage& Stage, ALandfallController& Controller)
{
    auto* Viewport = Stage.GetWorld()->GetGameViewport();
    if (!Viewport || !Active || Stage.Directing() || Editor || Capture.Pending() || Run != Stage.Simulation.Ledger.RunId())
        return;
    const auto Model = MakeShared<LumeGuide::FFilm>();
    const FString Saved = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
    if (!Check(Model->Open(Book, Shelf.Page.Id, Shelf.Scope(), *Saved, ProofProfile)))
        return;

    // The shelf has already paused the clock and some channels. Only
    // borrow the remaining active voices, leaving the player's mix alone.
    TInlineComponentArray<UAudioComponent*> Voices;
    Stage.GetComponents(Voices);
    for (auto* Voice : Voices)
    {
        if (Voice && Voice->IsPlaying() && Voice->GetPlayState() != EAudioComponentPlayState::Paused)
        {
            Voice->SetPaused(true);
            HeldVoices.Add(Voice);
        }
    }
    Playback = Model;
    const TWeakPtr<FGuideHost> Weak = Stage.Guide;
    Editor = LumeGuide::FilmViewer(Model, FSimpleDelegate::CreateLambda([Weak]()
    {
        if (const auto Host = Weak.Pin())
            Host->Discard = true;
    }), Stage.StudyTextScale());
    Shelf.Pane = LumeGuide::EPane::Detail;
    Viewport->AddViewportWidgetContent(Editor.ToSharedRef(), 120);
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Editor);
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Controller.SetInputMode(Mode);
    Controller.FlushPressedKeys();
    FSlateApplication::Get().SetKeyboardFocus(Editor, EFocusCause::Navigation);
}

void FGuideHost::EndFilm()
{
    if (!Playback)
        return;
    Playback->Close();
    Playback.Reset();
    for (const auto& Held : HeldVoices)
        if (auto* Voice = Held.Get())
            if (Voice->GetPlayState() == EAudioComponentPlayState::Paused)
                Voice->SetPaused(false);
    HeldVoices.Reset();
}
