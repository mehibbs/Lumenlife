#include "Landfall.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "Misc/CoreDelegates.h"
#include "UnrealClient.h"

int64 ALumeStage::TravelNowUs()
{
    return int64(FPlatformTime::Seconds() * 1000000.);
}

bool ALumeStage::CanFastTravel() const
{
    return !DeskVisit && (!bProof || TravelProof.IsValid()) && !bBench && !bWalkthrough && !bGallery && !bAudioProof
        && !FastTravel.Active() && !JustNow && !bPhoto && !bRefreshSea && !PrimeLeft
        && Genesis < 0. && Film < 0. && AgeFilm < 0.
        && !bLibrary && !bHelp && !bMixOpen && !bJournal && !bWorks && !Wild.Open && !Wild.Playback
        && !Simulation.Review && !SettingsMenu && !Exploring() && !bExplorerClip && !Learning() && !Mapping()
        && !Meals && !Tips && !Blueprint && !Renewal && !District && !Passage && !Flow && !Reach
        && !bAutoCamera && PlayerView.State().HasLens;
}

void ALumeStage::OpenFastTravel()
{
    TravelView = PlayerView.Capture();
    bTravelPaused = bFreeze;
    bTravelHidden = bHiddenUI;
    TravelRate = Rate;
    TravelInterruptedUs = 0;
    FastTravel.Open(Simulation, Simulation.Frame.Focus);
    bFreeze = true;
    bHiddenUI = false;
    DisplayGain = 1.f;
    ExitWindow = 0.f;
    Hits.Reset();
    Sound();

    // A deactivate/reactivate pair can occur entirely between two ticks.
    // Latch the time only. Never seek or tear down a viewport in a callback.
    TravelBackground = FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &ALumeStage::InterruptFastTravel);
    TravelActivation = FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(this, [this](bool Active)
    {
        if (!Active)
            InterruptFastTravel();
    });
}

void ALumeStage::InterruptFastTravel()
{
    if (!TravelInterruptedUs)
        TravelInterruptedUs = TravelNowUs();
}

bool ALumeStage::TravelLostFocus() const
{
    if (TravelInterruptedUs)
        return true;
    // RenderOffscreen has no foreground window. Its proof drives the same
    // latched interruption above, independent of desktop focus.
    if (TravelProof)
        return false;
    const UGameViewportClient* Client = GetWorld()->GetGameViewport();
    return !FSlateApplication::Get().IsActive() || !Client || !Client->Viewport
        || (!Client->Viewport->HasFocus() && !Client->Viewport->HasMouseCapture());
}

void ALumeStage::RestoreTravelViewport()
{
    if (UGameViewportClient* Client = TravelViewport.Get())
        Client->bDisableWorldRendering = bTravelWorldDisabled;
    TravelViewport.Reset();
    TravelInterruptedUs = 0;
    if (TravelBackground.IsValid())
        FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(TravelBackground);
    if (TravelActivation.IsValid() && FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(TravelActivation);
    TravelBackground.Reset();
    TravelActivation.Reset();
}

void ALumeStage::EndFastTravel(AActor*, EEndPlayReason::Type)
{
    RestoreTravelViewport();
    FastTravel.Reset();
}

void ALumeStage::HandleFastTravel(FLumeFastForwardSession::EAction Action)
{
    using EAction = FLumeFastForwardSession::EAction;
    if (Action == EAction::None)
        return;
    Hits.Reset();
    if (Action == EAction::Saved)
    {
        LastKeep = Simulation.Frame.Tick;
        return;
    }
    if (Action == EAction::Started)
    {
        TravelStoppedUs = 0;
        if (UGameViewportClient* Client = GetWorld()->GetGameViewport())
        {
            TravelViewport = Client;
            bTravelWorldDisabled = Client->bDisableWorldRendering;
            Client->bDisableWorldRendering = true;
        }
        FastClock = {};
        bOrbiting = false;
        return;
    }

    RestoreTravelViewport();
    Idle = 0.f;
    if (Action == EAction::Cancelled)
    {
        bFreeze = bTravelPaused;
        Rate = TravelRate;
    }
    else
    {
        bFreeze = true;
        Rate = 1.;
    }
    if (Action == EAction::Stopped)
    {
        // The session rendered the completed tick. Keep the original place,
        // even if a followed swimmer moved or died during the interval.
        PlayerView.Restore(TravelView);
        auto& Frame = Simulation.Frame;
        if (Frame.Focus && !Frame.Get(Frame.Focus))
        {
            PlayerView.Track({});
            Frame.Focus = 0;
            bPanel = false;
        }
        else if (WatchMode() == LumeWatch::EMode::Follow)
            PlayerView.Release();
        bCut = true;
        bFrameChoice = false;
        Landing = Frame.FirstLanding;
        Hero = Frame.Pioneer;
        StoryTick = Frame.Tick;
        StoryDelay = 0.f;
        DiscoveryLeft = 0.f;
        FlashTime = 0.f;
        Welcome = 0.f;
        ClearContacts(Frame.Tick);
    }
    else if (Action != EAction::Replaced)
        bHiddenUI = bTravelHidden;
    Sound();
    if (Action == EAction::Stopped && TravelProof)
        TravelStoppedUs = TravelNowUs();
    if (Action == EAction::Family)
        OpenExplorer(FastTravel.SelectedId(), false);
}

void ALumeStage::UpdateFastTravel()
{
    if (!FastTravel.Active())
        return;
    if (TravelLostFocus())
    {
        // Do not bill the suspended interval, or resume the previous speed
        // automatically if focus was lost on the confirmation page.
        bTravelPaused = true;
        const int64 StopUs = TravelInterruptedUs ? TravelInterruptedUs : TravelNowUs();
        HandleFastTravel(FastTravel.Interrupt(Simulation, StopUs));
        return;
    }
    if (!FastTravel.Running())
        return;

    const auto Stop = [this]()
    {
        return TravelLostFocus() || !TravelViewport.IsValid() || TravelViewport.Get() != GetWorld()->GetGameViewport();
    };
    const auto Save = [this]()
    {
        // AutoSave owns eligibility, rotation and SavedTick. A normal save
        // failure must stop the run rather than disappear behind the HUD.
        const bool Due = !bProof && Simulation.Frame.Tick - SavedTick >= 160;
        AutoSave();
        return !Due || SavedTick == Simulation.Frame.Tick;
    };
    HandleFastTravel(FastTravel.Update(Simulation, TravelNowUs, Stop, AutoElapsed, Save));
}
