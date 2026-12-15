// The Windows dashboard calls these functions serially, including all observations.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "DeepTime.h"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <memory>

using namespace DeepTime;

namespace
{
constexpr int ContextSize = 2837384;
constexpr int SampleColumns = 24;
constexpr int ArchiveCount = 2048;
constexpr int RecentCount = 256;
constexpr int Period = 64; // Four world seconds between recent samples.
constexpr int EventCount = 32;

struct Sample { double Values[SampleColumns]; };
struct Event { int Tick, Kind, Value; };
struct Record
{
    int Era, Deepest, Count, Spacing, Recent, Events;
    double Founders[5];
    Sample Series[ArchiveCount], Tail[RecentCount];
    Event Notices[EventCount];
};

struct State
{
    Record Log;
    Packet Header;
    unsigned char World[ContextSize];
    Life People[MaxLives];
    int Bytes() const { return int(offsetof(State, People) + sizeof(Life) * Header.History.serial); }
};
static_assert(offsetof(State, World) == sizeof(Record) + sizeof(Packet));
static_assert(offsetof(State, People) == offsetof(State, World) + ContextSize);
static_assert(sizeof(State) < MapBytes);

std::unique_ptr<State> Sea;
LLPicture View;
int Roots[LL_LIVES_SLOTS], Counts[LL_LIVES_SLOTS];
HANDLE Mapping = nullptr;
Packet* Visit = nullptr;

void Notice(Record& log, int tick, int type, int value)
{
    log.Notices[log.Events++ % EventCount] = {tick, type, value};
}

int Entry(void* caller, int tick, int id, const LLEntry* entry)
{
    State& state = *static_cast<State*>(caller);
    if (id < 1 || id > MaxLives) return 0;
    Life& row = state.People[id - 1];
    if (!entry)
    {
        row.Death = tick;
        return 1;
    }
    if (entry->parent < 0 || entry->parent >= id) return 0;
    row.Parent = entry->parent;
    row.Root = row.Parent ? state.People[row.Parent - 1].Root : id;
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

int Advance(State& state, int target)
{
    auto& h = state.Header.History;
    while (h.tick < target)
    {
        const int before = h.tick;
        const int steps = std::min(target - before, Period - before % Period);
        if (h.serial > MaxLives - LL_LIVES_SLOTS * steps) return 0;
        if (!ll_lives_step(state.World, &h, steps, &state.Header.Watch, Entry, &state) ||
            h.tick != before + steps || ll_tick(state.World) != h.tick) return -1;
        const auto& m = *ll_materials(state.World);
        const int first[] = {View.firstLanding, m.firstCarry, m.firstMove, m.firstBuild,
            m.firstTool, m.firstShared, m.firstRepair, m.firstSite};
        if (h.tick % Period == 0) SampleNow(state);
        for (int i = 1; i < 8; ++i)
            if (first[i] > before && first[i] <= h.tick) Notice(state.Log, first[i], 3+i, 0);
        const int landing = h.marks[LL_LANDFALL].tick;
        if (landing > before && landing <= h.tick) Notice(state.Log, landing, 3, 0);
    }
    return 1;
}

void Disconnect()
{
    if (Visit) UnmapViewOfFile(Visit);
    if (Mapping) CloseHandle(Mapping);
    Visit = nullptr;
    Mapping = nullptr;
}
}

#define DESK extern "C" __declspec(dllexport)
DESK int StartSea(unsigned seed)
{
    if (Mapping || ll_size() != ContextSize) return 0;
    auto next = std::make_unique<State>();
    auto& p = next->Header;
    p.Schema = Version;
    p.ContextBytes = ContextSize;
    p.Seed = seed;
    next->Log.Spacing = Period;
    if (!ll_init_rules(next->World, seed, LL_RULE_WILD) ||
        !ll_lives_init(next->World, &p.History, &p.Watch, Entry, next.get())) return 0;
    SampleNow(*next);
    std::copy_n(next->Log.Series[0].Values + 16, 5, next->Log.Founders);
    Sea = std::move(next);
    return 1;
}

DESK int StepSea(int steps)
{
    if (!Sea || Mapping || steps < 0 || steps > MaxTicks) return -1;
    const auto& h = Sea->Header.History;
    const int result = Advance(*Sea, std::min(MaxTicks, h.tick + steps));
    return h.tick >= MaxTicks ? 0 : result;
}

DESK int SeaTick() { return Sea->Header.History.tick; }
DESK int SeaBytes() { return Sea->Bytes(); }
DESK unsigned SeaHash() { return ll_hash(Sea->World); }

DESK int CaptureSea(void* data, int bytes)
{
    if (bytes != Sea->Bytes() || Mapping) return 0;
    std::memcpy(data, Sea.get(), bytes);
    return 1;
}

// Only called on an authenticated private checkpoint from this Windows profile.
DESK int LoadSea(const void* data, int bytes)
{
    if (Mapping || ll_size() != ContextSize || bytes < int(offsetof(State, People)) ||
        bytes > int(sizeof(State))) return 0;
    auto next = std::make_unique<State>();
    std::memcpy(next.get(), data, bytes);
    auto& p = next->Header;
    const auto& h = p.History;
    if (p.Schema != Version || p.ContextBytes != ContextSize ||
        h.serial < 0 || h.serial > MaxLives || next->Bytes() != bytes ||
        h.count < 0 || h.count > LL_LIVES_SLOTS || h.tick < 0 || h.tick > MaxTicks ||
        p.Watch.serial != h.serial || p.Watch.count != h.count ||
        next->Log.Count < 1 || next->Log.Count > ArchiveCount || next->Log.Spacing < Period ||
        next->Log.Recent < 1 || next->Log.Events < 0 ||
        ll_tick(next->World) != h.tick || ll_rules(next->World) != LL_RULE_WILD ||
        !ll_valid(next->World)) return 0;
    Sea = std::move(next);
    return 1;
}

DESK void ReadSea(double* panel, double* points, int* events, unsigned char* height)
{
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
    const auto& log = Sea->Log;
    const int n = recent ? std::min(log.Recent, RecentCount) : log.Count;
    for (int i = 0; i < n; ++i)
    {
        const auto& row = recent ? log.Tail[(log.Recent-n+i)%RecentCount] : log.Series[i];
        std::copy_n(row.Values, SampleColumns, rows+i*SampleColumns);
    }
    return n;
}

DESK int OfferSea(const wchar_t* name, int focus)
{
    if (Mapping || !Sea || SeaTick() > MaxTicks) return 0;
    Mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, MapBytes, name);
    if (!Mapping || GetLastError() == ERROR_ALREADY_EXISTS) { Disconnect(); return 0; }
    Visit = static_cast<Packet*>(MapViewOfFile(Mapping, FILE_MAP_WRITE, 0, 0, MapBytes));
    if (!Visit) { Disconnect(); return 0; }
    std::memcpy(Visit, &Sea->Header, Sea->Bytes() - offsetof(State, Header));
    Visit->Start = SeaTick();
    Visit->Focus = focus;
    InterlockedExchange(reinterpret_cast<LONG*>(&Visit->Status), Offered);
    return 1;
}

DESK int VisitPhase()
{
    if (!Visit) return 0;
    return InterlockedCompareExchange(reinterpret_cast<LONG*>(&Visit->Status), 0, 0);
}

DESK int AcceptSea()
{
    bool ok = false;
    if (VisitPhase() == Returned && Visit->Start == SeaTick() &&
        Visit->History.tick >= Visit->Start && Visit->History.tick <= MaxTicks)
    {
        // Only the visit interval is replayed, on a disposable copy. This fills
        // dashboard trend samples and verifies all returned bytes before commit.
        auto next = std::make_unique<State>(*Sea);
        ok = Advance(*next, Visit->History.tick) == 1 &&
             !std::memcmp(Visit->Context(), next->World, ContextSize) &&
             !std::memcmp(&Visit->History, &next->Header.History, sizeof(LLHistory)) &&
             !std::memcmp(&Visit->Watch, &next->Header.Watch, sizeof(LLLifeWatch));
        if (ok) Sea = std::move(next);
    }
    Disconnect();
    return ok ? 1 : 0;
}
