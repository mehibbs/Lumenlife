#include "Observation.h"
#include "ObservationSession.h"
#include "ObservationPlace.h"
#include "FrondSession.h"
#include "Landfall.h"
#include "ExplorerHost.h"
#include "PlaceView.h"
#include "JournalWords.h"
#include "ObservationLinks.inl"

namespace
{
template<class TPressed>
FKey ReadObservationAction(const TArray<FObservationSession::FAction>& Items, int32 Focused,
                           const TPressed& Pressed)
{
    if (Pressed(EKeys::Escape)) return EKeys::Escape;
    if (Pressed(EKeys::Enter)) return Items[Focused].Key;
    for (const auto& Item : Items)
        if (Pressed(Item.Key)) return Item.Key;
    return FKey();
}

bool NavigateKeptMoment(FObservationSession& Session, FLumeClock& Clock, FJustNow& Clip, FKey Action)
{
    auto& Route = Session.Route;
    bool Valid = true;
    if (Action == EKeys::T)
    {
        // Opening the timeline changes the shown record. Copy the selection first.
        const auto Saved = Session.Shown();
        Valid = Route.Timeline(Clock, Clip, Saved.Tick);
        Route.Page.Subject = Saved.Subject;
    }
    else
    {
        Route.Page.Index += Action == EKeys::Left ? 1 : -1;
    }
    Route.Page.Focused = 0;
    return Valid;
}

constexpr int32 TenSecondsInTicks = 10 * FJustNow::TicksPerSecond;

int32 TimelineStep(FKey Action)
{
    if (Action == EKeys::PageUp) return -TenSecondsInTicks;
    if (Action == EKeys::PageDown) return TenSecondsInTicks;
    return Action == EKeys::Left ? -1 : 1;
}

LumeObservation::FSubject AdjacentAnimal(const FLumeClock& Clock, int32 CurrentId, FKey Action)
{
    const auto& Bodies = Clock.Frame.Bodies;
    const int32 Index = Bodies.IndexOfByPredicate([CurrentId](const FLumeBody& Body){
        return Body.Id == CurrentId;
    });
    // From open water, Left starts at the last swimmer and Right at the first.
    const int32 Step = Action == EKeys::Left ? -1 : 1;
    const int32 Base = Index < 0 && Step < 0 ? 0 : Index;
    return LumeObservation::Animal(Clock, Bodies[(Base + Step + Bodies.Num()) % Bodies.Num()].Id);
}
}

void ALumeStage::OpenObservation()
{
    if (JustNow || Investigation) return;
    const bool OrbitingBefore = bOrbiting;
    OpenJustNow();
    if (!JustNow) return;
    auto Session = MakeShared<FObservationSession>();
    auto SubjectKey = LumeObservation::Animal(Simulation,Simulation.Frame.Focus);
    const auto Material = JustNow->View.Material;
    if (Material.Id && Material.Run == FrondRun()) SubjectKey = {0,Material.Id,Material.Born};
    if (!Session->Route.Begin(Simulation,JustNow->Clip,SubjectKey))
    {
        LeaveJustNow();
        return;
    }
    if (!SessionNotes) SessionNotes = MakeShared<FObservationBook>();
    SessionNotes->Bind(JustNow->Clip.Run);
    Session->Book = SessionNotes;
    Session->OriginalLiveFocus = LiveFocus;
    Session->OriginalShot = Shot;
    Session->Panel = bPanel;
    Session->Journal = bJournal;
    Session->Family = bFamily;
    Session->Works = bWorks;
    Session->Orbiting = OrbitingBefore;
    Session->CloseView = CloseView;
    Investigation = Session;
}

bool ALumeStage::ReturnObservation()
{
    const auto Session = MoveTemp(Investigation);
    if (FrondPicker) FrondInput(EKeys::Escape);
    if (!JustNow || !LeaveJustNow()) return false;
    LiveFocus = Session->OriginalLiveFocus;
    Shot = Session->OriginalShot;
    CloseView = Session->CloseView;
    bPanel = Session->Panel;
    bJournal = Session->Journal;
    bFamily = Session->Family;
    bWorks = Session->Works;
    bOrbiting = Session->Orbiting;
    return true;
}

