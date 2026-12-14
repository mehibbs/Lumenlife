#pragma once

#include "JustNow.h"

// Value-only records from the completed sample. The renderer can already be
// interpolating towards a different owner, pose or position.
namespace LumeObservation
{
struct FSubject
{
    int32 Life = 0;
    int32 Piece = 0;
    int32 Born = 0;

    bool Same(const FSubject& Other) const
    {
        return Life == Other.Life && Piece == Other.Piece && Born == Other.Born;
    }
};

struct FPlacement
{
    FSubject Frond;
    int32 Revision = 0, Placed = 0, Maker = 0;
    int32 Holder = 0, HeldSince = 0;
    int32 Visitor = 0, Visit = 0;
    float X = 0, Y = 0; // native units
};

struct FRecord
{
    FGuid Run;
    uint32 Seed = 0, Rules = 0;
    int32 Era = 0, Tick = 0, First = 0;
    bool Past = false, Present = false, Clipped = false;
    FSubject Subject;
    FLifeRow Life;
    FLumeBeat Beat;
    int32 Ordinal = INDEX_NONE;
    FPlacement Placement;

    bool SameMoment(const FRecord& Other) const
    {
        return Run == Other.Run && Era == Other.Era && Tick == Other.Tick && Subject.Same(Other.Subject);
    }

