#pragma once

#include "DeepTime.h"
#include "LumeClock.h"

// One completed engine observation. The pipe worker only fills these buffers.
// All native queries, projection and ledger updates stay on the game thread.
struct FEngineObservation
{
    DeepTime::Packet Header;
    TArray<uint8> Context;
    TArray<DeepTime::Life> Lives;
    int32 From = 0;

    bool MatchesLayout(int32 Bytes, uint32 ContextSize) const
    {
        const LLHistory& History = Header.History;
        if (Header.Schema != DeepTime::Version || Header.ContextBytes != ContextSize ||
            Header.Start < 0 || History.tick != Header.Start || History.total < 0 ||
            History.count < 0 || History.count > LL_LIVES_SLOTS || History.serial < History.count ||
            History.deaths != History.serial - History.count || Header.Watch.count != History.count ||
            Header.Watch.serial != History.serial || From < 0 || From > History.serial)
            return false;
        const int64 TailBytes = int64(History.serial - From) * int64(sizeof(DeepTime::Life));
        return int64(Bytes) == int64(sizeof(Header)) + ContextSize + TailBytes;
    }

    // New lives arrive as a suffix. Older rows can change only on death.
    // If the event ring wrapped while the view was away, obtain a full ledger
    // before displaying the picture instead of guessing missing death dates.
    bool NeedsFullLedger(const FLumeClock& Clock) const
    {
        if (!From) return false;
        const LLHistory& Before = Clock.Record();
        const LLHistory& After = Header.History;
        if (After.deaths == Before.deaths) return false;
        if (After.total - Before.total > LL_HISTORY_CAP) return true;
        int32 Recorded = 0;
        for (int32 Index = Before.total; Index < After.total; ++Index)
            if (After.events[Index % LL_HISTORY_CAP].type == LL_DIED) ++Recorded;
        return Recorded != After.deaths - Before.deaths;
    }

    bool Apply(FLumeClock& Clock, bool Smooth)
    {
        const auto& History = Header.History;
        auto& Ledger = Clock.Ledger;
        const bool First = !Clock.Now;
        if (From && (First || From != Ledger.Num())) return false;
        if (!First && (!Clock.bStudy || Header.Seed != Clock.Frame.Seed ||
            Header.Start < Clock.Frame.Tick || History.serial < Ledger.Num() ||
            History.deaths < Clock.Record().deaths || History.total < Clock.Record().total))
            return false;
        if (Context.Num() != int32(ll_size()) || Lives.Num() != History.serial - From) return false;
        if (!First && Clock.Frame.Tick == Header.Start) return true;
        if (ll_tick(Context.GetData()) != Header.Start || ll_rules(Context.GetData()) != LL_RULE_WILD ||
            !ll_valid(Context.GetData()))
            return false;

        if (!Clock.Next) Clock.Next = MakeUnique<LLPicture>();
        LLPicture& Picture = *Clock.Next;
        ll_view(Context.GetData(), &Picture);
        if (Picture.seed != Header.Seed || Picture.count != History.count ||
            Picture.tick != Header.Start || Picture.epoch != History.epoch ||
            Picture.deaths != History.deaths || Picture.births != History.births)
            return false;

        if (!From) Ledger.Rows.Empty();
        int32 Deaths = From ? Clock.Record().deaths : 0;
        if (From && Deaths != History.deaths)
        {
            for (int32 Index = Clock.Record().total; Index < History.total; ++Index)
            {
                const LLMemory& Event = History.events[Index % LL_HISTORY_CAP];
                if (Event.type != LL_DIED || Event.a > From) continue;
                if (Event.a < 1 || Event.tick <= Clock.Frame.Tick || Event.tick > Header.Start ||
                    Ledger.Rows[Event.a - 1].Death)
                    return false;
                Ledger.Rows[Event.a - 1].Death = Event.tick;
                ++Deaths;
            }
        }
        for (const auto& Life : Lives)
        {
            const int32 Id = Ledger.Num() + 1;
            if (Life.Parent < 0 || Life.Parent >= Id || Life.Root < 1 || Life.Root > Id ||
                Life.Entered < 0 || Life.Entered > Header.Start || Life.Birth > Life.Entered ||
                (Life.Death && (Life.Death <= Life.Entered || Life.Death > Header.Start)))
                return false;
            FLifeRow Row;
            Row.Id = Id;
            Row.Parent = Life.Parent;
            Row.Root = Life.Root;
            Row.Era = Life.Era;
            Row.Gen = Life.Gen;
            Row.Entered = Life.Entered;
            Row.Birth = Life.Birth;
            Row.Death = Life.Death;
            Row.Clan = Life.Clan;
            Row.Pairs = Life.Pairs;
            Row.Hue = Life.Hue;
            FMemory::Memcpy(Row.Gene, Life.Gene, sizeof Row.Gene);
            FMemory::Memcpy(Row.Wild, Life.Wild, sizeof Row.Wild);
            Row.bHasBody = Life.Reach >= .03f && Life.Reach <= .97f &&
                           Life.Power >= .03f && Life.Power <= .97f;
            if (Row.bHasBody)
            {
                Row.Reach = Life.Reach;
                Row.Power = Life.Power;
            }
            Ledger.Rows.AddElement(Row);
            if (Row.Death) ++Deaths;
        }
        if (Ledger.Num() != History.serial || Deaths != History.deaths) return false;
        for (int32 Index = 0; Index < History.count; ++Index)
        {
            const int32 Id = Picture.actors[Index].id;
            if (Id < 1 || Id > History.serial || Id != History.people[Index].id ||
                Id != Header.Watch.ids[Index] || Ledger.Rows[Id - 1].Death)
                return false;
        }

        if (First)
        {
            Clock.bStudy = true;
            Clock.LiveNotes = MakeUnique<LLHistory>();
            Clock.Frame.Rules = LL_RULE_WILD;
            Clock.Frame.bWild = true;
            Clock.Frame.Seed = Header.Seed;
            Clock.Frame.Height.SetNumUninitialized(181 * 118);
            ll_map(Context.GetData(), Clock.Frame.Height.GetData());
            Ledger.Run = FGuid::NewGuid();
            Ledger.bComplete = true;
        }
        Ledger.Watch = Header.Watch;
        *Clock.LiveNotes = History;
        Clock.Active = MoveTemp(Context);
        Clock.At = Header.Start;
        auto Prior = MoveTemp(Clock.Now);
        Clock.Now = MoveTemp(Clock.Next);
        Clock.Next = MoveTemp(Prior);
        Blend(Clock, Smooth ? 1.f : 0.f);
        return true;
    }

    static void Blend(FLumeClock& Clock, float PreviousWeight)
    {
        const LLPicture* Previous = Clock.Next.Get();
        if (Previous && Previous->tick == Clock.Now->tick - 1)
            Clock.RenderPicture(nullptr, true, Previous, PreviousWeight);
        else
            Clock.RenderPicture(nullptr, true);
    }
};
