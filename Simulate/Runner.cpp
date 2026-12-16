// Only the engine calls into this library. It serialises all calls, including
// the size query and copy for a checkpoint or read-only observation.
#include "DeepTime.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

using namespace DeepTime;

namespace
{
constexpr int ContextSize = 2837384;
constexpr int CoreTickLimit = 2000000000; // valid() in Core/engine.c
constexpr int FounderCount = 30;
constexpr int SampleColumns = 24;
constexpr int ArchiveCount = 2048;
constexpr int RecentCount = 256;
constexpr int Period = 64; // Four world seconds between recent samples.
constexpr int EventCount = 32;
constexpr int FocusAgeTicks = 37;
constexpr int FocusEnergy = 38;
constexpr int FocusWalking = 39;

struct Sample { double Values[SampleColumns]; };
struct Event { int Tick, Kind, Value; };
struct Record
{
    int Era, Deepest, Count, Spacing, Recent, Events;
    double Founders[5];
    Sample Series[ArchiveCount], Tail[RecentCount];
    Event Notices[EventCount];
};

// The host uses signed byte counts for both buffers. Always leave room for
// a complete checkpoint, which also guarantees a full observation fits.
constexpr int ObservationPrefix = sizeof(Packet) + ContextSize;
constexpr int CheckpointPrefix = sizeof(Record) + ObservationPrefix;
constexpr int FixedBytes = CheckpointPrefix + sizeof(unsigned);
// Match Checkpoint.CheckedLength so the final permitted tick can be saved.
constexpr int ManagedBufferBytes = 0x7fefffff;
constexpr int EncodableRows = (ManagedBufferBytes - FixedBytes) / sizeof(Life);

int CheckpointBytes(int rows)
{
    if (rows < FounderCount || rows > EncodableRows) return 0;
    return FixedBytes + rows * int(sizeof(Life));
}

// Stable IDs index the pages directly. Acquire space for the next tick
// before calling the core, which cannot undo a failed admission callback.
struct Ledger
{
    static constexpr int PageSize = 1024;
    struct Page
    {
        Life Rows[PageSize];
        int Jump[PageSize];
    };
    std::vector<std::unique_ptr<Page>> Pages;
    int LineTotals[FounderCount]{};
    int Count = 0;

    void Prepare(int rows)
    {
        while (Pages.size() * PageSize < size_t(rows))
            Pages.push_back(std::make_unique<Page>());
    }

    Life& operator[](int index)
    {
        return Pages[index / PageSize]->Rows[index % PageSize];
    }

    int& Jump(int id)
    {
        return Pages[(id - 1) / PageSize]->Jump[(id - 1) % PageSize];
    }

    // Derived only, rebuilt as each loaded row passes validation. Combine
    // two equal skips and one parent edge into a longer skip. This takes
    // one extra int per life, with no walks up the family at birth.
    void IndexLife(int id)
    {
        const Life& row = (*this)[id - 1];
        ++LineTotals[row.Root - 1];
        const int parent = row.Parent;
        if (!parent)
        {
            Jump(id) = id;
            return;
        }
        const int first = Jump(parent);
        const int second = Jump(first);
        const int middle = (*this)[first - 1].Gen;
        Jump(id) = (*this)[parent - 1].Gen - middle == middle - (*this)[second - 1].Gen ? second : parent;
    }

    // Follow skips without crossing the requested generation.
    int AncestorAt(int id, int generation)
    {
        while ((*this)[id - 1].Gen > generation)
        {
            const int skip = Jump(id);
            id = (*this)[skip - 1].Gen >= generation ? skip : (*this)[id - 1].Parent;
        }
        return id;
    }

    void Write(unsigned char* out, int from) const
    {
        while (from < Count)
        {
            const int offset = from % PageSize;
            const int rows = std::min(PageSize - offset, Count - from);
            std::memcpy(out, Pages[from / PageSize]->Rows + offset, rows * sizeof(Life));
            out += rows * sizeof(Life);
            from += rows;
        }
    }

