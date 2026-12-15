#include "ObservationSession.h"
#include "ObservationLinks.inl"
#include "LumeNames.h"
#include "Wildlife.h"

namespace
{
using LumeObservation::EPanel;
using LumeObservation::FRecord;

FString AnimalName(const FRecord& Record,int32 Id)
{
    return FString::Printf(TEXT("%s #%d"),*LumeName(Id,Record.Seed),Id);
}
}

const FRecord& FObservationSession::Shown() const
{
    if (Route.Page.Panel == EPanel::Kept)
        if (const auto* Entry = Book->At(Route.Record,Route.Page.Index)) return Entry->Record;
    return Route.Record;
}

FString FObservationSession::Title() const
{
    const auto& Record = Shown();
    if (Record.Subject.Life) return AnimalName(Record,Record.Subject.Life);
    if (Record.Subject.Piece) return FString::Printf(TEXT("Frond #%d"),Record.Subject.Piece);
    return Route.Page.Subject.Life || Route.Page.Subject.Piece ? TEXT("No match at this date") : TEXT("Open water");
}

FString FObservationSession::Caption() const
{
    const auto& Record = Shown();
    const auto& Piece = Record.Placement;
    if (Record.Subject.Piece)
    {
        if (Piece.Holder)
            return FString::Printf(TEXT("%s has held this frond since tick %d."),*AnimalName(Record,Piece.Holder),Piece.HeldSince);
        if (Piece.Visitor)
            return FString::Printf(TEXT("%s used its shade at tick %d after %s placed it."),*AnimalName(Record,Piece.Visitor),
                Piece.Visit,*AnimalName(Record,Piece.Maker));
        if (Piece.Maker)
            return FString::Printf(TEXT("%s placed this frond at tick %d."),*AnimalName(Record,Piece.Maker),Piece.Placed);
        return TEXT("This frond is visible here. No placement or holder is verified in this era.");
    }
    if (!Record.Present)
        return Route.Page.Subject.Life || Route.Page.Subject.Piece
            ? TEXT("This subject has no matching record at this tick.") : TEXT("Choose a swimmer or a frond to inspect.");
    if (Record.Beat.Kind)
        return FWildlife::Describe(Record.Beat,Record.Seed) + FString::Printf(TEXT(" at tick %d."),Record.Beat.Tick);
    if (Piece.Visitor == Record.Subject.Life)
        return FString::Printf(TEXT("The last recorded shade visit to frond #%d was at tick %d."),Piece.Frond.Piece,Piece.Visit);
    if (Piece.Holder == Record.Subject.Life)
        return FString::Printf(TEXT("Holding frond #%d since tick %d."),Piece.Frond.Piece,Piece.HeldSince);
    if (Record.Life.Death) return FString::Printf(TEXT("This life ended at tick %d."),Record.Life.Death);
    if (Record.Clipped) return TEXT("Only part of this interval remains. No matching encounter is recorded there.");
    return FString::Printf(TEXT("No matching encounter is recorded from tick %d to %d."),Record.First,Record.Tick);
}

