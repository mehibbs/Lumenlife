#include "FieldGuide.h"
#include "FieldGuideStorage.h"
#include "LumeClock.h"
#include <cctype>
#include <charconv>
#include <chrono>
#include <string_view>

namespace LumeGuide
{
using namespace Storage;
namespace
{
FId Run(const FLumeClock& Clock)
{
    const auto Guid = Clock.Ledger.RunId();
    return {Guid.A, Guid.B, Guid.C, Guid.D};
}

FHash Fingerprint(const FLumeClock& Clock)
{
    LLShoreHashes Shore{};
    unsigned Blueprint = 0;
    unsigned Taste = 0;
    if (!Clock.ShoreHashes(Shore) || (Clock.IsBlueprint() && !Clock.BlueprintHash(Blueprint))
        || (Clock.Frame.Rules == LL_RULE_TASTE && !Clock.TasteHash(Taste)))
        return {};
    const unsigned State[] = {Clock.StateHash(), Clock.TideHash(), Clock.SocialHash(),
                              Shore.rules, Shore.body, Shore.lights, Blueprint, Taste};
    return Digest(State, sizeof State);
}

bool LifeAt(const FLumeClock& Clock, int Id, int Tick, FLife& Out)
{
    FLifeRow Row;
    if (!Clock.Ledger.ReadOne(Id, Tick, Row) || Row.Id != Id || Row.Era != Clock.Frame.Epoch)
        return false;
    Out = {Row.Id, Row.Birth, Row.Entered, Row.Parent, Row.Root, Row.Death};
    return true;
}

bool PieceAt(const FLumeClock& Clock, FEntry& Entry)
{
    const int Slot = Entry.Subject.Key;
    const auto& Materials = Clock.Sample().materials;
    if (Slot < 1 || Slot > Materials.count || Slot > MAT_MAX)
        return false;
    const auto& Piece = Materials.pieces[Slot - 1];
    Entry.Born = Piece.born;
    Entry.Placed = Piece.placed;
    Entry.Revision = Piece.revision;
    if (Piece.revision && !LifeAt(Clock, Piece.maker, Piece.placed, Entry.Mover))
        return false;
    // user persists after a later placement. Only the actual qualification
    // tick supports naming a visitor, and never on a same-tick replacement.
    if (Piece.useTick == Entry.Tick && Piece.useTick > Piece.placed && Piece.revision
        && !LifeAt(Clock, Piece.user, Entry.Tick, Entry.Other))
        return false;
    if (!Piece.owner)
        return true;
    const auto* Body = Clock.Frame.Get(Piece.owner);
    if (!Body || Body->Holding != Slot || !LifeAt(Clock, Piece.owner, Entry.Tick, Entry.Actor)
        || Body->Birth != Entry.Actor.Birth || Entry.Actor.Death)
        return false;
    Entry.HeldSince = Piece.grabTick;
    if (Clock.IsWorkingShore() || Clock.IsBlueprint())
    {
        const auto& Grip = Body->ShoreGrip;
        if (!Body->bHasShoreGrip || Grip.id != Piece.owner || Grip.birth != Entry.Actor.Birth
            || Grip.reed.slot != Slot || Grip.reed.born != Piece.born || !Grip.activePair)
            return false;
        Entry.Pair = Grip.activePair;
    }
    return true;
}

bool Observe(const FLumeClock& Clock, FEntry& Entry)
{
    const auto& Picture = Clock.Sample();
    auto& Subject = Entry.Subject;
    switch (Subject.Kind)
    {
    case ESubject::Life:
        return LifeAt(Clock, Subject.Key, Entry.Tick, Entry.Actor);
    case ESubject::Piece:
        return PieceAt(Clock, Entry);
    case ESubject::Event:
    {
        if (Subject.Key < 0 || Subject.Key >= Picture.numBeats || Subject.Key >= LL_BEATS)
            return false;
        const auto& Beat = Picture.beats[Subject.Key];
        Entry.Tick = Beat.tick;
        Entry.Beat = Beat.kind;
        Entry.Value = Beat.value;
        return Beat.tick <= Entry.Frame && LifeAt(Clock, Beat.a, Beat.tick, Entry.Actor)
            && (!Beat.b || LifeAt(Clock, Beat.b, Beat.tick, Entry.Other))
            && (Beat.kind != LL_LOSS || Entry.Actor.Death == Beat.tick)
            && (Beat.kind != LL_BUD || (Entry.Actor.Entered == Beat.tick && Entry.Actor.Parent == Beat.b));
    }
    case ESubject::Place:
    {
        constexpr double Radius = 96;
        if (Subject.Place == FId{})
            Subject.Place = NewId();
        for (int Index = 0; Index < Picture.count; ++Index)
        {
            const auto& Actor = Picture.actors[Index];
            const double X = Actor.x - Subject.X;
            const double Y = Actor.y - Subject.Y;
            if (X * X + Y * Y <= Radius * Radius)
                ++Entry.Occupants;
        }
        return true;
    }
    }
    return false;
}

bool SameTarget(const FSubject& A, const FSubject& B)
{
    return A.Kind == B.Kind && A.Key == B.Key && A.X == B.X && A.Y == B.Y;
}

const char* ManualMode(unsigned Rules)
{
    switch (Rules)
    {
    case LL_RULE_REFERENCE: return "R";
    case LL_RULE_SHORE: return "S";
    case LL_RULE_WILD: return "V";
    case LL_RULE_SOCIAL: return "W";
    case LL_RULE_WORKING_SHORE_V1: return "Reach";
    case LL_RULE_WORKING_SHORE_V2: return "Weight";
    case LL_RULE_BLUEPRINT: return "Forms";
    case LL_RULE_TASTE: return "Taste";
    default: return nullptr;
    }
}

// Only resumable manual rows from the current game's Library are eligible.
// A page cannot supply an arbitrary path or make an export resumable.
bool Manual(const std::string& Leaf, const FWorld& World, int Tick)
{
    const char* Mode = ManualMode(World.Rules);
    if (!Mode)
        return false;
    const std::string Prefix = "Lumenlife-" + std::to_string(World.Schema / 1000) + Mode + "-"
        + std::to_string(World.Seed) + "-" + std::to_string(Tick) + "-";
    if (World.Origin != EOrigin::Sea || Tick < 0 || Tick > FLumeClock::MaxReplayTicks
        || Leaf.size() > 128 || Leaf.compare(0, Prefix.size(), Prefix))
        return false;
    const auto Dash = Leaf.find('-', Prefix.size());
    if (Dash == std::string::npos || Leaf.size() != Dash + 24 || Leaf[Dash + 9] != '-'
        || Leaf.compare(Dash + 18, 6, ".lumen"))
        return false;
    int Focus = 0;
    const auto Number = std::from_chars(Leaf.data() + Prefix.size(), Leaf.data() + Dash, Focus);
    if (Number.ec != std::errc{} || Focus < 0 || std::to_string(Focus) != Leaf.substr(Prefix.size(), Dash - Prefix.size()))
        return false;
    for (std::size_t Index = Dash + 1; Index < Dash + 18; ++Index)
        if (Index != Dash + 9 && !std::isxdigit(static_cast<unsigned char>(Leaf[Index])))
            return false;
    return true;
}

FPath LinkPath(const FPath& Root, const std::string& Leaf)
{
    return Root / (Hex(Digest(Leaf.data(), Leaf.size())) + ".link");
}

bool HeaderMatches(const FBytes& Bytes, const FView& View, const FLumeClock& Clock)
{
    const std::string_view Header(reinterpret_cast<const char*>(Bytes.data()), std::min(Bytes.size(), std::size_t(1024)));
    const auto Has = [&](const char* Key, unsigned Value)
    {
        return Header.find(std::string("\"") + Key + "\":" + std::to_string(Value) + ",") != std::string_view::npos;
    };
    return Header.find("{\"format\":\"lumen-") == 0 && Has("schema", View.World.Schema)
        && Has("seed", View.World.Seed) && Has("tick", View.Tick) && Has("rules", View.World.Rules)
        && Has("checksum", Clock.StateHash()) && Has("tide", Clock.TideHash()) && Has("social", Clock.SocialHash());
}
}

void FGuide::Begin(const FLumeClock& Clock, EOrigin Origin)
{
    Cancel();
    LastPage = {};
    ActiveRun = Run(Clock);
    Current = {NewId(), Version, Clock.Frame.Rules, Clock.Frame.Seed, Clock.Frame.Epoch, Origin};
}

FView FGuide::View(const FLumeClock& Clock, int Allowed, int Requested) const
{
    const auto& Frame = Clock.Frame;
    if (ActiveRun == FId{} || ActiveRun != Run(Clock) || Clock.Review || !Clock.Ledger.Complete()
        || Frame.Seed != Current.Seed || Frame.Rules != Current.Rules || Frame.Epoch < 1
        || Frame.Tick != Clock.Record().tick || Frame.Epoch != Clock.Record().epoch
        || Frame.Tick != Clock.Sample().tick || Frame.Epoch != Clock.Sample().epoch || Frame.Seed != Clock.Sample().seed
        || Frame.Tick != std::floor(Clock.Cursor()) || Frame.Tick > Clock.Present()
        || (Current.Origin == EOrigin::Sea && !Clock.CanResume()))
        return {};
    FView Result;
    Result.Run = ActiveRun;
    Result.World = Current;
    Result.World.Era = Frame.Epoch;
    Result.Tick = Frame.Tick;
    Result.Present = Clock.Present();
    Result.Cutoff = std::min({Allowed, Requested, Result.Tick, Result.Present});
    Result.Cursor = Clock.Cursor();
    Result.Method = Clock.InPast() ? EMethod::Replay : EMethod::Live;
    Result.Checkpoint = Fingerprint(Clock);
    return Accept(Result) ? Result : FView{};
}

EResult FGuide::Bind(const FLumeClock& Clock, const std::string& Leaf) const
{
    const auto Here = View(Clock, Clock.Frame.Tick, Clock.Frame.Tick);
    if (!Accept(Here) || !Manual(Leaf, Here.World, Here.Tick))
        return EResult::Invalid;
    FBytes Bytes;
    const auto Result = ReadFileBytes(Worlds / Leaf, MaxSave, Bytes);
    if (Result != EResult::Ok)
        return Result;
    if (!HeaderMatches(Bytes, Here, Clock))
        return EResult::Incompatible;
    FSave Link{Here.World, Here.Tick, Here.Checkpoint, Digest(Bytes.data(), Bytes.size()), Leaf};
    const auto File = LinkPath(Root, Leaf);
    FBytes Previous;
    const auto Encoded = EncodeSave(Link);
    if (ReadFileBytes(File, MaxManifest, Previous) != EResult::Missing)
        return Previous == Encoded ? EResult::Ok : EResult::Incompatible;
    return Commit(File, Encoded);
}

EResult FGuide::Lookup(const std::string& Leaf, FSave& Out) const
{
    Out = {};
    if (Leaf.empty() || Leaf.size() > 128 || Leaf.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-") != std::string::npos)
        return EResult::Invalid;
    FBytes Bytes;
    auto Result = ReadFileBytes(LinkPath(Root, Leaf), MaxManifest, Bytes);
    if (Result != EResult::Ok)
        return Result;
    FSave Link;
    Result = DecodeSave(Bytes, Link);
    if (Result != EResult::Ok)
        return Result;
    if (Link.Leaf != Leaf || Link.World.Schema != Version || !Manual(Leaf, Link.World, Link.Tick))
        return EResult::Incompatible;
    Result = ReadFileBytes(Worlds / Leaf, MaxSave, Bytes);
    if (Result != EResult::Ok)
        return Result;
    if (Digest(Bytes.data(), Bytes.size()) != Link.Digest)
        return EResult::Corrupt;
    Out = std::move(Link);
    return EResult::Ok;
}

EResult FGuide::Restored(const FLumeClock& Clock, const std::string& Leaf)
{
    Begin(Clock);
    FSave Link;
    const auto Result = Lookup(Leaf, Link);
    if (Result != EResult::Ok)
        return Result;
    auto Here = View(Clock, Clock.Frame.Tick, Clock.Frame.Tick);
    Here.World.Lineage = Link.World.Lineage;
    if (Here.Tick != Link.Tick || Here.Present != Link.Tick || Here.Checkpoint != Link.Checkpoint
        || !Here.World.Same(Link.World))
        return EResult::Incompatible;
    Current = Link.World;
    return EResult::Ok;
}

EResult FGuide::Keep(const FLumeClock& Clock, const FView& Here, FSubject Subject,
                     const FLens& Lens, FId& Id, FId& EntryId)
{
    if (!Accept(Here) || Here.Cutoff != Here.Tick || !SameFrame(Here, View(Clock, Here.Tick, Here.Tick)))
        return EResult::Stale;
    if (!ValidLens(Lens))
        return EResult::Invalid;
    FEntry Entry;
    Entry.Id = NewId();
    Entry.Subject = Subject;
    Entry.Frame = Here.Tick;
    Entry.Tick = Here.Tick;
    Entry.Known = Here.Present;
    Entry.Cursor = Here.Cursor;
    Entry.Method = Here.Method;
    Entry.Checkpoint = Here.Checkpoint;
    Entry.Lens = Lens;
    using namespace std::chrono;
    Entry.Saved = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    if (!Observe(Clock, Entry))
        return EResult::Invalid;

    FPage Page;
    const bool New = Id == FId{};
    if (!New || LastPage != FId{})
    {
        const auto Result = Load(New ? LastPage : Id, Page);
        if (!New && Result != EResult::Ok)
            return Result;
        if (Page.World.Same(Here.World))
        {
            for (const auto& Previous : Page.Entries)
            {
                if (Previous.Known > Here.Present)
                {
                    if (!New)
                        return EResult::Stale;
                    continue;
                }
                if (Previous.Frame == Here.Tick && Previous.Checkpoint != Here.Checkpoint)
                    return EResult::Incompatible;
                if (Previous.Cursor == Here.Cursor && SameTarget(Previous.Subject, Subject)
                    && SameLens(Previous.Lens, Lens) && (!New || Previous.Known == Here.Present))
                {
                    Id = Page.Id;
                    EntryId = Previous.Id;
                    return EResult::Ok;
                }
            }
        }
        else if (!New)
            return EResult::Incompatible;
    }
    if (New)
    {
        Page = {};
        Page.Id = NewId();
        Page.World = Here.World;
    }
    if (Page.Entries.size() >= PageLimit)
        return EResult::Full;
    Page.Entries.push_back(Entry);
    const auto Result = Save(Page);
    if (Result == EResult::Ok)
    {
        Id = Page.Id;
        LastPage = Id;
        EntryId = Entry.Id;
    }
    return Result;
}
}