    void Read(const unsigned char* data, int rows)
    {
        Prepare(rows);
        for (int i = 0; i < rows; i += PageSize)
            std::memcpy(&(*this)[i], data + i * sizeof(Life), std::min(PageSize, rows - i) * sizeof(Life));
        Count = rows;
    }
};

struct State
{
    Record Log;
    Packet Header;
    alignas(int) unsigned char World[ContextSize];
    Ledger People;
    bool Failed = false;
};

std::unique_ptr<State> Sea;
LLPicture View;
int Roots[LL_LIVES_SLOTS], Counts[LL_LIVES_SLOTS];

void Notice(Record& log, int tick, int type, int value)
{
    log.Notices[log.Events++ % EventCount] = {tick, type, value};
}

int Entry(void* caller, int tick, int id, const LLEntry* entry)
{
    State& state = *static_cast<State*>(caller);
    auto& people = state.People;
    if (id < 1) return 0;
    if (!entry)
    {
        if (id > people.Count || people[id - 1].Death) return 0;
        people[id - 1].Death = tick;
        return 1;
    }
    if (id != people.Count + 1 || size_t(id) > people.Pages.size() * Ledger::PageSize ||
        entry->parent < 0 || entry->parent >= id || entry->epoch != 1 ||
        (!entry->parent && id > FounderCount)) return 0;
    Life& row = people[people.Count++];
    row.Parent = entry->parent;
    row.Root = row.Parent ? people[row.Parent - 1].Root : id;
    row.Era = entry->epoch;
    row.Gen = entry->gen;
    row.Entered = tick;
    row.Birth = entry->birth;
    row.Clan = entry->clan;
    row.Pairs = entry->pairs;
    row.Hue = entry->hue;
    std::memcpy(row.Gene, entry->gene, sizeof row.Gene);
    std::memcpy(row.Wild, entry->wild, sizeof row.Wild);
    row.Reach = entry->shore.reach;
    row.Power = entry->shore.power;
    people.IndexLife(id);
    auto& log = state.Log;
    if (log.Era != row.Era)
    {
        log.Era = row.Era;
        log.Deepest = 0;
        Notice(log, tick, 1, log.Era);
    }
    if (row.Gen > log.Deepest)
    {
        log.Deepest = row.Gen;
        const int every = row.Gen < 10 ? 1 : row.Gen < 100 ? 10 : row.Gen < 1000 ? 100 : 500;
        if (row.Gen > 1 && row.Gen % every == 0) Notice(log, tick, 2, row.Gen);
    }
    return 1;
}

// Columns agree with Metric in Dashboard.cs. Traits are the current living mean.
Sample Observe(State& state)
{
    ll_view(state.World, &View);
    const auto& h = state.Header.History;
    const auto& m = View.materials;
    Sample sample{};
    auto v = sample.Values;
    v[0] = h.tick;
    v[1] = h.count;
    v[3] = state.Log.Deepest;
    v[4] = h.epoch;
    v[5] = h.births;
    v[6] = h.deaths;
    v[7] = h.lessons;
    v[8] = m.links;
    v[9] = m.grips;
    v[10] = m.placements;
    v[11] = m.uses;
    v[12] = m.shared;
    v[13] = m.joins;
    v[14] = m.repairs;
    v[23] = m.count;
    int lines = 0;
    for (int i = 0; i < h.count; ++i)
    {
        const auto& actor = View.actors[i];
        const int root = h.people[i].root;
        int j = 0;
        while (j < lines && Roots[j] != root) ++j;
        if (j == lines)
        {
            Roots[j] = root;
            Counts[j] = 0;
            ++lines;
        }
        if (++Counts[j] > v[22])
        {
            v[21] = root;
            v[22] = Counts[j];
        }
        v[15] += actor.walking != 0;
        v[16] += actor.fang;
        v[17] += actor.plate;
        v[18] += actor.veil;
        v[19] += actor.burst;
        v[20] += actor.rot;
    }
    v[2] = lines;
    if (h.count)
        for (int i = 16; i <= 20; ++i) v[i] *= 100.0 / h.count;
    return sample;
}

void SampleNow(State& state)
{
    Record& log = state.Log;
    Sample current = Observe(state);
    log.Tail[log.Recent++ % RecentCount] = current;
    if (state.Header.History.tick % log.Spacing) return;
    if (log.Count == ArchiveCount)
    {
        for (int i = 0; i < ArchiveCount / 2; ++i) log.Series[i] = log.Series[2*i];
        log.Count /= 2;
        log.Spacing *= 2;
    }
    log.Series[log.Count++] = current;
}

// The core exposes the World prefix via ll_bytes. Its event cursor counts
// all native events, including ones filtered out of LLHistory. The layout
// check in Tests/EngineNative ties this read to the current C definition.
struct WorldTotals
{
    int Tick, Count, Serial, Epoch, Births, Deaths, Joins, Raids;
    int Gifts, Lessons, Generation, EventCursor;
};

WorldTotals Totals(const State& state)
{
    WorldTotals totals;
    std::memcpy(&totals, ll_bytes(state.World), sizeof totals);
    return totals;
}

bool CanAdvance(const State& state)
{
    const LLHistory& h = state.Header.History;
    if (!h.count || h.tick >= CoreTickLimit || h.serial > EncodableRows - h.count) return false;

    // Reserve one whole tick. An actor can decide, exchange once (cooldown),
    // settle one birth or death and generate related notices. Each food slot
    // can pay once. History also emits at most one first meal per actor.
    constexpr int EventRoom = 16 * LL_LIVES_SLOTS + 4 * 320;
    if (Totals(state).EventCursor > INT_MAX - EventRoom ||
        h.total > INT_MAX - EventRoom - LL_LIVES_SLOTS) return false;

    // Per-frond counters are bounded by the corresponding sea-wide totals.
    const auto& m = *ll_materials(state.World);
    constexpr int MaterialRoom = LL_LIVES_SLOTS * (MAT_LINKS + 1);
    return std::max({m.grips, m.moves, m.placements, m.useful, m.uses, m.joins}) <= INT_MAX - MaterialRoom;
}

void RecordTick(State& state)
{
    const auto& h = state.Header.History;
    const auto& m = *ll_materials(state.World);
    const int first[] = {h.marks[LL_LANDFALL].tick, m.firstCarry, m.firstMove, m.firstBuild,
        m.firstTool, m.firstShared, m.firstRepair, m.firstSite};
    for (int i = 0; i < 8; ++i)
        if (first[i] == h.tick) Notice(state.Log, h.tick, 3 + i, 0);
    if (h.tick % Period == 0) SampleNow(state);
}

bool Synchronized(const State& state)
{
    const auto& h = state.Header.History;
    const auto& watch = state.Header.Watch;
    return h.count >= 0 && h.count <= LL_LIVES_SLOTS && h.epoch == 1 &&
        h.serial == state.People.Count && h.deaths == h.serial - h.count &&
        watch.count == h.count && watch.serial == h.serial && ll_tick(state.World) == h.tick;
}

int Advance(State& state, int steps)
{
    auto& h = state.Header.History;
    while (steps > 0 && CanAdvance(state))
    {
        // ll_lives_step consumes its entire request even after a callback
        // fails or the last Lume dies. Never step into an empty world.
        state.People.Prepare(h.serial + h.count);
        const int before = h.tick;
        if (!ll_lives_step(state.World, &h, 1, &state.Header.Watch, Entry, &state) ||
            h.tick != before + 1 || !Synchronized(state))
        {
            state.Failed = true;
            return -1;
        }
        state.Header.Start = h.tick;
        RecordTick(state);
        --steps;
    }
    return CanAdvance(state) ? 1 : 0;
}

void WriteObservation(const State& state, int from, unsigned char* out)
{
    std::memcpy(out, &state.Header, sizeof(Packet));
    std::memcpy(out + sizeof(Packet), state.World, ContextSize);
    state.People.Write(out + ObservationPrefix, from);
}

// Detect corruption of the entire native image, including sidecars and
// inactive slots. The engine separately authenticates the private file.
unsigned Checksum(const unsigned char* data, int bytes)
{
    unsigned hash = 2166136261u;
    for (int i = 0; i < bytes; ++i) hash = (hash ^ data[i]) * 16777619u;
    return hash;
}

bool ValidRecord(const Record& log, const LLHistory& h)
{
    int spacing = Period;
    while (h.tick / spacing >= ArchiveCount) spacing *= 2;
    if (log.Era != h.epoch || log.Deepest != h.generation ||
        log.Spacing != spacing || log.Count != h.tick / spacing + 1 ||
        log.Recent != h.tick / Period + 1 || log.Events < 1 || log.Events > h.serial + 8) return false;
    for (int i = 0; i < log.Count; ++i)
        if (log.Series[i].Values[0] != i * spacing) return false;
    for (int i = std::max(0, log.Recent - RecentCount); i < log.Recent; ++i)
        if (log.Tail[i % RecentCount].Values[0] != i * Period) return false;
    return true;
}

bool ValidLives(State& state)
{
    const auto& h = state.Header.History;
    int living = 0;
    int deepest = 0;
    int entered = 0;
    for (int i = 0; i < h.serial; ++i)
    {
        const Life& row = state.People[i];
        if (row.Era != h.epoch || row.Entered < entered || row.Entered > h.tick ||
            (row.Death && (row.Death <= row.Entered || row.Death > h.tick)) ||
            row.Clan < 0 || row.Clan >= 5 || row.Pairs < 2 || row.Pairs > 4 ||
            !std::isfinite(row.Hue) || !(row.Reach >= 0 && row.Reach <= 1) ||
            !(row.Power >= 0 && row.Power <= 1)) return false;
        for (float gene : row.Gene) if (!(gene >= 0 && gene <= 1)) return false;
        for (float gene : row.Wild) if (!(gene >= 0 && gene <= 1)) return false;
        if (i < FounderCount)
        {
            if (row.Parent || row.Root != i + 1 || row.Gen != 1 || row.Entered ||
                row.Birth > 0 || row.Birth < -24 * 16) return false;
        }
        else
        {
            if (row.Parent < 1 || row.Parent > i || row.Birth != row.Entered) return false;
            const Life& parent = state.People[row.Parent - 1];
            if (row.Root != parent.Root || row.Gen != parent.Gen + 1 ||
                row.Entered <= parent.Entered || (parent.Death && row.Entered >= parent.Death)) return false;
        }
        state.People.IndexLife(i + 1);
        entered = row.Entered;
        deepest = std::max(deepest, row.Gen);
        if (!row.Death) ++living;
    }
    if (living != h.count || deepest != h.generation) return false;
    ll_view(state.World, &View);
    if (View.seed != state.Header.Seed || View.count != h.count) return false;
    for (int i = 0; i < h.count; ++i)
    {
        const auto& a = View.actors[i];
        const auto& person = h.people[i];
        if (a.id < 1 || a.id > h.serial || a.id != person.id ||
            a.id != state.Header.Watch.ids[i]) return false;
        for (int j = 0; j < i; ++j) if (h.people[j].id == a.id) return false;
        const Life& row = state.People[a.id - 1];
        if (row.Death || row.Parent != a.parent || row.Parent != person.parent ||
            row.Gen != a.gen || row.Gen != person.gen || row.Root != person.root ||
            row.Birth != a.birthTick || row.Clan != a.clan || row.Pairs != a.pairs ||
            row.Hue != a.hue || row.Reach != a.reach || row.Power != a.power ||
            std::memcmp(row.Gene, a.gene, sizeof row.Gene)) return false;
        const float wild[] = {a.fang, a.plate, a.veil, a.burst, a.rot};
        if (std::memcmp(row.Wild, wild, sizeof row.Wild)) return false;
    }
    return true;
}

bool ValidCounters(const WorldTotals& totals, const LLHistory& h)
{
    if (h.total < 1 || h.births != h.serial - FounderCount || h.generation < 1 ||
        h.shoreBirths < 0 || h.shoreBirths > h.births || h.localBorn < 0 || h.localBorn > h.shoreBirths ||
        h.localGifts < 0 || h.localGifts > h.gifts || h.localLessons < 0 || h.localLessons > h.lessons ||
        totals.Joins < 0 || totals.Raids < 0 ||
        std::max({totals.Joins, totals.Raids, h.gifts, h.lessons}) > totals.EventCursor ||
        totals.Count != h.count || totals.Serial != h.serial || totals.Epoch != h.epoch ||
        totals.Births != h.births || totals.Deaths != h.deaths || totals.Gifts != h.gifts ||
        totals.Lessons != h.lessons || totals.Generation != h.generation) return false;
    const auto& last = h.events[(h.total - 1) % LL_HISTORY_CAP];
    return h.count || (last.type == LL_EXTINCT && last.tick == h.tick);
}

bool ValidCheckpoint(State& state)
{
    const auto& p = state.Header;
    const auto& h = p.History;
    if (p.Schema != Version || p.ContextBytes != ContextSize || p.Status || p.Focus ||
        h.tick < 0 || h.tick > CoreTickLimit || p.Start != h.tick || !Synchronized(state)) return false;
    return ValidCounters(Totals(state), h) && ValidRecord(state.Log, h) &&
        ll_rules(state.World) == LL_RULE_WILD && ll_valid(state.World) && ValidLives(state);
}

// A small neighbourhood, independent of the age of the sea. In Wild a
// life lasts at most 238 seconds, with 24 seconds between births. Keep
// the display bounds separate from the rules. If a group ever exceeds
// these bounds, report it as unavailable instead of claiming a partial list.
constexpr int FamilySlots = 12;
struct Relative
{
    int Id, Generation, Entered, Death;
};

struct FamilyBranch
{
    int Root, LineLiving, LineTotal, LivingBelow, SiblingCount, ChildCount;
    Relative Subject, Parent, Grandparent, Siblings[FamilySlots], Children[FamilySlots];
};

Relative Describe(Ledger& people, int id)
{
    const Life& row = people[id - 1];
    return {id, row.Gen, row.Entered, row.Death};
}

int ChildrenOf(Ledger& people, int parent, int omit, Relative* group)
{
    // Rows are ordered by arrival. Only inspect admissions while the
    // parent was alive, even when tracing a founder in a long-running sea.
    constexpr int ScanLimit = 4096;
    const int death = people[parent - 1].Death;
    int count = 0;
    for (int id = parent + 1; id <= people.Count; ++id)
    {
        const Life& row = people[id - 1];
        if (death && row.Entered >= death) break;
        if (id - parent > ScanLimit) return -1;
        if (row.Parent != parent || id == omit) continue;
        if (count == FamilySlots) return -1;
        group[count++] = Describe(people, id);
    }
    return count;
}
}

