#include "Revisit.h"
#include "Landfall.h"
#include "RevisitSession.h"
#include "Camera/CameraComponent.h"

FString FRevisitSession::DifferenceText() const
{
    using namespace LumeRevisit;
    if (Pair.NewEra)
        return TEXT("A new era began. These are separate observations at the same point.");
    if (Pair.Differences.empty())
        return Pair.Now.Pieces.empty() ? TEXT("No frond centres inside on either date.")
            : TEXT("The sampled fronds match at both dates.");
    const auto& Change = Pair.Differences[Row];
    const auto& A = Change.Before;
    const auto& B = Change.After;
    const int32 Slot = Change.Kind == EChange::Added ? B.Slot : A.Slot;
    FString Text = FString::Printf(TEXT("%d of %d     /     Frond #%d     "), Row + 1, int32(Pair.Differences.size()), Slot);
    if (Change.Kind == EChange::Absent)
        return Text + TEXT("No longer in the record.");
    if (Change.Kind == EChange::Replaced)
        return Text + TEXT("The slot now holds a different frond.");
    if (Change.Kind == EChange::Added)
        return Text + TEXT("Inside on the later date only.");
    if (Change.Kind == EChange::Outside)
        Text += TEXT("Now outside the circle");
    else
        Text += Change.Moved() ? TEXT("Different centre") : TEXT("Same centre");
    if (Change.Placement())
        Text += FString::Printf(TEXT("   ·   placement %d → %d at tick %d by #%d"), A.Revision, B.Revision, B.Placed, B.Maker);
    if (A.Links != B.Links)
        Text += TEXT("   ·   links differ");
    if (A.Holder != B.Holder)
        Text += B.Holder ? FString::Printf(TEXT("   ·   held by #%d"), B.Holder) : TEXT("   ·   no longer held");
    if (A.Angle != B.Angle)
        Text += TEXT("   ·   angle differs");
    if (A.Wear != B.Wear)
        Text += TEXT("   ·   wear differs");
    return Text;
}

bool ALumeStage::CanRevisit() const
{
    return MarkedPlace && MarkedPlace->Then.Visible(Simulation);
}

bool ALumeStage::ReadMarkedPlace(FRevisitMark& Out) const
{
    Out = {};
    if (!CanRevisit())
        return false;
    Out = *MarkedPlace;
    return true;
}

void ALumeStage::MarkPlace()
{
    const auto& State = PlayerView.State();
    const auto Point = PlayerView.Place(Simulation.Frame.Epoch);
    auto Site = MakeShared<FRevisitSite>();
    if (!State.HasLens || !Site->Then.Read(Simulation, Point))
    {
        Note(TEXT("The place could not be marked at this date."));
        return;
    }
    Site->View = State.View;
    Site->Lens = State.Lens;
    Site->Vacancy.Observe(Site->Then.Area, Simulation.Sample());
    MarkedPlace = Site;
    Note(TEXT("Place marked for this world. Use Revisit to compare it later."));
}

void ALumeStage::ObservePlace()
{
    if (!MarkedPlace)
        return;
    if (!MarkedPlace->Then.SameRun(Simulation))
    {
        Revisit.Reset();
        MarkedPlace.Reset();
        return;
    }
    if (!Revisit && !JustNow && !Wild.Open && !Simulation.Review && Genesis < 0. && Film < 0. && AgeFilm < 0.
        && Simulation.Frame.Tick > MarkedPlace->Vacancy.Through)
        MarkedPlace->Vacancy.Observe(MarkedPlace->Then.Area, Simulation.Sample());
}