FString FObservationSession::Source() const
{
    const auto& Record = Shown();
    const auto& Piece = Record.Placement;
    if (Record.Subject.Piece)
    {
        const FString Key = FString::Printf(TEXT("Frond #%d   /   Born %d   /   Revision %d"),
            Piece.Frond.Piece,Piece.Frond.Born,Piece.Revision);
        if (Piece.Holder) return Key + TEXT("   /   The hand and frond both record this grip.");
        if (Piece.Maker)
            return Key + FString::Printf(TEXT("   /   Placed %d by #%d"),Piece.Placed,Piece.Maker)
                + (Piece.Visitor ? TEXT("   /   A shade credit on this placement records the visit.") : TEXT(""));
        return Key + TEXT("   /   No confirmed placement in this era.");
    }
    if (!Record.Present) return TEXT("Only the completed tick and its own era can identify the subject.");
    if (Record.Beat.Kind)
    {
        const auto& Beat = Record.Beat;
        FString Detail = FString::Printf(TEXT("Encounter %d   /   %s   /   Tick %d   /   #%d"),
            Record.Ordinal+1,FWildlife::Kind(Beat.Kind),Beat.Tick,Beat.A);
        if (Beat.B) Detail += FString::Printf(TEXT(" and #%d"),Beat.B);
        return Detail + TEXT("   /   Both the event and the life records were checked.");
    }
    if (Piece.Visitor == Record.Subject.Life || Piece.Holder == Record.Subject.Life)
        return FString::Printf(TEXT("Frond #%d   /   Born %d   /   Revision %d   /   %s"),
            Piece.Frond.Piece,Piece.Frond.Born,Piece.Revision,Piece.Visitor == Record.Subject.Life
            ? TEXT("Dated shade credit after placement") : TEXT("Matching hand and frond records"));
    if (Record.Life.Death) return TEXT("The family record supplies the death date. It does not establish a cause.");
    return FString::Printf(TEXT("Checked retained encounters for #%d from tick %d through %d. Older events may have expired."),
        Record.Subject.Life,Record.First,Record.Tick);
}

namespace
{
// The order here is also keyboard focus order and shortcut precedence.
struct FObservationMenu
{
    TArray<FObservationSession::FAction>& Items;
    bool LiveOnly;

    void Add(FKey Key, const FString& Label)
    {
        if (LiveOnly && (Key == EKeys::K || Key == EKeys::F7 || Key == EKeys::A)) return;
        Items.Add(FObservationSession::FAction{Key, Label});
    }

    void AddKeepActions()
    {
        Add(EKeys::K, TEXT("Keep in field guide   K"));
        Add(EKeys::Z, TEXT("Keep for this session   Z"));
    }

    void AddCard(const FLumeClock& Clock, const FObservationSession& Session)
    {
        const auto& Route = Session.Route;
        if (Route.Record.Tick > Route.Oldest) Add(EKeys::J, TEXT("Just now"));
        Add(EKeys::W, TEXT("What happened?"));
        AddKeepActions();
        Add(EKeys::Q, TEXT("What’s here?"));
        if (Clock.Frame.Bodies.Num() > 1)
        {
            Add(EKeys::Left, TEXT("Previous Lume"));
            Add(EKeys::Right, TEXT("Next Lume"));
        }
        if (Session.Book->At(Route.Record, 0)) Add(EKeys::P, TEXT("Kept moments"));
    }

    void AddReplay(const FJustNow& Clip)
    {
        Add(EKeys::SpaceBar, Clip.Playing ? TEXT("Pause") : Clip.Position >= Clip.Last ? TEXT("Replay") : TEXT("Play"));
        Add(EKeys::Left, TEXT("Previous tick"));
        Add(EKeys::Right, TEXT("Next tick"));
        Add(EKeys::R, TEXT("Again"));
        if (Clip.Marker.Kind) Add(EKeys::J, TEXT("Marked event"));
        Add(EKeys::W, TEXT("What happened?"));
        AddKeepActions();
    }

    void AddTimeline()
    {
        Add(EKeys::PageUp, TEXT("10 seconds earlier"));
        Add(EKeys::Left, TEXT("Previous tick"));
        Add(EKeys::Right, TEXT("Next tick"));
        Add(EKeys::PageDown, TEXT("10 seconds later"));
        Add(EKeys::W, TEXT("What happened?"));
        Add(EKeys::Q, TEXT("What’s here?"));
        AddKeepActions();
    }

    void AddKept(const FObservationSession& Session)
    {
        const auto& Route = Session.Route;
        const int32 Index = Route.Page.Index;
        if (Session.Book->At(Route.Record, Index + 1)) Add(EKeys::Left, TEXT("Previous moment"));
        if (Index) Add(EKeys::Right, TEXT("Next moment"));
        if (Session.Shown().Tick >= Route.Oldest) Add(EKeys::T, TEXT("Open this tick"));
    }