void ALumeStage::BrowseSubjects()
{
    // Use the normal overlap picker and its preview. Bring the nearest
    // projected neighbours of the current selection to the top for keyboard use.
    const auto& Frame = Simulation.Frame;
    int32 Width = 0, Height = 0;
    Observer->GetViewportSize(Width,Height);
    FVector2D Aim(Width*.5,Height*.5);
    const auto Key = Investigation->Route.Record.Subject;
    const auto* Life = Frame.Get(Key.Life);
    const auto* Piece = LumeFrond::Find(Frame,FrondRun(),{FrondRun(),Key.Piece,Key.Born});
    FVector2D Point;
    if ((Life || Piece) && Observer->ProjectWorldLocationToScreen(Life ? Life->Position : Piece->Position,Point))
        Aim = Point;
    auto Picker = MakeShared<FFrondPicker>();
    auto& Choices = Picker->Choices;
    Choices.Overlap = true;
    const auto Range = [&](const FVector& Centre){
        FVector2D Pixel;
        return Observer->ProjectWorldLocationToScreen(Centre,Pixel) ? FVector2D::Distance(Pixel,Aim) : 1.e30;
    };
    for (const auto& Body : Frame.Bodies)
        Choices.Items.push_back({Body.Id,{},Range(Body.Position)});
    for (const auto& Frond : Frame.Fronds)
        Choices.Items.push_back({0,{FrondRun(),Frond.Id,Frond.Born},Range(Frond.Position)});
    if (!Choices.Count())
    {
        Investigation->Notice = TEXT("No swimmers or fronds are recorded here.");
        return;
    }
    Choices.Order();
    ShowFrondPicker(Picker);
}

void ALumeStage::ObservationPicker(FKey Button)
{
    const auto Pressed = [&](FKey Key){
        return Button.IsValid() ? Key == Button : Observer->WasInputKeyJustPressed(Key);
    };
    auto& Choices = FrondPicker->Choices;
    int32 Pick = Pressed(EKeys::Enter) ? Choices.Index : INDEX_NONE;
    for (int32 Row=0; Row<LumeFrond::FChoices::Rows; ++Row)
        if (Pressed(FWildlife::RowKey(Row))) Pick = Choices.Top()+Row;
    if (Pick < 0 || Pick >= Choices.Count())
    {
        if (Pressed(EKeys::Tab) && (Observer->IsInputKeyDown(EKeys::LeftShift) || Observer->IsInputKeyDown(EKeys::RightShift)))
            Button = EKeys::Up;
        FrondInput(Button);
        return;
    }
    const auto Candidate = Choices.Items[Pick];
    // Close the picker without committing a live selection. This choice
    // belongs to the investigation until the player explicitly follows it.
    FrondInput(EKeys::Escape);
    auto& Route = Investigation->Route;
    Route.Push(LumeObservation::EPanel::Card,Simulation,JustNow->Clip);
    Route.Page.Subject = Candidate.Life ? LumeObservation::Animal(Simulation,Candidate.Life)
        : LumeObservation::FSubject{0,Candidate.Material.Id,Candidate.Material.Born};
    if (!Route.Refresh(Simulation,JustNow->Clip)) ReturnObservation();
}

