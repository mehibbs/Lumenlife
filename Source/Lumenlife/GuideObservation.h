#pragma once

#include "GuideShelf.h"
#include "ObservationRoute.h"

namespace LumeGuide
{
// Frame.Beats and Sample().beats share their order. Check the exact slot
// before passing it to the guide, even when two events have the same date.
inline bool MatchesEncounter(const FLumeClock& Clock, const LumeObservation::FRecord& Record)
{
    const auto& Sample = Clock.Sample();
    const int Index = Record.Ordinal;
    if (Index < 0 || Index >= Sample.numBeats || Index >= LL_BEATS)
        return false;
    const auto& Source = Sample.beats[Index];
    const auto& Beat = Record.Beat;
    return Source.tick == Beat.Tick && Source.kind == Beat.Kind && Source.a == Beat.A
        && Source.b == Beat.B && Source.value == Beat.Value;
}

// A nested card can select a different life or frond without changing
// the underlying camera. Only the fixed place comes from that camera.
struct FObservationTargets
{
    FSubject Selected;
    int Life = 0;
    int Piece = 0;
    int Event = -1;

    bool Read(const FLumeClock& Clock, const FJustNow& Clip, const LumeObservation::FRoute& Route,
              const LumeWatch::FView& View)
    {
        using LumeObservation::EPanel;
        const auto& Page = Route.Page;
        const auto& Shown = Route.Record;
        LumeObservation::FRecord Current;
        if (Page.Panel == EPanel::Kept || !LumeObservation::Read(Clock, Clip, Page.Subject, Current)
            || !Current.SameMoment(Shown) || Current.Seed != Shown.Seed || Current.Rules != Shown.Rules
            || Current.Present != Shown.Present || !Current.Placement.Frond.Same(Shown.Placement.Frond)
            || Current.Placement.Revision != Shown.Placement.Revision || Current.Ordinal != Shown.Ordinal)
            return false;
        if (Current.Ordinal >= 0 && !MatchesEncounter(Clock, Shown))
            return false;
        if (!Current.Present && (Page.Subject.Life || Page.Subject.Piece) && Page.Panel != EPanel::Tools)
            return false;

        Life = Current.Subject.Life;
        Piece = Current.Placement.Frond.Piece;
        Event = Current.Ordinal;
        if (Page.Panel == EPanel::Tools)
            Selected = GuidePlace(View);
        else if (Event >= 0 && (Page.Panel == EPanel::Evidence || Page.Panel == EPanel::Source))
            Selected = {ESubject::Event, Event};
        else if (Life)
            Selected = {ESubject::Life, Life};
        else if (Piece)
            Selected = {ESubject::Piece, Piece};
        else
            Selected = GuidePlace(View);
        return true;
    }

    void Apply(FShelf& Shelf) const
    {
        Shelf.Subject = Selected;
        Shelf.Life = Life;
        Shelf.Piece = Piece;
        Shelf.Event = Event;
    }
};
}