#define DESK extern "C" __declspec(dllexport)
DESK int StartSea(unsigned seed)
try
{
    if (ll_size() != ContextSize) return 0;
    auto next = std::make_unique<State>();
    auto& p = next->Header;
    p.Schema = Version;
    p.ContextBytes = ContextSize;
    p.Seed = seed;
    next->Log.Spacing = Period;
    next->People.Prepare(LL_LIVES_SLOTS);
    if (!ll_init_rules(next->World, seed, LL_RULE_WILD) ||
        !ll_lives_init(next->World, &p.History, &p.Watch, Entry, next.get()) ||
        !Synchronized(*next) || p.History.serial != FounderCount) return 0;
    SampleNow(*next);
    std::copy_n(next->Log.Series[0].Values + 16, 5, next->Log.Founders);
    Sea = std::move(next);
    return 1;
}
catch (const std::bad_alloc&)
{
    return 0;
}

DESK int StepSea(int steps)
try
{
    if (!Sea || Sea->Failed || steps < 0) return -1;
    return Advance(*Sea, steps);
}
catch (const std::bad_alloc&)
{
    // Allocation precedes the tick. The last completed tick is still intact.
    return 0;
}

DESK int SeaTick() { return Sea ? Sea->Header.History.tick : 0; }
DESK int SeaExtinct() { return Sea && !Sea->Failed && Sea->Header.History.count == 0; }
DESK int SeaBytes() { return Sea && !Sea->Failed ? CheckpointBytes(Sea->People.Count) : 0; }
DESK unsigned SeaHash() { return Sea && !Sea->Failed ? ll_hash(Sea->World) : 0; }