void ALumeStage::OpenRevisit()
{
    if (!CanRevisit())
    {
        Note(TEXT("Choose Stay here to mark a view first."));
        return;
    }
    auto Session = MakeShared<FRevisitSession>();
    Session->Site = MarkedPlace;
    Session->Caller = PlayerView.Capture();
    if (!Session->Caller.HasLens || !Session->Pair.Compare(MarkedPlace->Then, Simulation))
    {
        Note(TEXT("Could not verify this place at the current date."));
        return;
    }
    Session->Available = MarkedPlace->Then.Tick >= Simulation.Oldest();
    Session->Paused = bFreeze;
    Session->Hidden = bHiddenUI;
    Session->Past = Simulation.InPast();
    Session->Focus = Simulation.Frame.Focus;
    Session->Gain = DisplayGain;
    Session->Lens = MarkedPlace->Lens;

    // If falling water has exposed the bed at the eye, raise both views
    // equally. Preserve yaw, pitch, zoom and the measured planar centre.
    FVector Eye = Session->Lens.World.GetLocation();
    Session->Lift = FMath::Max(0., Simulation.Frame.Surface(Eye.X, Eye.Y) + 8. - Eye.Z);
    Eye.Z += Session->Lift;
    Session->Lens.World.SetLocation(Eye);
    Revisit = Session;
    bFreeze = true;
    bHiddenUI = false;
    bOrbiting = false;
    DisplayGain = 1.f;
    Simulation.Frame.Focus = 0;
    Hits.Reset();
    Sound();
    Lens->SetWorldTransform(Session->Lens.World);
    Lens->SetFieldOfView(Session->Lens.Fov);
    auto& Post = Lens->PostProcessSettings;
    Post.DepthOfFieldFocalDistance = Session->Lens.FocalDistance;
    Post.DepthOfFieldFstop = Session->Lens.Aperture;
    Post.AutoExposureBias = Session->Lens.ExposureBias;
    bCut = true;
    FinishCamera();
}

void ALumeStage::RevisitDate(bool Earlier)
{
    if (Earlier == Revisit->Earlier || (Earlier && !Revisit->Available))
        return;
    const auto& SelectedDate = Earlier ? Revisit->Site->Then : Revisit->Pair.Now;
    if (SelectedDate.Cursor > Revisit->Pair.Now.Cursor || SelectedDate.Tick < Simulation.Oldest())
        return;
    // The original current date is a hard upper bound, including in rewind.
    Simulation.Seek(SelectedDate.Cursor);
    Simulation.Render();
    Revisit->Earlier = Earlier;
    Simulation.Frame.Focus = 0;
    Hits.Reset();
    bCut = true;
    FinishCamera();
}

void ALumeStage::CloseRevisit(bool Stay)
{
    RevisitDate(false);
    const auto Session = MoveTemp(Revisit);
    auto View = Session->Caller;
    if (Stay)
    {
        View.View = Session->Site->View;
        View.View.Aim.Z += Session->Lift;
        View.Lens = Session->Lens;
        View.Mode = LumeWatch::EMode::StayHere;
        Shot = int32(View.View.Shot);
        OrbitPoint = FVector(View.View.Aim.X, View.View.Aim.Y, View.View.Aim.Z);
        PreviousAim = OrbitPoint;
    }
    PlayerView.Restore(View);
    Simulation.Frame.Focus = Session->Focus;
    DisplayGain = Session->Gain;
    bHiddenUI = Session->Hidden;
    bFreeze = Session->Paused;
    Hits.Reset();
    ClearContacts(Simulation.Frame.Tick);
    Sound();
    bCut = true;
    bRefreshSea = true;
}

void ALumeStage::RevisitInput(FKey Button)
{
    if (!Revisit->Site->Then.SameRun(Simulation))
    {
        Revisit.Reset();
        MarkedPlace.Reset();
        Hits.Reset();
        return;
    }
    const auto Key = [&](FKey Code)
    {
        return Button.IsValid() ? Button == Code : Observer->WasInputKeyJustPressed(Code);
    };
    if (Key(EKeys::Escape) || Key(EKeys::Period))
        CloseRevisit(false);
    else if (Key(EKeys::Enter))
        CloseRevisit(true);
    else if (Key(EKeys::H))
        bHiddenUI = !bHiddenUI;
    else if (Key(EKeys::Left) || Key(EKeys::Right))
        RevisitDate(Key(EKeys::Left));
    else if (!Revisit->Earlier && !Revisit->Pair.Differences.empty() && (Key(EKeys::Up) || Key(EKeys::Down)))
    {
        const int32 Count = int32(Revisit->Pair.Differences.size());
        Revisit->Row = (Revisit->Row + Count + (Key(EKeys::Up) ? -1 : 1)) % Count;
    }
}
