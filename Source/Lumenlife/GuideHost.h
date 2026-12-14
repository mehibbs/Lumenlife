#pragma once

#include "CoreMinimal.h"
#include "GuideCapture.h"
#include "GuideShelfActions.h"

class UCameraComponent;
class ALandfallController;
class ALumeStage;
class UAudioComponent;
namespace LumeGuide { class FFilm; }
class SMultiLineEditableTextBox;
class SWidget;

struct FGuideHost
{
    explicit FGuideHost(bool Proof);
    LumeGuide::FGuide Book;
    LumeGuide::FShelf Shelf;
    LumeGuide::FCapture Capture;
    LumeGuide::FId Preferred{};
    LumeGuide::FId Reopen{};
    FGuid Run;
    bool Active = false;
    bool WasPaused = false;
    bool WasHidden = false;
    bool FromWorlds = false;
    bool CanLoad = false;
    bool AwaitingWorlds = false;
    int32 Focus = 0;
    float OldIdle = 0.f;
    FString Status;
    FString MatchedLeaf;
    int32 MatchedTick = 0;
    FString RequestName;
    FDelegateHandle CaptureHandle;
    TWeakPtr<SWidget> PriorFocus;
    TSharedPtr<SWidget> Editor;
    TSharedPtr<SMultiLineEditableTextBox> TextBox;
    bool Submit = false;
    bool Discard = false;
    bool ProofProfile = false;
    TSharedPtr<LumeGuide::FFilm> Playback;
    TArray<TWeakObjectPtr<UAudioComponent>> HeldVoices;
    void StartFilm(ALumeStage& Stage, ALandfallController& Controller);
    void EndFilm();

    static LumeGuide::FLens ReadLens(const UCameraComponent& Camera, const LumeWatch::FView& Orbit, float Gain);
    bool Check(LumeGuide::EResult Result);
    void List(LumeGuide::FId Prefer = {});
    bool OpenPage(LumeGuide::FId Page, LumeGuide::FId Entry = {});
};