// One fixed-size record for the desktop, independent of the history and ledger.
// A zero result is an absent subject. Keep a failed capture distinguishable.
DESK int ReadDecision(int id, LLDecision* data, int bytes)
{
    static_assert(sizeof(LLDecision) == 3212, "Match MindSample in Client.cs");
    if (!Sea || Sea->Failed || !data || bytes != int(sizeof(LLDecision))) return -1;
    return ll_decision(Sea->World, id, data);
}

DESK int ReadFamily(int id, FamilyBranch* data, int bytes)
{
    static_assert(sizeof(FamilyBranch) == 456, "Match FamilyBranch in Client.cs");
    if (!Sea || Sea->Failed || !data || bytes != int(sizeof(FamilyBranch))) return -1;
    auto& people = Sea->People;
    if (id < 1 || id > people.Count) return 0;
    const Life& row = people[id - 1];
    *data = {};
    data->Subject = Describe(people, id);
    data->Root = row.Root;
    data->LineTotal = people.LineTotals[row.Root - 1];
    if (row.Parent)
    {
        data->Parent = Describe(people, row.Parent);
        const int grandparent = people[row.Parent - 1].Parent;
        if (grandparent) data->Grandparent = Describe(people, grandparent);
        data->SiblingCount = ChildrenOf(people, row.Parent, id, data->Siblings);
    }
    data->ChildCount = ChildrenOf(people, id, 0, data->Children);
    const auto& history = Sea->Header.History;
    for (int i = 0; i < history.count; ++i)
    {
        const auto& living = history.people[i];
        if (living.root != row.Root) continue;
        ++data->LineLiving;
        if (living.gen > row.Gen && people.AncestorAt(living.id, row.Gen) == id)
            ++data->LivingBelow;
    }
    return 1;
}

