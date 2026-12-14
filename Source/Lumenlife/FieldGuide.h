#pragma once

#include "WatchView.h"
#include <filesystem>
#include <string>
#include <vector>

class FLumeClock;

namespace LumeGuide
{
using FId = LumeWatch::FRun;
using FBytes = std::vector<std::uint8_t>;
using FHash = std::array<std::uint8_t, 32>;
using FPath = std::filesystem::path;
constexpr unsigned PageLimit = 64;
constexpr unsigned ShelfLimit = 256;
constexpr std::uint64_t MediaLimit = 512ull << 20;

enum class EResult { Ok, Missing, Invalid, Incompatible, Corrupt, Unsaved, Full, Stale, Cancelled };
enum class ESubject { Life, Piece, Place, Event };
enum class EOrigin { Sea, Example };
enum class EMethod { Live, Replay };

struct FWorld
{
    FId Lineage{};
    unsigned Schema = 0;
    unsigned Rules = 0;
    unsigned Seed = 0;
    int Era = 0;
    EOrigin Origin = EOrigin::Sea;
    bool Same(const FWorld& Other) const;
};

// A view is issued only for the clock's completed sample. A default view
// matches nothing. Pass nullptr explicitly for the separate Home library.
struct FView
{
    FWorld World;
    FId Run{};
    int Present = -1;
    int Tick = -1;
    int Cutoff = -1;
    double Cursor = 0;
    FHash Checkpoint{};
    EMethod Method = EMethod::Live;
};

struct FLens
{
    LumeWatch::FView Orbit;
    std::array<double, 3> Position{};
    std::array<double, 4> Rotation{0, 0, 0, 1}; // quaternion XYZW
    float Fov = 70;
    float FocalDistance = 0;
    float Aperture = 8;
    float ExposureBias = 0;
    float Gain = 1;
};

struct FLife
{
    int Id = 0;
    int Birth = 0;
    int Entered = 0;
    int Parent = 0;
    int Root = 0;
    int Death = 0;
};

struct FSubject
{
    ESubject Kind = ESubject::Life;
    int Key = 0; // serial, one-based piece, or zero-based Sample().beats index
    double X = 0; // fixed place centre in native units, inclusive radius 96
    double Y = 0;
    FId Place{};
};

struct FPicture
{
    FHash Digest{};
    int Width = 0;
    int Height = 0;
    int Known = 0;
    bool Pending = false;
    bool Interrupted = false; // derived when opening a page without its request
};

struct FEntry
{
    FId Id{};
    FSubject Subject;
    int Tick = 0; // dated fact, possibly earlier than the frame
    int Frame = 0;
    int Known = 0; // live horizon when this fact was kept
    int CheckedAfter = -1; // prior completed sample on an explicit question
    std::uint64_t Saved = 0;
    double Cursor = 0;
    EMethod Method = EMethod::Live;
    FHash Checkpoint{};
    FLens Lens;
    FLife Actor; // subject, event A, or reciprocal holder
    FLife Other; // event B or qualifying user at this tick
    FLife Mover;
    int Born = 0;
    int Revision = 0;
    int Placed = 0;
    int HeldSince = 0;
    int Pair = 0;
    int Beat = 0;
    float Value = 0;
    int Occupants = 0;
    FPicture Picture;
    bool HasGap() const { return CheckedAfter >= 0 && Tick - CheckedAfter > 1; }
};

struct FEdit
{
    std::string Title;
    std::string Question;
    std::string Note;
    bool Starred = false;
    bool Archived = false;
    bool Closed = false;
};

struct FPage
{
    FId Id{};
    FWorld World;
    FEdit Text;
    int Edited = 0;
    std::uint64_t Revision = 0;
    std::uint64_t Saved = 0;
    std::vector<FEntry> Entries;
    const FEntry* Find(FId Entry) const;
};

struct FSummary
{
    FId Id{};
    FWorld World;
    FEdit Text;
    std::uint64_t Saved = 0;
    int LastTick = 0;
    unsigned Count = 0;
};

struct FQuery
{
    std::string Search;
    bool Questions = false;
    bool IncludeArchived = false;
    std::size_t Offset = 0;
    std::string (*Name)(int Serial, unsigned Seed) = nullptr;
};

struct FTicket
{
    FId Page{};
    FId Entry{};
    FId Request{};
    FId Run{};
    std::uint64_t Revision = 0;
};

struct FSave
{
    FWorld World;
    int Tick = 0;
    FHash Checkpoint{};
    FHash Digest{};
    std::string Leaf;
};

// One owner on the observer thread. No clock, game file or gallery image
// is owned by the guide. Schema is the game's current canonical save schema.
class FGuide
{
public:
    FGuide(FPath Saved, bool Proof, unsigned Schema, std::uint64_t MaxMedia = MediaLimit);
    EResult Prepare() const;
    void Begin(const FLumeClock& Clock, EOrigin Origin = EOrigin::Sea);
    EResult Bind(const FLumeClock& Clock, const std::string& ManualLeaf) const;
    EResult Restored(const FLumeClock& Clock, const std::string& ManualLeaf);
    EResult Lookup(const std::string& ManualLeaf, FSave& Out) const;
    FView View(const FLumeClock& Clock, int Allowed, int Requested) const;

    EResult Shelf(const FView* Scope, const FQuery& Query, std::vector<FSummary>& Out) const;
    EResult Read(FId Page, const FView* Scope, FPage& Out) const;
    EResult Create(const FView& Scope, const FEdit& Draft, FId& Page);
    EResult Keep(const FLumeClock& Clock, const FView& View, FSubject Subject,
                 const FLens& Lens, FId& Page, FId& Entry);
    EResult Edit(FId Page, const FView* Scope, const FEdit& Draft);
    EResult Move(FId Page, const FView* Scope, FId Entry, unsigned Position);
    EResult Detach(FId Page, const FView* Scope, FId Entry);
    EResult Remove(FId Page, bool Confirmed);

    // Explicit on-demand checks only. No timers, work queue or implicit backfill.
    EResult Watch(FId Page, FId Entry, const FView& Scope);
    FId Watching(FId Page, const FView& Scope) const;
    EResult CheckNow(const FLumeClock& Clock, const FView& Scope, const FLens& Lens, FId Page, FId& Entry);
    void Stop(FId Page);

    EResult Pin(FId Page, FId Entry, const FView& View, const FLens& Lens, FTicket& Out);
    EResult Finish(const FTicket& Ticket, const FView& Delivered, const FLens& Lens,
                   int Width, int Height, const void* Bgra, std::size_t Bytes);
    void Cancel();
    EResult Pixels(FId Page, FId Entry, const FView* Scope, FBytes& Bgra) const;
    EResult Export(FId Page, const FView* Scope, const std::vector<FId>& Entries, FPath& File) const;

private:
    FPath Root;
    FPath Worlds;
    unsigned Version;
    std::uint64_t Budget;
    FWorld Current;
    FId ActiveRun{};
    FTicket Pending;
    FView Pinned;
    FId LastPage{};
    struct FQuestion
    {
        FId Page{};
        FId Entry{};
        int Era = 0;
        int Through = -1;
    };
    std::array<FQuestion, 3> Questions{};
    EResult Record(const FLumeClock& Clock, const FView& Scope, FSubject Subject, const FLens& Lens,
                   FId& Page, FId& Entry, const FEntry* Previous);
    bool Accept(const FView& Scope) const;
    EResult Load(FId Page, FPage& Out) const;
    EResult Save(FPage& Page) const;
    EResult Writable(FId Page, const FView* Scope, FPage& Out) const;
};
}
