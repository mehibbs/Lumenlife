#include "Landfall.h"
#include "PatientCamera.h"
#include "RevisitSession.h"

namespace
{
constexpr auto DirectorHint = TEXT("Cinematic    /    Move or Esc to stop    /    Comma to return to your view");
}

struct FPatientSession
{
    LumeWatch::FPatientCamera Director;
    LumeWatch::TCamera<FTransform>::FSnapshot Before;
};

bool ALumeStage::CanDirect() const
{
    return !bReducedMotion && !bAutoCamera && !bOrbiting && !bFrameChoice && !bGallery &&
        !bLibrary && !Wild.Open && !Wild.Playback && !Simulation.Review && !Simulation.InPast() &&
        !bPanel && !bJournal && !bWorks && !bHelp && !bMixOpen && !FastTravel.Active() &&
        !GuideOpen() && !bPhoto && !bExplorerClip &&
        !Investigation && !JustNow && !FrondPicker && !Revisit && !SettingsMenu && !Mapping() && !Learning() &&
        !Exploring() && !Meals && !Tips && !Blueprint && !District && !Renewal && !Passage &&
        !Flow && !Reach && Genesis < 0. && Film < 0. && AgeFilm < 0. && !PrimeLeft &&
        PlayerView.State().HasLens && !PlayerView.NeedsPlacement() &&
        WatchMode() != LumeWatch::EMode::Still && PlayerView.State().Run == FrondRun();
}

void ALumeStage::ToggleDirector()
{
    using namespace LumeWatch;
    if (Patient)
    {
        StopDirector(true);
        return;
    }
    if (!CanDirect())
    {
        Note(bReducedMotion ? TEXT("Cinematic is off in reduced motion.") :
            TEXT("Return to live Free roam to use Watch for me."));
        return;
    }
    const auto& State = PlayerView.State();
    FPatientTarget Target;
    if (State.Mode == EMode::StayHere)
    {
        if (!CanRevisit())
        {
            Note(TEXT("Mark this place again with Stay here."));
            return;
        }
        Target = FPatientTarget::Place(MarkedPlace->Then.Place, 10. * LumeRevisit::FCircle::Radius);
    }
    else if (State.Material.Id)
        Target = FPatientTarget::Frond(State.Material);
    else if (State.Selected.Id && State.Selected.Id == Simulation.Frame.Focus)
        Target = FPatientTarget::Animal(State.Selected);
    else
    {
        Note(TEXT("Select a Lume or frond, or choose Stay here to watch this place."));
        return;
    }
    auto Session = MakeShared<FPatientSession>();
    Session->Before = PlayerView.Capture();
    const FPatientInput Input{Simulation.Sample(), Simulation.Frame, FrondRun(), Simulation.Frame.Tick};
    if (!Session->Director.Begin(PlayerView, Input, Target))
    {
        Note(TEXT("This subject is no longer available here."));
        return;
    }
    Patient = Session;
    Hits.Reset();
    Note(DirectorHint);
}

bool ALumeStage::InterruptDirector(FKey Button)
{
    if (!Patient) return false;
    const auto Pressed = [&](FKey Key)
    {
        return Button.IsValid() ? Button == Key : Observer->WasInputKeyJustPressed(Key);
    };
    // Escape stops in place. Only the explicit Comma action can restore
    // the saved composition. Other inputs continue to their normal handler.
    if (Pressed(EKeys::Escape))
    {
        StopDirector();
        return true;
    }
    if (Pressed(EKeys::Comma)) return false;
    const bool GuideKey = Pressed(EKeys::Zero);
    if (Button.IsValid() || GuideKey || Pressed(EKeys::AnyKey) || Pressed(EKeys::LeftMouseButton) ||
        Pressed(EKeys::F8) || Pressed(EKeys::Eight) || Pressed(EKeys::C))
    {
        const bool Place = GuideKey && Patient->Before.Mode == LumeWatch::EMode::StayHere;
        StopDirector();
        // Preserve a deliberately watched place as the shelf subject,
        // even when an animal or material was selected underneath it.
        if (Place) PlayerView.StayHere();
    }
    return false;
}

void ALumeStage::StopDirector(bool ReturnView)
{
    if (!Patient) return;
    const auto Session = MoveTemp(Patient);
    Session->Director.Stop();
    if (Flash == DirectorHint)
        FlashTime = 0.;
    Hits.Reset();
    if (!ReturnView || Session->Before.Run != FrondRun()) return;

    // Restore only the composition. The subject could have died since
    // entry, and the clock, selected life and manual controls remain live.
    auto Saved = PlayerView.Capture();
    Saved.View = Session->Before.View;
    Saved.Lens = Session->Before.Lens;
    Saved.Mode = LumeWatch::EMode::FreeRoam;
    if (!PlayerView.Restore(Saved)) return;
    Shot = int32(Saved.View.Shot);
    OrbitPoint = FVector(Saved.View.Aim.X, Saved.View.Aim.Y, Saved.View.Aim.Z);
    PreviousAim = OrbitPoint;
    bCut = true;
}

void ALumeStage::UpdateDirector(double Seconds)
{
    using namespace LumeWatch;
    if (!Patient) return;
    if (!CanDirect())
    {
        StopDirector();
        return;
    }
    int32 ViewWidth = 0, ViewHeight = 0;
    Observer->GetViewportSize(ViewWidth, ViewHeight);
    if (ViewWidth <= 0 || ViewHeight <= 0)
    {
        StopDirector();
        return;
    }
    FPatientInput Input{Simulation.Sample(), Simulation.Frame, FrondRun(), Simulation.Frame.Tick};
    Input.Aspect = double(ViewWidth) / ViewHeight;
    Input.Speed = Rate;
    Input.SafeHeight = bHiddenUI ? .90 : .70;
    Input.Paused = bFreeze;
    const auto Direction = Patient->Director.Update(PlayerView, Input, Seconds);
    if (!Patient->Director.Active())
    {
        const auto Reason = Patient->Director.State();
        StopDirector();
        // Retain the last resolved transform. Never turn a missing subject
        // into a new orbit or a pending chase of its old position.
        if (Reason == EPatientState::Lost || Reason == EPatientState::OutOfView)
        {
            PlayerView.Release();
            bFrameChoice = false;
            bOrbiting = false;
            bCut = false;
        }
        if (Reason == EPatientState::OutOfView)
            Note(TEXT("Out of view. Choose another angle or stay here."));
        else if (Reason == EPatientState::Lost)
            Note(TEXT("Subject lost. The camera will stay here."));
        return;
    }
    if (Direction.Change == EDirection::Hold) return;
    if (!PlayerView.Frame(Direction.View))
    {
        StopDirector();
        return;
    }
    bCut = Direction.Change == EDirection::Cut;
}