void ALumeStage::ObservationInput(FKey Button)
{
    using namespace LumeObservation;
    auto& Session = *Investigation;
    auto& Route = Session.Route;
    auto& Page = Route.Page;
    auto& Clip = JustNow->Clip;
    if (!Clip.Current(Simulation))
    {
        ReturnObservation();
        return;
    }
    if (FrondPicker)
    {
        ObservationPicker(Button);
        return;
    }
    const auto Pressed = [&](FKey Key){
        return Button.IsValid() ? Key == Button : Observer->WasInputKeyJustPressed(Key);
    };
    if (Pressed(EKeys::H))
    {
        JustNowInput(EKeys::H);
        return;
    }
    const auto Items = Session.Actions(Simulation,Clip);
    Page.Focused = FMath::Clamp(Page.Focused,0,Items.Num()-1);
    if (Pressed(EKeys::Tab))
    {
        const bool Reverse = Observer->IsInputKeyDown(EKeys::LeftShift) || Observer->IsInputKeyDown(EKeys::RightShift);
        Page.Focused = (Page.Focused + Items.Num() + (Reverse ? -1 : 1)) % Items.Num();
        bHiddenUI = false;
        return;
    }
    const FKey Action = ReadObservationAction(Items, Page.Focused, Pressed);
    if (!Action.IsValid()) return;
    if (Action == EKeys::K)
    {
        if (CanOpenGuide())
            OpenGuide();
        else
            Session.Notice = TEXT("The field guide is unavailable in this view.");
        return;
    }
    Session.Notice.Reset();
    Hits.Reset();
    JustNow->HoldFrame = true;
    if (Action == EKeys::BackSpace || (Action == EKeys::Escape && Route.History.empty()))
    {
        ReturnObservation();
        return;
    }
    bHiddenUI = false;
    const auto& Fact = Route.Record;
    if (Action == EKeys::End || Action == EKeys::Five || Action == EKeys::Six)
    {
        // Returning destroys the session. Resolve the saved identity against the restored frame.
        const auto Target = Fact.Subject;
        if (!ReturnObservation()) return;
        bHiddenUI = false;
        if (Action == EKeys::End) SeekForViewer(Simulation.Present(),true);
        else if (Action == EKeys::Six)
        {
            if (WatchMode() != LumeWatch::EMode::StayHere) WatchAction(EKeys::Six);
            MarkPlace();
        }
        else if (Target.Piece)
        {
            SelectFrond({FrondRun(),Target.Piece,Target.Born});
            FollowFrond();
        }
        else if (Target.Same(Animal(Simulation,Target.Life)) && Simulation.Frame.Get(Target.Life))
        {
            InspectLife(Target.Life);
            if (WatchMode() != LumeWatch::EMode::Follow) WatchAction(EKeys::Five);
        }
        return;
    }
    bool Valid = true;
    if (Action == EKeys::Escape) Valid = Route.Back(Simulation,Clip);
    else if (Action == EKeys::Q)
    {
        Clip.Playing = false;
        BrowseSubjects();
    }
    else if (Action == EKeys::W) Route.Push(EPanel::Evidence,Simulation,Clip);
    else if (Action == EKeys::Y) Route.Push(EPanel::Source,Simulation,Clip);
    else if (Action == EKeys::Z)
    {
        Clip.Playing = false;
        Session.Notice = Session.Book->Keep(Fact,Clip.Position,JustNow->View)
            ? TEXT("Kept for this session. Open Kept moments on the first card.")
            : TEXT("This moment is already kept.");
    }
    else if (Action == EKeys::P) Route.Push(EPanel::Kept,Simulation,Clip);
    // On a kept card T opens its date. On the evidence card T opens tools.
    else if (Page.Panel == EPanel::Kept)
        Valid = NavigateKeptMoment(Session, Simulation, Clip, Action);
    else if (Action == EKeys::T) Route.Push(EPanel::Tools,Simulation,Clip);
    else if (Page.Panel == EPanel::Source)
    {
        const int32 Tick = Action == EKeys::M ? Fact.Placement.Placed : SourceTick(Fact);
        Valid = Route.Timeline(Simulation,Clip,Tick);
    }
    else if (Page.Panel == EPanel::Replay)
    {
        JustNowInput(Action);
        if (!JustNow)
        {
            Investigation.Reset();
            return;
        }
    }
    else if (Page.Panel == EPanel::Timeline)
    {
        Valid = Clip.PauseAt(Simulation, Clip.Position + TimelineStep(Action));
    }
    else if (Action == EKeys::PageUp)
        Valid = Route.Timeline(Simulation, Clip, FMath::Max(Route.Oldest, Fact.Tick - TenSecondsInTicks));
    else if (Action == EKeys::J) Valid = Route.Replay(Simulation,Clip);
    else if (Action == EKeys::Left || Action == EKeys::Right)
    {
        Page.Subject = AdjacentAnimal(Simulation, Page.Subject.Life, Action);
    }
    else if (Action == EKeys::F || Action == EKeys::V || Action == EKeys::M || Action == EKeys::U)
    {
        Route.Push(EPanel::Evidence,Simulation,Clip);
        Page.Subject = EvidenceSubject(Simulation, Fact, Action);
    }
    else
    {
        ObservationChild(Action);
        return;
    }
    if (!Valid || !Route.Refresh(Simulation,Clip)) ReturnObservation();
}

void ALumeStage::ObservationChild(FKey Action)
{
    auto& Session = *Investigation;
    const auto& Record = Session.Route.Record;
    JustNow->Clip.Playing = false;
    Session.Parked = MoveTemp(JustNow);
    bPanel = false;
    bJournal = false;
    bWorks = false;
    bFamily = false;
    Session.Side = Action == EKeys::I || Action == EKeys::B || Action == EKeys::G;
    if (Session.Side)
    {
        bPanel = Action == EKeys::I;
        bJournal = Action == EKeys::G;
        bWorks = Action == EKeys::B;
        return;
    }
    if (Action == EKeys::F5 || Action == EKeys::F10)
    {
        OpenExplorer(Record.Subject.Life,false);
        if (Explorer && Action == EKeys::F10)
        {
            Explorer->Model->Send(ELifeAction::Social,Record.Subject.Life);
            UpdateExplorer();
        }
        if (Explorer) return;
    }
    else if (Action == EKeys::F7)
    {
        PlaceInput(Action);
        Session.MatchPlace = Places && Record.Placement.Visit > 0;
        if (Places) return;
    }
    else if (Action == EKeys::F12)
    {
        LearnInput(Action);
        if (Learning()) return;
    }
    else if (Action == EKeys::A)
    {
        WildInput(Action);
        const auto& Beat = Record.Beat;
        const int32 Index = Wild.Choices.IndexOfByPredicate([&](const FLumeBeat& Item){
            return Item.Tick == Beat.Tick && Item.Kind == Beat.Kind && Item.A == Beat.A && Item.B == Beat.B
                && Item.Value == Beat.Value && Item.Position == Beat.Position;
        });
        if (Wild.Open && Index != INDEX_NONE)
        {
            Wild.Index = Index;
            return;
        }
        if (Wild.Open) WildInput(EKeys::Escape);
    }
    Session.Notice = TEXT("That record is unavailable at this date.");
    ResumeObservation();
}

