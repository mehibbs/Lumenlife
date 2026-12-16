#include "GuideFilm.h"
#include "FieldGuideStorage.h"
#include "LumenCore.h"
#include <charconv>

namespace LumeGuide
{
namespace
{
using std::to_string;

std::string CursorText(double Cursor)
{
    char Buffer[48];
    const auto Number = std::to_chars(Buffer, Buffer + sizeof Buffer, Cursor, std::chars_format::fixed);
    return std::string(Buffer, Number.ptr);
}

std::string LifeText(const FLife& Life)
{
    // Founders enter with an initial age. Their birth predates the record.
    if (!Life.Parent)
        return "#" + to_string(Life.Id) + " (founder, entered at tick " + to_string(Life.Entered) + ")";
    return "#" + to_string(Life.Id) + " (born " + to_string(Life.Birth) + ", entered "
        + to_string(Life.Entered) + ")";
}

std::string Encounter(const FEntry& Entry)
{
    const auto Actor = LifeText(Entry.Actor);
    const auto Other = Entry.Other.Id ? LifeText(Entry.Other) : "an unidentified Lume";
    switch (Entry.Beat)
    {
    case LL_FEED: return Actor + " ate a food light";
    case LL_SHARE: return Actor + " shared a pearl with " + Other;
    case LL_GIVE: return Actor + " gave energy to " + Other;
    case LL_TAKE: return Actor + " took energy from " + Other;
    case LL_BUD: return Actor + " was born to " + Other;
    case LL_LOSS: return Actor + " died";
    case LL_SCAVENGE: return Actor + " fed on remains";
    case LL_PURSUIT: return Actor + " pursued " + Other;
    default: return "Encounter involving " + Actor;
    }
}

std::string Describe(const FEntry& Entry)
{
    const auto& Key = Entry.Subject;
    switch (Key.Kind)
    {
    case ESubject::Event:
        return Encounter(Entry);
    case ESubject::Life:
        return "Lume " + LifeText(Entry.Actor)
            + (Entry.Actor.Death ? " · Died at tick " + to_string(Entry.Actor.Death) : "");
    case ESubject::Place:
        return "Place " + Storage::Hex(Key.Place) + " · Lumes within 96 units: " + to_string(Entry.Occupants);
    case ESubject::Piece:
    {
        auto Line = "Frond #" + to_string(Key.Key) + " (born " + to_string(Entry.Born) + ")";
        if (Entry.Revision)
            Line += " · Placement " + to_string(Entry.Revision) + " by " + LifeText(Entry.Mover)
                + " at tick " + to_string(Entry.Placed);
        if (Entry.Actor.Id)
            Line += " · Held by " + LifeText(Entry.Actor);
        if (Entry.Other.Id)
            Line += " · Used by " + LifeText(Entry.Other);
        return Line;
    }
    }
    return {};
}
}

EResult FFilm::ReadFrame(int Index, FFilmFrame& Out, bool FromPage) const
{
    Out = {};
    const auto& Sequence = FromPage ? PageOrder : Cut;
    if (Index < 0 || Index >= int(Sequence.size()))
        return EResult::Invalid;
    const auto Check = CheckSource();
    if (Check != EResult::Ok)
        return Check;
    const auto& Shot = Sequence[Index];
    const auto& Entry = *Source.Find(Shot.Entry);
    const auto& World = Source.World;
    Out.Source = World.Origin == EOrigin::Example ? "Recorded example" : "Personal world";
    Out.Source += " · " + Storage::Hex(World.Lineage) + " · Era " + to_string(World.Era);
    if (Recipe)
        Out.Source += " · Seed " + to_string(World.Seed) + " · Rule " + to_string(World.Rules);
    if (Entry.Method == EMethod::Replay)
        Out.Source += " · Replay";
    else if (Entry.Method == EMethod::Live)
        Out.Source += " · Observed";
    else
        return EResult::Incompatible;

    Out.Date = "Tick " + to_string(Entry.Tick);
    if (Index > 0)
    {
        const int Jump = Entry.Tick - Source.Find(Sequence[Index - 1].Entry)->Tick;
        if (Jump > 1)
            Out.Date += " · Gap of " + to_string(Jump - 1) + " intervening ticks";
        else if (!Jump)
            Out.Date += " · Same tick";
    }
    if (Entry.HasGap())
        Out.Date += " · Checked at ticks " + to_string(Entry.CheckedAfter) + " and "
            + to_string(Entry.Tick) + " only";
    if (Index + 1 == int(Sequence.size()))
        Out.Date += FromPage ? " · Last record on this page" : " · Last record in this film";
    Out.Subject = Describe(Entry);
    Out.Caption = Shot.Caption;
    const auto& Picture = Entry.Picture;
    if (Picture.Digest == FHash{})
    {
        Out.Status = Picture.Pending || Picture.Interrupted
            ? "Record only · Photo unfinished" : "Record only · No photo kept";
        return EResult::Ok;
    }
    const auto Result = Book->Pixels(Source.Id, Entry.Id, Scope(), Out.Bgra);
    if (Result == EResult::Missing || Result == EResult::Corrupt)
    {
        Out.Status = Result == EResult::Missing ? "Record only · Photo missing" : "Record only · Photo damaged";
        return CheckSource();
    }
    if (Result != EResult::Ok)
        return Result;
    if (!Storage::ValidImage(Picture.Width, Picture.Height)
        || Out.Bgra.size() != std::size_t(Picture.Width * Picture.Height * 4))
        return EResult::Corrupt;
    Out.Width = Picture.Width;
    Out.Height = Picture.Height;
    Out.Status = Entry.Frame > Entry.Tick ? "Later photo at tick " : "Photo at tick ";
    Out.Status += CursorText(Entry.Cursor);
    return EResult::Ok;
}

EResult FFilm::Show(int Index)
{
    Stop();
    Position = -1;
    Elapsed = 0;
    const auto Result = ReadFrame(Index, Current, InPage());
    if (Result != EResult::Ok)
    {
        ResetPreview();
        return Result;
    }
    Position = Index;
    if (!Summary.empty() && (Summary.size() != Cut.size() || Summary[Index].Status != Current.Status))
    {
        CancelReview();
        return EResult::Stale;
    }
    return EResult::Ok;
}

EResult FFilm::Play(int Index)
{
    const auto Result = Show(Index);
    Running = Result == EResult::Ok;
    return Result;
}

EResult FFilm::Advance(double DeltaSeconds)
{
    if (!std::isfinite(DeltaSeconds) || DeltaSeconds < 0)
        return EResult::Invalid;
    if (!Running)
        return EResult::Ok;
    Elapsed += DeltaSeconds;
    if (Elapsed < Program()[Position].Seconds)
        return EResult::Ok;
    if (Position + 1 == PlaybackCount())
    {
        Stop();
        return EResult::Ok;
    }
    // Never skip a card after a long frame or suspension.
    return Play(Position + 1);
}

bool FFilm::VerifiedInterval(FId First, FId Last, const std::vector<FView>& Samples) const
{
    const auto* Start = Source.Find(First);
    const auto* End = Source.Find(Last);
    if (!Start || !End || Start->Method != End->Method || Start->Frame >= End->Frame || Start->Tick != Start->Frame
        || End->Tick != End->Frame || Start->Cursor != Start->Frame || End->Cursor != End->Frame
        || Samples.size() != std::size_t(End->Frame - Start->Frame) + 1
        || Samples.size() > PageLimit || CheckSource() != EResult::Ok)
        return false;
    // A pair of endpoints alone cannot turn a sparse notebook into footage.
    // Require one uninterrupted projector run and a kept receipt at every step.
    const auto& Begin = Samples.front();
    if (Begin.Method != EMethod::Live && Begin.Method != EMethod::Replay)
        return false;
    for (std::size_t i = 0; i < Samples.size(); ++i)
    {
        const auto& Sample = Samples[i];
        const int Tick = Start->Frame + int(i);
        if (!Source.World.Same(Sample.World) || Sample.Run == FId{} || Sample.Run != Begin.Run
            || Sample.Method != Begin.Method || Sample.Tick != Tick || Sample.Cursor != Tick
            || Sample.Cutoff != Tick || Sample.Present < Tick || Sample.Checkpoint == FHash{}
            || (!Library && (Tick > Here.Cutoff || Sample.Run != Here.Run)))
            return false;
        bool Found = false;
        for (const auto& Entry : Source.Entries)
            if (Entry.Frame == Tick)
            {
                if (Entry.Checkpoint != Sample.Checkpoint)
                    return false;
                Found = true;
            }
        if (!Found)
            return false;
    }
    return true;
}
}
