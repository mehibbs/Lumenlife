#pragma once

#include "Observation.h"
#include <vector>

namespace LumeObservation
{
enum class EPanel { Card, Evidence, Source, Tools, Choose, Timeline, Replay, Kept };

struct FPage
{
    EPanel Panel = EPanel::Card;
    FSubject Subject;
    int32 Focused = 0;
    int32 Index = 0;
};

struct FStep
{
    FPage Page;
    FJustNow Clip;
    int32 Focus = 0;
};

struct FRoute
{
    FPage Page;
    FRecord Record;
    std::vector<FStep> History;
    int32 Oldest = 0;

    bool Refresh(FLumeClock& Clock,FJustNow& Clip)
    {
        if (!Read(Clock,Clip,Page.Subject,Record)) return false;
        Clock.Frame.Focus = Record.Subject.Life && !Record.Life.Death ? Record.Subject.Life : 0;
        Clip.Selected = Page.Subject.Life;
        if (!Clip.Replay) Clip.Marker = Record.Beat;
        return true;
    }

    bool Begin(FLumeClock& Clock,FJustNow& Clip,FSubject Subject)
    {
        Oldest = FirstTick(Clock);
        Clip.First = FMath::Max(Oldest,Clip.First);
        Clip.HasEarlier = Oldest < Clip.First;
        Page.Subject = Subject;
        return Refresh(Clock,Clip);
    }

    void Push(EPanel Panel,const FLumeClock& Clock,FJustNow& Clip)
    {
        // Pause the caller, even if the player opened evidence during motion.
        Clip.Playing = false;
        History.push_back({Page,Clip,Clock.Frame.Focus});
        Page.Panel = Panel;
        Page.Focused = 0;
        Page.Index = 0;
    }

    bool Replay(FLumeClock& Clock,FJustNow& Clip)
    {
        if (!Clip.Current(Clock) || Clock.Frame.Tick <= Oldest) return false;
        Push(EPanel::Replay,Clock,Clip);
        Clip.Last = Clock.Frame.Tick;
        Clip.First = FMath::Max(Oldest,Clip.Last-FJustNow::Duration);
        Clip.Marker = Record.Beat;
        return Clip.Start(Clock) && Refresh(Clock,Clip);
    }

    bool Timeline(FLumeClock& Clock,FJustNow& Clip,int32 Tick)
    {
        if (!Clip.Current(Clock) || Tick < Oldest || Tick > Clock.Frame.Tick) return false;
        Push(EPanel::Timeline,Clock,Clip);
        Clip.Last = Clock.Frame.Tick;
        Clip.First = Oldest;
        Clip.Replay = true;
        Clip.Marker = {};
        return Clip.PauseAt(Clock,Tick) && Refresh(Clock,Clip);
    }

    bool Back(FLumeClock& Clock,FJustNow& Clip)
    {
        if (History.empty() || !Clip.Current(Clock)) return false;
        const FStep Step = History.back();
        if (Step.Clip.Run != Clip.Run || Step.Clip.Position < Oldest || Step.Clip.Position > Clip.Origin)
            return false;
        if (Step.Clip.Position != Clip.Position)
        {
            Clock.Seek(Step.Clip.Position);
            Clock.Render();
        }
        Page = Step.Page;
        Clip = Step.Clip;
        History.pop_back();
        if (!Refresh(Clock,Clip)) return false;
        Clock.Frame.Focus = Step.Focus;
        return true;
    }
};

// Persistence can consume this value without keeping a clock or widget alive.
// The run token here is deliberately session-local, never a durable save ID.
template<class View>
struct TBook
{
    struct FEntry
    {
        FRecord Record;
        double Cursor;
        View Camera;
    };
    std::vector<FEntry> Entries;

    void Bind(FGuid Run)
    {
        if (!Entries.empty() && Entries.front().Record.Run != Run) Entries.clear();
    }

    bool Keep(const FRecord& Record,double Cursor,const View& Camera)
    {
        Bind(Record.Run);
        for (const auto& Entry : Entries)
            if (Entry.Record.SameMoment(Record) && Entry.Cursor == Cursor) return false;
        Entries.push_back({Record,Cursor,Camera});
        return true;
    }

    const FEntry* At(const FRecord& Through,int32 Index) const
    {
        for (auto It = Entries.rbegin(); It != Entries.rend(); ++It)
        {
            const auto& Saved = It->Record;
            if (Saved.Run == Through.Run && Saved.Era == Through.Era && Saved.Tick <= Through.Tick
                && Saved.Seed == Through.Seed && Saved.Rules == Through.Rules && Index-- == 0)
                return &*It;
        }
        return nullptr;
    }
};
}