    void AddTools(const FLumeClock& Clock, const FRecord& Record)
    {
        const bool LiveLife = Record.Subject.Life && !Record.Life.Death;
        if (LiveLife) Add(EKeys::I, TEXT("Inspect"));
        if (LiveLife && Clock.HasSocialMemory()) Add(EKeys::F10, TEXT("Social memory"));
        Add(EKeys::B, TEXT("Field notes"));
        Add(EKeys::G, TEXT("Journal"));
        Add(EKeys::F12, TEXT("Learn more"));
        if (!Clock.InPast() && (LiveLife || Record.Subject.Piece))
            Add(EKeys::Five, Record.Subject.Piece ? TEXT("Follow frond") : TEXT("Follow now"));
        Add(EKeys::Six, TEXT("Stay here"));
        Add(EKeys::K, TEXT("Keep this place   K"));
    }

    void AddEvidence(const FLumeClock& Clock, const LumeObservation::FRoute& Route)
    {
        const FRecord& Record = Route.Record;
        const auto& Piece = Record.Placement;
        const bool Earlier = Record.Tick > Route.Oldest;
        Add(EKeys::Y, TEXT("Why this caption?"));
        if (Record.Subject.Life) Add(EKeys::F5, TEXT("See family"));
        if (Record.Beat.Kind) Add(EKeys::A, TEXT("See encounter"));
        if (Record.OtherLife()) Add(EKeys::V, TEXT("Meet ") + LumeName(Record.OtherLife(), Record.Seed));
        if (Record.Subject.Piece)
        {
            if (Piece.Holder) Add(EKeys::U, TEXT("Meet the holder"));
            if (Piece.Visitor) Add(EKeys::V, TEXT("Meet the visitor"));
            if (Piece.Maker) Add(EKeys::M, TEXT("See who placed it"));
        }
        else if (Piece.Frond.Piece)
            Add(EKeys::F, FString::Printf(TEXT("See frond #%d"), Piece.Frond.Piece));
        if (Clock.Frame.bWild) Add(EKeys::F7, Piece.Visit ? TEXT("See visit in Places") : TEXT("Places"));
        if (Earlier) Add(EKeys::PageUp, TEXT("Earlier"));
        if (Earlier) Add(EKeys::J, TEXT("Just now"));
        AddKeepActions();
        Add(EKeys::T, TEXT("More tools"));
    }

    void AddSource(const LumeObservation::FRoute& Route)
    {
        const FRecord& Record = Route.Record;
        const auto& Piece = Record.Placement;
        const int32 Tick = LumeObservation::SourceTick(Record);
        if (Tick && Tick >= Route.Oldest && Tick < Record.Tick) Add(EKeys::J, TEXT("See that tick"));
        if (Piece.Placed >= Route.Oldest && Piece.Maker && Piece.Placed != Tick) Add(EKeys::M, TEXT("See placement"));
        Add(EKeys::K, TEXT("Keep in field guide   K"));
    }
};
}

TArray<FObservationSession::FAction> FObservationSession::Actions(const FLumeClock& Clock, const FJustNow& Clip) const
{
    TArray<FAction> Items;
    FObservationMenu Menu{Items, Clock.IsProjection()};
    switch (Route.Page.Panel)
    {
    case EPanel::Card: Menu.AddCard(Clock, *this); break;
    case EPanel::Replay: Menu.AddReplay(Clip); break;
    case EPanel::Timeline: Menu.AddTimeline(); break;
    case EPanel::Kept: Menu.AddKept(*this); break;
    case EPanel::Tools: Menu.AddTools(Clock, Route.Record); break;
    case EPanel::Evidence: Menu.AddEvidence(Clock, Route); break;
    case EPanel::Source: Menu.AddSource(Route); break;
    case EPanel::Choose: break;
    }

    if (!Route.History.empty()) Menu.Add(EKeys::Escape, TEXT("Back"));
    if (Clip.FromPast || Route.Page.Panel == EPanel::Timeline) Menu.Add(EKeys::End, TEXT("Go live"));
    Menu.Add(EKeys::BackSpace, TEXT("Return to my view"));
    return Items;
}
