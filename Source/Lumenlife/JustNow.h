#pragma once

#include "LumeClock.h"

// This is a short view into the existing rewind ring. Seek reads a copy
// before Present(). Never request another live tick, even on a long frame.
struct FJustNow
{
    static constexpr int32 TicksPerSecond = 16;
    static constexpr int32 Duration = 6 * TicksPerSecond;

    FGuid Run;
    uint32 Seed = 0, Rules = 0;
    int32 First = 0, Last = 0, Present = 0, Era = 0;
    int32 OriginalFocus = 0, Selected = 0;
    double Origin = 0., Position = 0.;
    bool FromPast = false, HasEarlier = false, Replay = false, Playing = false;
    FLumeBeat Marker;

    bool Open(const FLumeClock& Clock)
    {
        if (Clock.Review || !Clock.Ledger.Complete() || Clock.Frame.Tick != Clock.Record().tick)
            return false;
        Run = Clock.Ledger.RunId();
        Seed = Clock.Frame.Seed;
        Rules = Clock.Frame.Rules;
        Era = Clock.Frame.Epoch;
        Origin = Clock.Cursor();
        Position = Origin;
        Last = Clock.Frame.Tick;
        First = FMath::Max(Clock.Oldest(), Last - Duration);
        HasEarlier = Clock.Oldest() < First;
        Present = Clock.Present();
        FromPast = Clock.InPast();
        OriginalFocus = Clock.Frame.Focus;
        Replay = false;
        Playing = false;
        if (First > Last || Last > Present || Last != FMath::FloorToInt(Origin))
            return false;
        Select(Clock, OriginalFocus);
        return true;
    }

    bool Current(const FLumeClock& Clock) const
    {
        return Run == Clock.Ledger.RunId() && Clock.Frame.Seed == Seed && Clock.Frame.Rules == Rules
            && Clock.Present() == Present && Clock.Oldest() <= First && Clock.Cursor() == Position
            && Clock.Frame.Tick == FMath::FloorToInt(Position) && !Clock.Review;
    }

    // Choose only on the entry frame, where the recorded events are already
    // known. An unrelated event is never a substitute for a quiet interval.
    void Select(const FLumeClock& Clock, int32 Id)
    {
        if (Replay || !Current(Clock))
            return;
        Marker = {};
        const auto* Body = Clock.Frame.Get(Id);
        Selected = Body ? Id : 0;
        FLifeRow Life;
        if (!Body || !Clock.Ledger.ReadOne(Id, Last, Life) || Life.Death
            || Life.Birth != Body->Birth || Life.Era != Era)
            return;
        for (const auto& Beat : Clock.Frame.Beats)
        {
            if (Beat.Tick < First || Beat.Tick < Life.Entered || Beat.Tick > Last || Beat.Tick < Marker.Tick)
                continue;
            if (Beat.Kind >= LL_FEED && Beat.Kind <= LL_PURSUIT && (Beat.A == Id || Beat.B == Id))
                Marker = Beat;
        }
    }

    bool Start(FLumeClock& Clock)
    {
        if (First >= Last || !Read(Clock, First))
            return false;
        Replay = true;
        Playing = true;
        return true;
    }

    bool PauseAt(FLumeClock& Clock, double Tick)
    {
        Playing = false;
        return Replay && Read(Clock, FMath::Clamp(Tick, double(First), double(Last)));
    }

    bool Advance(FLumeClock& Clock, double Seconds)
    {
        if (!Replay || !Playing || Seconds <= 0.)
            return Current(Clock);
        const double Target = FMath::Min(double(Last), Position + Seconds * TicksPerSecond);
        if (Target == Last)
            Playing = false;
        return Read(Clock, Target);
    }

    bool Back(FLumeClock& Clock)
    {
        Playing = false;
        Replay = false;
        // The original fractional frame can be between Last and Last + 1.
        if (!Current(Clock))
            return false;
        if (Position != Origin)
        {
            Clock.Seek(Origin);
            Clock.Render();
            Position = Origin;
        }
        Clock.Frame.Focus = OriginalFocus;
        return Current(Clock) && Clock.InPast() == FromPast && Clock.Frame.Epoch == Era;
    }

private:
    bool Read(FLumeClock& Clock, double Tick)
    {
        if (!Current(Clock) || !(Tick >= First && Tick <= Last))
            return false;
        Clock.Seek(Tick);
        Clock.Render();
        Position = Tick;
        const auto& Frame = Clock.Frame;
        Clock.Frame.Focus = Frame.Epoch == Era && Frame.Get(Selected) ? Selected : 0;
        return Current(Clock) && Frame.Tick == Clock.Record().tick && Frame.Epoch == Clock.Record().epoch;
    }
};
