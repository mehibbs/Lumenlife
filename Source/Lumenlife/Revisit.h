#pragma once

#include "LumeClock.h"
#include "WatchView.h"
#include <vector>

namespace LumeRevisit
{
// One observation at one fixed point. Native centres, including those on
// the boundary, use the same 96-unit circle as the Places history.
struct FCircle
{
    static constexpr double Radius = 96.;
    double X = 0., Y = 0.;

    bool Contains(double PointX, double PointY) const
    {
        const double DX = PointX - X;
        const double DY = PointY - Y;
        return DX * DX + DY * DY <= Radius * Radius;
    }

    int Occupants(const LLPicture& Picture) const
    {
        int Count = 0;
        for (int I = 0; I < Picture.count; ++I)
            if (Contains(Picture.actors[I].x, Picture.actors[I].y))
                ++Count;
        return Count;
    }
};

struct FPiece
{
    int Slot = 0, Born = 0, Revision = 0, Placed = 0, Maker = 0, Holder = 0;
    float X = 0.f, Y = 0.f, Angle = 0.f, Wear = 0.f;
    std::array<std::pair<int, int>, MAT_LINKS> Links{};

    bool Read(const LLMaterials& Materials, int Id, int Tick)
    {
        const auto& Piece = Materials.pieces[Id - 1];
        if (Piece.born > Tick || Piece.placed > Tick)
            return false;
        *this = {Id, Piece.born, Piece.revision, Piece.placed, Piece.maker, Piece.owner,
            Piece.x, Piece.y, Piece.angle, Piece.wear};
        int Count = 0;
        for (int Peer : Piece.links)
        {
            if (!Peer)
                continue;
            if (Peer < 1 || Peer > Materials.count || Peer == Slot)
                return false;
            const auto& Other = Materials.pieces[Peer - 1];
            if (Other.born > Tick || std::count(Other.links, Other.links + MAT_LINKS, Id) != 1)
                return false;
            Links[Count++] = {Peer, Other.born};
        }
        std::sort(Links.begin(), Links.end());
        return true;
    }
};

inline LumeWatch::FRun RunOf(const FLumeClock& Clock)
{
    const auto Id = Clock.Ledger.RunId();
    return {Id.A, Id.B, Id.C, Id.D};
}

struct FObservation
{
    LumeWatch::FPlace Place;
    uint32 Seed = 0, Rules = 0;
    int Tick = 0, Occupants = 0;
    double Cursor = 0.;
    FCircle Area;
    std::vector<FPiece> Pieces;

    bool SameRun(const FLumeClock& Clock) const
    {
        return Place.Run == RunOf(Clock) && Seed == Clock.Frame.Seed && Rules == Clock.Frame.Rules;
    }

    bool Visible(const FLumeClock& Clock) const
    {
        return SameRun(Clock) && Clock.Cursor() >= Cursor && Clock.Frame.Tick >= Tick;
    }

    bool Read(const FLumeClock& Clock, LumeWatch::FPlace Point)
    {
        // Frame interpolates the neighbouring poses. All evidence instead
        // comes from the completed native picture at the player's cutoff.
        const auto& Picture = Clock.Sample();
        const auto& Materials = Picture.materials;
        if (!Point.Centre.InSea() || Point.Run != RunOf(Clock) || Point.Era != Picture.epoch
            || Picture.seed != Clock.Frame.Seed || Picture.tick != Clock.Frame.Tick
            || Picture.tick != FMath::FloorToInt(Clock.Cursor()) || Picture.tick != Clock.Record().tick
            || Picture.epoch != Clock.Record().epoch || Materials.count < 0 || Materials.count > MAT_MAX)
            return false;
        Place = Point;
        Seed = Picture.seed;
        Rules = Clock.Frame.Rules;
        Tick = Picture.tick;
        Cursor = Clock.Cursor();
        Area = {Point.Centre.X / 10., Point.Centre.Y / 10.};
        Occupants = Area.Occupants(Picture);
        Pieces.clear();
        for (int I = 0; I < Materials.count; ++I)
        {
            const auto& Piece = Materials.pieces[I];
            if (!Area.Contains(Piece.x, Piece.y))
                continue;
            FPiece Entry;
            if (!Entry.Read(Materials, I + 1, Tick))
                return false;
            Pieces.push_back(Entry);
        }
        return true;
    }
};

// Keep only the current contiguous empty span. A skipped tick, a reseeding
// or an occupied sample breaks the evidence. Rewind cannot read a later span.
struct FVacancy
{
    int Since = -1, Through = -1, Era = 0;

    void Observe(const FCircle& Area, const LLPicture& Picture)
    {
        if (Picture.tick <= Through)
            return;
        if (Picture.tick != Through + 1 || Era != Picture.epoch)
            Since = -1;
        Through = Picture.tick;
        Era = Picture.epoch;
        if (Area.Occupants(Picture))
            Since = -1;
        else if (Since < 0)
            Since = Through;
    }

    int EmptySince(int Tick) const
    {
        return Tick == Through && Since < Through ? Since : -1;
    }
};

enum class EChange { Changed, Outside, Replaced, Absent, Added };

struct FChange
{
    EChange Kind;
    FPiece Before, After;
    bool Placement() const
    {
        return Before.Revision != After.Revision || Before.Placed != After.Placed || Before.Maker != After.Maker;
    }
    bool Moved() const { return Before.X != After.X || Before.Y != After.Y; }
    bool Changed() const
    {
        return Placement() || Moved() || Before.Links != After.Links || Before.Holder != After.Holder
            || Before.Angle != After.Angle || Before.Wear != After.Wear;
    }
};

struct FComparison
{
    FObservation Now;
    std::vector<FChange> Differences;
    bool NewEra = false;

    bool Compare(const FObservation& Then, const FLumeClock& Clock)
    {
        if (!Then.Visible(Clock))
            return false;
        auto Point = Then.Place;
        Point.Era = Clock.Frame.Epoch;
        if (!Now.Read(Clock, Point))
            return false;
        Differences.clear();
        NewEra = Point.Era != Then.Place.Era;
        if (NewEra)
            return true;
        const auto& Materials = Clock.Sample().materials;
        std::array<bool, MAT_MAX + 1> Seen{};
        for (const auto& Old : Then.Pieces)
        {
            Seen[Old.Slot] = true;
            FChange Row{EChange::Changed, Old, {}};
            if (Old.Slot > Materials.count)
                Row.Kind = EChange::Absent;
            else if (!Row.After.Read(Materials, Old.Slot, Now.Tick))
                return false;
            else if (Old.Born != Row.After.Born)
                Row.Kind = EChange::Replaced;
            else if (!Now.Area.Contains(Row.After.X, Row.After.Y))
                Row.Kind = EChange::Outside;
            else if (!Row.Changed())
                continue;
            Differences.push_back(Row);
        }
        for (const auto& Piece : Now.Pieces)
            if (!Seen[Piece.Slot])
                Differences.push_back({EChange::Added, {}, Piece});
        // Put placement and membership differences ahead of gradual wear.
        std::stable_sort(Differences.begin(), Differences.end(), [](const FChange& A, const FChange& B)
        {
            return (A.Kind != EChange::Changed || A.Placement()) && B.Kind == EChange::Changed && !B.Placement();
        });
        return true;
    }
};
}