DESK int ObservationBytes(int from)
{
    if (!Sea || Sea->Failed || from < 0 || from > Sea->People.Count) return 0;
    return ObservationPrefix + (Sea->People.Count - from) * int(sizeof(Life));
}

DESK int ObserveSea(int from, void* data, int bytes)
{
    if (!data || bytes <= 0 || bytes != ObservationBytes(from)) return 0;
    WriteObservation(*Sea, from, static_cast<unsigned char*>(data));
    return 1;
}

DESK int CaptureSea(void* data, int bytes)
{
    if (!data || bytes <= 0 || bytes != SeaBytes()) return 0;
    auto out = static_cast<unsigned char*>(data);
    std::memcpy(out, &Sea->Log, sizeof(Record));
    WriteObservation(*Sea, 0, out + sizeof(Record));
    const int payload = bytes - int(sizeof(unsigned));
    const unsigned hash = Checksum(out, payload);
    std::memcpy(out + payload, &hash, sizeof hash);
    return 1;
}

// An authenticated, matching-build engine checkpoint. Validate the length
// before reading any rows, then validate the candidate before replacing Sea.
DESK int LoadSea(const void* data, int bytes)
try
{
    if (!data || ll_size() != ContextSize || bytes < FixedBytes) return 0;
    const auto in = static_cast<const unsigned char*>(data);
    auto next = std::make_unique<State>();
    auto& p = next->Header;
    std::memcpy(&p, in + sizeof(Record), sizeof(Packet));
    if (p.Schema != Version || p.ContextBytes != ContextSize ||
        CheckpointBytes(p.History.serial) != bytes) return 0;
    const int payload = bytes - int(sizeof(unsigned));
    unsigned hash;
    std::memcpy(&hash, in + payload, sizeof hash);
    if (Checksum(in, payload) != hash) return 0;
    std::memcpy(&next->Log, in, sizeof(Record));
    std::memcpy(next->World, in + sizeof(Record) + sizeof(Packet), ContextSize);
    next->People.Read(in + CheckpointPrefix, p.History.serial);
    if (!ValidCheckpoint(*next)) return 0;
    Sea = std::move(next);
    return 1;
}
catch (const std::bad_alloc&)
{
    // Memory pressure says nothing about the integrity of this checkpoint.
    return -1;
}