bool ALumeStage::ObservationSideInput(FKey Button)
{
    if (!Investigation->Side || Wild.Open || Explorer || Simulation.Review || Film >= 0. || AgeFilm >= 0.) return false;
    const auto Key = [&](FKey Test){
        return Button.IsValid() ? Test == Button : Observer->WasInputKeyJustPressed(Test);
    };
    if (Key(EKeys::BackSpace) || Key(EKeys::Escape) || (bPanel && Key(EKeys::I))
        || (bJournal && Key(EKeys::G)) || (bWorks && Key(EKeys::B)))
    {
        bPanel = false;
        bJournal = false;
        bWorks = false;
        bFamily = false;
        ResumeObservation();
        if (JustNow && Key(EKeys::BackSpace)) ReturnObservation();
        return true;
    }
    // The instrument owns its normal links, but live time and camera
    // shortcuts cannot take over a borrowed reading pane.
    if (Key(EKeys::F5) || Key(EKeys::F6) || Key(EKeys::F10) || Key(EKeys::F8)
        || Key(EKeys::H) || Key(EKeys::Z) || (bJournal && Key(EKeys::F))) return false;
    if (bWorks && Key(EKeys::V) && Simulation.IsWorkingShore()) return false;
    if (bJournal && !bFamily)
    {
        for (int32 Index=0; Index<LL_PAGES; ++Index)
        {
            if (!Key(LumeBook::Key(Index))) continue;
            const int32 Date = Simulation.Record().marks[Index].tick;
            auto& Session = *Investigation;
            if (Date && Date >= Session.Route.Oldest && Date <= Simulation.Frame.Tick)
            {
                Session.Side = false;
                bJournal = false;
                ResumeObservation();
                if (JustNow && !Session.Route.Timeline(Simulation,JustNow->Clip,Date)) ReturnObservation();
            }
            return true;
        }
    }
    if (Key(EKeys::Y) || (bWorks && (Key(EKeys::X) || Key(EKeys::U))))
    {
        // Explicit navigation out of the reader belongs to the normal HUD.
        Investigation.Reset();
        return false;
    }
    return true;
}

void ALumeStage::MatchObservationPlace()
{
    auto& Session = *Investigation;
    if (!Session.MatchPlace) return;
    const auto& Reader = *Places->Reader;
    const auto& Book = Reader.Book;
    if (!Reader.Failed && !Book.Ready) return;
    Session.MatchPlace = false;
    const auto& Record = Session.Route.Record;
    if (!Reader.Failed && Places->Run == Record.Run && Reader.Rules == Record.Rules
        && LumeObservation::SelectVisit(Record,Book,Places->Selection)) return;
    // A shade credit alone does not establish an unchanged shelter.
    PlaceInput(EKeys::Escape);
    Session.Notice = TEXT("No matching visit to an unchanged shelter remains in Places.");
    ResumeObservation();
}

void ALumeStage::ResumeObservation()
{
    auto& Session = *Investigation;
    if (!Session.Parked || Session.Parked->Clip.Run != Simulation.Ledger.RunId())
    {
        Investigation.Reset();
        return;
    }
    if (Explorer || Mapping() || Learning() || Wild.Open || Simulation.Review || Reach || Renewal || District || Blueprint)
        return;
    if (Session.Side && (bPanel || bJournal || bWorks)) return;
    // A deliberate Follow, View in sea or Go live commits a different view.
    if (!bFreeze || bFrameChoice || !Session.Parked->Clip.Current(Simulation))
    {
        Investigation.Reset();
        return;
    }
    JustNow = MoveTemp(Session.Parked);
    Session.Side = false;
    Session.MatchPlace = false;
    bHiddenUI = false;
    DisplayGain = 1.f;
    bCut = true;
    bRefreshSea = true;
    Hits.Reset();
    if (!PlayerView.Restore(JustNow->View) || !Session.Route.Refresh(Simulation,JustNow->Clip))
    {
        ReturnObservation();
        return;
    }
    PlayerCamera(0.f,0.);
    Sound();
}

void ALumeStage::AdvanceObservation(float Seconds)
{
    UpdateJustNow(Seconds);
    if (!Investigation) return;
    if (!JustNow)
    {
        Investigation.Reset();
        return;
    }
    auto& Route = Investigation->Route;
    if (Route.Record.Tick != Simulation.Frame.Tick && !Route.Refresh(Simulation,JustNow->Clip))
        ReturnObservation();
}