    int32 OtherLife() const
    {
        return Beat.A == Subject.Life ? Beat.B : Beat.A;
    }
};

inline bool LifeAt(const FLumeClock& Clock,int32 Id,int32 Tick,FLifeRow& Life)
{
    return Tick >= 0 && Tick <= Clock.Frame.Tick && Clock.Ledger.ReadOne(Id,Tick,Life)
        && Life.Id == Id && Life.Era == Clock.Frame.Epoch;
}

inline FSubject Animal(const FLumeClock& Clock,int32 Id)
{
    FLifeRow Life;
    if (!LifeAt(Clock,Id,Clock.Frame.Tick,Life)) return {};
    return {Id,0,Life.Birth};
}

// Eras are contiguous in the ledger. Find the first founder of this era
// without projecting the whole population or exposing the next admission.
inline int32 FirstTick(const FLumeClock& Clock)
{
    if (Clock.Frame.Epoch == 1) return Clock.Oldest();
    int32 Low = 1;
    int32 High = Clock.Ledger.Num();
    int32 First = Clock.Frame.Tick;
    while (Low <= High)
    {
        const int32 Mid = Low + (High - Low) / 2;
        FLifeRow Row;
        if (!Clock.Ledger.ReadOne(Mid,Clock.Frame.Tick,Row) || Row.Era >= Clock.Frame.Epoch)
        {
            if (Row.Era == Clock.Frame.Epoch) First = Row.Entered;
            High = Mid - 1;
        }
        else Low = Mid + 1;
    }
    return FMath::Max(Clock.Oldest(),First);
}

inline bool ValidEvent(const FLumeClock& Clock,const FLumeBeat& Beat)
{
    FLifeRow Actor;
    if (Beat.Kind < LL_FEED || Beat.Kind > LL_PURSUIT || !LifeAt(Clock,Beat.A,Beat.Tick,Actor))
        return false;
    if (Beat.Kind == LL_BUD && (Actor.Entered != Beat.Tick || Actor.Parent != Beat.B)) return false;
    if (Beat.Kind == LL_LOSS && Actor.Death != Beat.Tick) return false;
    if (!Beat.B) return Beat.Kind == LL_FEED || Beat.Kind == LL_LOSS;
    FLifeRow Other;
    // Loss, scavenging and simultaneous actions can legitimately involve
    // someone who is no longer in the rendered population.
    return LifeAt(Clock,Beat.B,Beat.Tick,Other);
}

inline FPlacement MaterialAt(const FLumeClock& Clock,FSubject Key)
{
    const auto& Sample = Clock.Sample();
    const auto& Materials = Sample.materials;
    if (Key.Piece < 1 || Key.Piece > Materials.count || Key.Born > Sample.tick) return {};
    const auto& Piece = Materials.pieces[Key.Piece - 1];
    if (Piece.born != Key.Born) return {};
    FPlacement Result;
    Result.Frond = Key;
    Result.X = Piece.x;
    Result.Y = Piece.y;
    Result.Revision = Piece.revision;
    FLifeRow Life;
    if (Piece.owner && Piece.grabTick >= Piece.born && Piece.grabTick <= Sample.tick
        && LifeAt(Clock,Piece.owner,Sample.tick,Life) && !Life.Death && Life.Entered <= Piece.grabTick)
    {
        for (int32 Index = 0; Index < Sample.count; ++Index)
        {
            const auto& Actor = Sample.actors[Index];
            if (Actor.id != Piece.owner || Actor.birthTick != Life.Birth || Actor.holding != Key.Piece) continue;
            Result.Holder = Actor.id;
            Result.HeldSince = Piece.grabTick;
            break;
        }
    }
    if (Piece.revision <= 0 || Piece.placed <= 0 || Piece.placed < Piece.born
        || !LifeAt(Clock,Piece.maker,Piece.placed,Life) || (Life.Death && Life.Death < Piece.placed))
        return Result;
    Result.Maker = Piece.maker;
    Result.Placed = Piece.placed;
    // useTick and user can outlive a placement. A dated foreign credit
    // after this placement is reset on every move, unlike the lifetime count.
    if (Piece.foreignTick > Piece.placed && Piece.foreignUser != Piece.maker
        && LifeAt(Clock,Piece.foreignUser,Piece.foreignTick,Life)
        && (!Life.Death || Life.Death == Piece.foreignTick))
    {
        Result.Visitor = Piece.foreignUser;
        Result.Visit = Piece.foreignTick;
    }
    return Result;
}

inline FPlacement RelatedFrond(const FLumeClock& Clock,int32 Id)
{
    const auto& Materials = Clock.Sample().materials;
    FPlacement Best;
    int32 Latest = -1;
    for (int32 Index = 0; Index < Materials.count; ++Index)
    {
        const auto& Piece = Materials.pieces[Index];
        if (Piece.owner != Id && Piece.maker != Id && Piece.foreignUser != Id) continue;
        const auto Match = MaterialAt(Clock,{0,Index+1,Piece.born});
        // A visitor can be carrying a different frond. Prefer the newest
        // dated link, with a qualified visit winning a tie.
        int32 Date = Match.Maker == Id ? Match.Placed : -1;
        if (Match.Holder == Id) Date = FMath::Max(Date,Match.HeldSince);
        if (Match.Visitor == Id) Date = FMath::Max(Date,Match.Visit);
        if (Date > Latest || (Date == Latest && Match.Visitor == Id && Match.Visit == Date))
        {
            Latest = Date;
            Best = Match;
        }
    }
    return Best;
}

inline bool Read(const FLumeClock& Clock,const FJustNow& Clip,FSubject Subject,FRecord& Out)
{
    Out = {};
    const auto& Frame = Clock.Frame;
    if (!Clip.Current(Clock) || !Clock.Ledger.Complete() || Clock.Record().tick != Frame.Tick
        || Clock.Record().epoch != Clip.Era || Frame.Epoch != Clip.Era || Frame.Tick > Clip.Last
        || Frame.Tick > FMath::FloorToInt(Clip.Origin) || Clock.Sample().tick != Frame.Tick
        || Clock.Sample().epoch != Frame.Epoch || (Subject.Life && Subject.Piece))
        return false;
    Out.Run = Clip.Run;
    Out.Seed = Clip.Seed;
    Out.Rules = Clip.Rules;
    Out.Tick = Frame.Tick;
    Out.Era = Frame.Epoch;
    Out.First = FMath::Max(FirstTick(Clock),Frame.Tick-FJustNow::Duration);
    Out.Past = Clock.InPast();
    if (Subject.Piece)
    {
        Out.Placement = MaterialAt(Clock,Subject);
        Out.Present = Out.Placement.Frond.Piece != 0;
        if (Out.Present) Out.Subject = Subject;
        return true;
    }
    if (!Subject.Life || !LifeAt(Clock,Subject.Life,Frame.Tick,Out.Life) || Out.Life.Birth != Subject.Born)
    {
        Out.Life = {};
        return true;
    }
    Out.Subject = Subject;
    Out.Present = true;
    Out.First = FMath::Max(Out.First,Out.Life.Entered);
    Out.Placement = RelatedFrond(Clock,Subject.Life);
    Out.Clipped = Frame.Beats.Num() == LL_BEATS && Frame.Beats[0].Tick >= Out.First;
    for (int32 Index = Frame.Beats.Num()-1; Index >= 0; --Index)
    {
        const auto& Beat = Frame.Beats[Index];
        if (Beat.Tick < Out.First) break;
        if (Beat.Tick > Frame.Tick || (Beat.A != Subject.Life && Beat.B != Subject.Life)) continue;
        if (!ValidEvent(Clock,Beat)) continue;
        Out.Beat = Beat;
        Out.Ordinal = Index;
        break;
    }
    return true;
}
}