DESK void ReadSea(double* panel, double* points, int* events, unsigned char* height, int focus)
{
    if (!Sea || Sea->Failed || !panel || !points || !events || !height) return;
    auto sample = Observe(*Sea);
    std::copy_n(sample.Values, SampleColumns, panel);
    const auto& log = Sea->Log;
    panel[24] = View.level;
    panel[25] = View.materials.firstSite;
    panel[26] = View.materials.useful;
    panel[27] = View.materials.breaks;
    panel[28] = Sea->Header.History.serial;
    panel[29] = View.seed;
    panel[30] = std::min(log.Events, EventCount);
    panel[31] = log.Spacing;
    std::copy_n(log.Founders, 5, panel+32);
    panel[FocusAgeTicks] = 0;
    panel[FocusEnergy] = 0;
    panel[FocusWalking] = 0;
    for (int i = 0; i < View.count; ++i)
    {
        const auto& a = View.actors[i];
        double* dot = points + i*6;
        dot[0] = a.x;
        dot[1] = a.y;
        dot[2] = a.id;
        dot[3] = a.gen;
        dot[4] = Sea->Header.History.people[i].root;
        dot[5] = a.holding;
        if (a.id == focus)
        {
            panel[FocusAgeTicks] = View.tick - a.birthTick;
            panel[FocusEnergy] = a.energy;
            panel[FocusWalking] = a.walking != 0;
        }
    }
    for (int i = 0; i < View.materials.count; ++i)
    {
        const auto& f = View.materials.pieces[i];
        double* piece = points + (LL_LIVES_SLOTS+i)*6;
        piece[0] = f.x;
        piece[1] = f.y;
        piece[2] = f.half;
        piece[3] = f.angle;
        piece[4] = f.links[0] || f.links[1] || f.links[2];
        piece[5] = f.owner;
    }
    for (int i = 0; i < std::min(log.Events, EventCount); ++i)
    {
        const Event& e = log.Notices[(log.Events-1-i) % EventCount];
        events[3*i] = e.Tick;
        events[3*i+1] = e.Kind;
        events[3*i+2] = e.Value;
    }
    ll_map(Sea->World, height);
}

DESK int ReadSeries(double* rows, int recent)
{
    if (!Sea || Sea->Failed || !rows) return 0;
    const auto& log = Sea->Log;
    const int n = recent ? std::min(log.Recent, RecentCount) : log.Count;
    for (int i = 0; i < n; ++i)
    {
        const auto& row = recent ? log.Tail[(log.Recent-n+i)%RecentCount] : log.Series[i];
        std::copy_n(row.Values, SampleColumns, rows+i*SampleColumns);
    }
    return n;
}
