// Exercise the shipped DLL and a separately linked control, without views
// or a player profile. The second process receives only checkpoint files.
#include "DeepTime.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

using DeepTime::Life;
using DeepTime::Packet;
using Bytes = std::vector<unsigned char>;

extern "C"
{
    __declspec(dllimport) int StartSea(unsigned seed);
    __declspec(dllimport) int StepSea(int steps);
    __declspec(dllimport) int SeaTick();
    __declspec(dllimport) int SeaExtinct();
    __declspec(dllimport) int SeaBytes();
    __declspec(dllimport) unsigned SeaHash();
    __declspec(dllimport) int CaptureSea(void* data, int bytes);
    __declspec(dllimport) int LoadSea(const void* data, int bytes);
    __declspec(dllimport) int ObservationBytes(int from);
    __declspec(dllimport) int ObserveSea(int from, void* data, int bytes);
    __declspec(dllimport) void ReadSea(double*, double*, int*, unsigned char*, int);
    __declspec(dllimport) int ReadSeries(double*, int);
    __declspec(dllimport) int ReadDecision(int, LLDecision*, int);

    int matches_decision(const void* world, int slot, const LLDecision* sample);

    void prepare_boundary(void* world, int tick, int serial, int generation);
    void exhaust_events(void* world);
    void disturb_memory(void* world);
}

void Require(bool ok, const char* condition, int line)
{
    if (ok) return;
    std::fprintf(stderr, "Check.cpp line %d at tick %d failed: %s\n", line, SeaTick(), condition);
    std::exit(1);
}

#define CHECK(condition) Require((condition), #condition, __LINE__)

Bytes Capture()
{
    const int bytes = SeaBytes();
    CHECK(bytes > 0);
    Bytes data(bytes);
    CHECK(CaptureSea(data.data(), bytes) == 1);
    return data;
}

Bytes Observe(int from = 0)
{
    const int bytes = ObservationBytes(from);
    CHECK(bytes > 0);
    Bytes data(bytes);
    CHECK(ObserveSea(from, data.data(), bytes) == 1);
    return data;
}

void Load(const Bytes& data)
{
    CHECK(LoadSea(data.data(), int(data.size())) == 1);
    CHECK(Capture() == data);
}

void SaveFile(const char* name, const Bytes& data)
{
    std::ofstream file(name, std::ios::binary);
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    CHECK(file.good());
}

Bytes ReadFile(const char* name)
{
    std::ifstream file(name, std::ios::binary | std::ios::ate);
    CHECK(file.good());
    Bytes data(size_t(file.tellg()));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(data.data()), data.size());
    CHECK(file.good());
    return data;
}

// The reference ledger is separate from the runner's storage and callback.
int RecordLife(void* owner, int tick, int id, const LLEntry* entry)
{
    auto& lives = *static_cast<std::vector<Life>*>(owner);
    if (!entry)
    {
        Life& deceased = lives.at(id - 1);
        CHECK(!deceased.Death);
        deceased.Death = tick;
        return 1;
    }
    CHECK(id == int(lives.size()) + 1);
    const int root = entry->parent ? lives.at(entry->parent - 1).Root : id;
    Life row{entry->parent, root, entry->epoch, entry->gen, tick, entry->birth,
        0, entry->clan, entry->pairs, entry->hue, {}, {}, entry->shore.reach, entry->shore.power};
    std::copy_n(entry->gene, 6, row.Gene);
    std::copy_n(entry->wild, 5, row.Wild);
    lives.push_back(row);
    return 1;
}

void CheckSuffix(const Bytes& all, int from)
{
    const Bytes suffix = Observe(from);
    const size_t prefix = sizeof(Packet) + ll_size();
    CHECK(suffix.size() + from * sizeof(Life) == all.size());
    CHECK(!std::memcmp(suffix.data(), all.data(), prefix));
    CHECK(std::equal(suffix.begin() + prefix, suffix.end(), all.begin() + prefix + from * sizeof(Life)));
}

LLDecision Decision(int id)
{
    LLDecision sample{};
    CHECK(ReadDecision(id, &sample, sizeof sample) == 1 && sample.id == id);
    return sample;
}

void CheckDecision(const Packet& p, int slot, const LLActor& actor)
{
    const LLDecision sample = Decision(actor.id);
    CHECK(sample.ordinal == actor.decisions && sample.handDecisions == actor.handDecisions);
    if (!sample.ordinal)
    {
        CHECK(!sample.tick && !sample.handDecisions);
        return;
    }
    CHECK(matches_decision(p.Context(), slot, &sample));
    LLMind mind{};
    CHECK(ll_mind(p.Context(), actor.id, &mind));
    CHECK(sample.tick == mind.tick && sample.tick <= p.Start && sample.tick > p.Start - 6);
    CHECK(!std::memcmp(sample.inputs, mind.inputs, sizeof sample.inputs));
    CHECK(!std::memcmp(sample.previous, mind.previous, sizeof sample.previous));
    CHECK(!std::memcmp(sample.memory, actor.memory, sizeof sample.memory));
    CHECK(!std::memcmp(sample.prior, actor.prior, sizeof sample.prior));
    CHECK(!std::memcmp(sample.preference, actor.prob, sizeof sample.preference));
    CHECK(!std::memcmp(sample.command, actor.motor, sizeof sample.command));
    CHECK(sample.error == mind.error && sample.change == mind.change);
    CHECK(sample.gripPrior == actor.handBirth && sample.gripPreference == actor.handNow &&
        sample.grip == actor.grip);

    auto sum = [&](const float* weights, const float* memory)
    {
        float value = 0;
        for (int i = 0; i < 32; ++i) value += weights[i] * sample.inputs[i];
        for (int j = 0; j < 10; ++j) value += weights[32 + j] * memory[j];
        return value;
    };
    for (int j = 0; j < 10; ++j)
    {
        CHECK(sample.leak[j] == .18f + .055f * j);
        const float z = sum(sample.hidden[j], sample.previous);
        const float activation = z * (1 / std::sqrt(1 + z*z));
        CHECK(sample.memory[j] == sample.previous[j] + sample.leak[j] * (activation - sample.previous[j]));
    }
    CHECK(sample.baseline == sum(sample.critic, sample.memory));
    for (int axis = 0; axis < 4; ++axis)
    {
        const float z = sum(sample.motors[axis], sample.memory);
        CHECK(sample.preference[axis] == z / std::sqrt(1 + z*z));
    }
}

int CheckFrame(const Packet& p, int missingId = INT_MAX)
{
    double values[40]{}, points[448 * 6]{};
    int events[96]{};
    unsigned char terrain[181 * 118]{};
    ReadSea(values, points, events, terrain, 0);
    CHECK(values[37] == 0 && values[38] == 0 && values[39] == 0);
    CHECK(values[0] == p.Start && values[1] == p.History.count && values[3] == p.History.generation);
    CHECK(values[28] == p.History.serial && values[29] == p.Seed);
    CHECK((values[2] == 0) == (p.History.count == 0));
    double worldValues[37];
    std::copy_n(values, 37, worldValues);

    // Read the same tick from the observation using the separately linked core.
    Bytes world(p.Context(), p.Context() + p.ContextBytes);
    LLPicture picture{};
    ll_view(world.data(), &picture);
    CHECK(picture.tick == p.Start && picture.count == p.History.count);
    int walking = 0, hands = 0;
    for (int i = 0; i < picture.count; ++i)
    {
        const auto& actor = picture.actors[i];
        CHECK(actor.id == p.Watch.ids[i]);
        CheckDecision(p, i, actor);
        hands += actor.handDecisions != 0;
        ReadSea(values, points, events, terrain, actor.id);
        CHECK(points[6 * i + 2] == actor.id && points[6 * i + 4] == p.History.people[i].root);
        CHECK(values[37] == p.Start - p.Lives()[actor.id - 1].Birth);
        CHECK(values[38] == actor.energy && values[39] == (actor.walking ? 1.0 : 0.0));
        CHECK(std::equal(worldValues, worldValues + 37, values));
        walking += actor.walking != 0;
    }
    CHECK(values[15] == walking);
    // A stale selection must clear all three fields even in a reused buffer.
    std::fill_n(values + 37, 3, -1.0);
    LLDecision absent{};
    CHECK(ReadDecision(missingId, &absent, sizeof absent) == 0);
    ReadSea(values, points, events, terrain, missingId);
    CHECK(values[37] == 0 && values[38] == 0 && values[39] == 0);
    std::vector<double> series(2048 * 24);
    for (int recent : {0, 1})
    {
        const int count = ReadSeries(series.data(), recent);
        const int interval = recent ? 64 : int(values[31]);
        CHECK(count == std::min(recent ? 256 : 2048, p.Start / interval + 1));
        for (int i = 0; i < count; ++i)
            CHECK(series[i * 24] == (p.Start / interval + 1 - count + i) * interval);
    }
    return hands;
}

void Decisions()
{
    CHECK(StartSea(709) == 1 && !Decision(1).ordinal);
    CHECK(StepSea(204) == 1);
    const auto before = Capture();
    const auto first = Decision(1);
    CHECK(first.ordinal == 34 && first.tick == 202 && !first.handDecisions);
    CHECK(first.preference[0] == -.247201845f && first.command[0] == -.25849694f);
    LLDecision reused = first;
    for (int id : {INT_MIN, 0, INT_MAX})
        CHECK(!ReadDecision(id, &reused, sizeof reused));
    CHECK(ReadDecision(1, nullptr, sizeof reused) < 0);
    CHECK(ReadDecision(1, &reused, sizeof reused - 1) < 0);
    CHECK(ReadDecision(1, &reused, sizeof reused + 1) < 0);
    CHECK(!std::memcmp(&reused, &first, sizeof first));
    const auto initial = Observe();
    CHECK(!CheckFrame(*reinterpret_cast<const Packet*>(initial.data())));
    CHECK(Capture() == before);
    CHECK(StepSea(3) == 1);
    const auto same = Decision(1);
    CHECK(!std::memcmp(&same, &first, sizeof first));
    CHECK(StepSea(1) == 1);
    const auto next = Decision(1);
    CHECK(next.tick == 208 && next.ordinal == 35);
    CHECK(!std::memcmp(next.previous, first.memory, sizeof first.memory));
    const auto following = Observe();
    CHECK(!CheckFrame(*reinterpret_cast<const Packet*>(following.data())));
    std::printf("Wild 709 #1 at 204, decision 34 tick 202, preference %.9g command %.9g, memory exact at 208\n",
        first.preference[0], first.command[0]);
}

void Control(unsigned seed, unsigned expectedHash, const char* resume, const char* final)
{
    CHECK(StartSea(seed) == 1 && StepSea(12720) == 1);
    const Bytes continuous = Capture();
    SaveFile(final, continuous);
    Bytes world(ll_size());
    LLHistory history{};
    LLLifeWatch watch{};
    std::vector<Life> lives;
    ll_init_wild(world.data(), seed);
    CHECK(ll_lives_init(world.data(), &history, &watch, RecordLife, &lives) == 1);
    CHECK(StartSea(seed) == 1);
    int hands = 0;
    bool swapped = false;
    for (int tick : {0, 9600, 9601, 11520, 11679, 11680, 11760, 12720})
    {
        const int steps = tick - history.tick;
        CHECK(ll_lives_step(world.data(), &history, steps, &watch, RecordLife, &lives) == 1);
        CHECK(StepSea(steps) == 1 && SeaTick() == tick && SeaExtinct() == 0);
        if (tick == 9600) CHECK(SeaHash() == expectedHash);
        const Bytes all = Observe();
        CHECK(all.size() == sizeof(Packet) + ll_size() + lives.size() * sizeof(Life));
        const auto& p = *reinterpret_cast<const Packet*>(all.data());
        CHECK(p.Start == tick && p.Seed == seed && p.Schema == DeepTime::Version);
        CHECK(p.ContextBytes == ll_size() && !p.Status && !p.Focus);
        CHECK(!std::memcmp(p.Context(), world.data(), ll_size()));
        CHECK(!std::memcmp(&p.History, &history, sizeof history));
        CHECK(!std::memcmp(&p.Watch, &watch, sizeof watch));
        CHECK(!std::memcmp(p.Lives(), lives.data(), lives.size() * sizeof(Life)));
        CheckSuffix(all, 1);
        CheckSuffix(all, history.serial);
        int missing = INT_MAX;
        for (int slot = 0; slot < std::min(30, history.count); ++slot)
            if (lives[slot].Death && watch.ids[slot] != slot + 1)
            {
                swapped = true;
                missing = slot + 1; // Dead founder whose original slot is now occupied.
                break;
            }
        hands += CheckFrame(p, missing);
        const auto checkpoint = Capture();
        Load(checkpoint);
        CHECK(Observe() == all);
        if (tick == 11760) SaveFile(resume, checkpoint);
    }
    CHECK(Capture() == continuous && swapped && hands > 0);
    std::printf("All 696 weights checked, %d active hand samples, reused slots and checkpoints exact\n", hands);
    std::printf("Wild %u at 9600 hash %u, exact through %d, %d births, %d deaths\n",
        seed, expectedHash, history.tick, history.births, history.deaths);
}

void Extinction()
{
    // Archived Wild firstEmpty for seed 71029 is 4723.
    CHECK(StartSea(71029) == 1 && StepSea(4722) == 1);
    auto before = Observe();
    const auto& p = *reinterpret_cast<const Packet*>(before.data());
    CHECK(p.History.count == 1 && !SeaExtinct());
    const int last = p.Watch.ids[0];
    CHECK(p.Lives()[last - 1].Death == 0);
    CheckFrame(p);
    CHECK(StepSea(960) == 0 && SeaTick() == 4723 && SeaExtinct() == 1);
    auto after = Observe();
    const auto& q = *reinterpret_cast<const Packet*>(after.data());
    CHECK(q.History.serial == p.History.serial && q.History.deaths == p.History.deaths + 1);
    CHECK(q.Lives()[last - 1].Death == 4723 && q.History.count == 0 && q.Watch.count == 0);
    CheckFrame(q, last);
    const Bytes stopped = Capture();
    SaveFile("extinct.bin", stopped);
    CHECK(StartSea(71029) == 1 && StepSea(INT_MAX) == 0 && Capture() == stopped);
    CHECK(StepSea(48) == 0 && SeaExtinct() && Observe() == after);
    std::printf("Wild 71029 last death #%d at tick 4723, no replacement founders\n", last);
}

// Checkpoint test writer for this build only. Recompute the checksum when
// probing validation behind the integrity check or preparing a boundary.
struct Charts
{
    int Era, Deepest, Count, Spacing, Recent, Events;
    double Founders[5];
    double Series[2048][24], Tail[256][24];
    int Notices[32][3];
};

Packet& Header(Bytes& data)
{
    return *reinterpret_cast<Packet*>(data.data() + sizeof(Charts));
}

void Seal(Bytes& data)
{
    unsigned hash = 2166136261u;
    const size_t payload = data.size() - sizeof hash;
    for (size_t i = 0; i < payload; ++i) hash = (hash ^ data[i]) * 16777619u;
    std::memcpy(data.data() + payload, &hash, sizeof hash);
}

void Validation()
{
    CHECK(StartSea(91638) == 1 && StepSea(9600) == 1);
    auto valid = Capture();
    const int bytes = int(valid.size());
    CHECK(valid.size() == sizeof(Charts) + ObservationBytes(0) + sizeof(unsigned));
    CHECK(Header(valid).Schema == DeepTime::Version);
    const int serial = Header(valid).History.serial;
    CHECK(StepSea(-1) < 0 && !CaptureSea(nullptr, bytes) && !LoadSea(nullptr, bytes));
    CHECK(!CaptureSea(valid.data(), bytes - 1) && !CaptureSea(valid.data(), bytes + 1));
    for (int size : {-1, 0, 1, bytes - 1, bytes + 1, INT_MAX})
        CHECK(!LoadSea(valid.data(), size));

    auto all = Observe();
    for (int from : {INT_MIN, -1, serial + 1, INT_MAX})
    {
        CHECK(!ObservationBytes(from));
        CHECK(!ObserveSea(from, all.data(), 0));
        CHECK(!ObserveSea(from, all.data(), int(all.size())));
    }
    CHECK(!ObserveSea(0, nullptr, int(all.size())));
    CHECK(!ObserveSea(0, all.data(), int(all.size()) - 1));
    CHECK(!ObserveSea(0, all.data(), int(all.size()) + 1));
    CHECK(Observe() == all);

    auto corrupt = valid;
    disturb_memory(Header(corrupt).Context());
    CHECK(valid != corrupt && !LoadSea(corrupt.data(), bytes));
    for (size_t i : {size_t(0), sizeof(Charts), valid.size() - 5, valid.size() - 1})
    {
        corrupt = valid;
        corrupt[i] ^= 1;
        CHECK(!LoadSea(corrupt.data(), bytes));
    }

    auto reject = [&](auto modify)
    {
        corrupt = valid;
        modify(Header(corrupt));
        Seal(corrupt);
        CHECK(!LoadSea(corrupt.data(), bytes));
    };
    reject([](Packet& p) { p.History.serial = INT_MAX; });
    reject([](Packet& p) { p.History.serial = -1; });
    reject([](Packet& p) { p.ContextBytes = UINT_MAX; });
    reject([](Packet& p) { --p.Schema; });
    reject([](Packet& p) { ++p.Seed; });
    reject([](Packet& p) { ++p.Start; });
    reject([](Packet& p) { p.History.count = LL_LIVES_SLOTS + 1; });
    reject([](Packet& p) { p.History.total = -1; });
    reject([](Packet& p) { p.History.localLessons = INT_MAX; });
    reject([](Packet& p) { p.Watch.ids[0] = 0; });
    reject([](Packet& p) { p.Lives()[p.Watch.ids[0] - 1].Gene[0] = 0; });
    reject([](Packet& p) { p.Lives()[30].Parent = 31; });
    reject([](Packet& p) { p.Lives()[0].Root = 0; });
    reject([](Packet& p) { p.Lives()[0].Death = INT_MAX; });
    CHECK(Capture() == valid && Observe() == all);
    CHECK(StepSea(1) == 1 && SeaTick() == 9601);
    std::puts("Malformed lengths, hidden memory, counters, metadata and ledger rejected without replacing the sea");
}

Bytes Boundary(int tick, int serial)
{
    CHECK(tick >= 2 && serial >= 30);
    CHECK(StartSea(306) == 1 && StepSea(2) == 1);
    auto data = Capture();
    CHECK(Header(data).History.serial == 30);
    data.resize(data.size() + (serial - 30) * sizeof(Life));
    auto& charts = *reinterpret_cast<Charts*>(data.data());
    charts.Deepest = serial == 30 ? 1 : 2;
    while (tick / charts.Spacing >= 2048) charts.Spacing *= 2;
    charts.Count = tick / charts.Spacing + 1;
    charts.Recent = tick / 64 + 1;
    for (int i = 0; i < charts.Count; ++i) charts.Series[i][0] = i * charts.Spacing;
    for (int i = std::max(0, charts.Recent - 256); i < charts.Recent; ++i)
        charts.Tail[i % 256][0] = i * 64;

    auto& p = Header(data);
    auto& h = p.History;
    p.Start = tick;
    h.tick = tick;
    p.Watch.serial = serial;
    h.serial = serial;
    h.generation = charts.Deepest;
    h.births = serial - 30;
    h.deaths = serial - 30;
    prepare_boundary(p.Context(), tick, serial, h.generation);

    // Fabricate only closed records, preserving all 30 real living IDs.
    Life row = p.Lives()[0];
    row.Parent = 1;
    row.Gen = 2;
    row.Birth = 1;
    row.Entered = 1;
    row.Death = 2;
    std::fill(p.Lives() + 30, p.Lives() + serial, row);
    Seal(data);
    return data;
}

void Growth(int serial)
{
    Load(Boundary(2, serial));
    const int bytes = SeaBytes();
    CHECK(StepSea(1) == 1);
    const Bytes full = Observe();
    const auto& p = *reinterpret_cast<const Packet*>(full.data());
    CHECK(p.History.serial == serial + 2 && p.History.count == 32);
    CHECK(p.Lives()[serial].Entered == 3 && p.Lives()[serial + 1].Entered == 3);
    CHECK(SeaBytes() == bytes + 2 * int(sizeof(Life)));
    if (serial > 240000) CHECK(SeaBytes() > 24 * 1024 * 1024 && ObservationBytes(0) > 24 * 1024 * 1024);
    CheckSuffix(full, 1023);
    CheckSuffix(full, serial);
    CheckSuffix(full, serial + 2);
    CHECK(!Decision(serial + 1).ordinal && !Decision(serial + 2).ordinal);
    const auto saved = Capture();
    CHECK(StepSea(960) == 1);
    const auto continued = Capture();
    CHECK(StartSea(123) == 1);
    Load(saved);
    CHECK(Observe() == full);
    CHECK(StepSea(960) == 1 && Capture() == continued);
    Load(continued);
    std::printf("Synthetic ledger %d -> %d, checkpoint %zu bytes, exact continuation\n",
        serial, p.History.serial, saved.size());
}

void ClockBoundaries()
{
    for (int tick : {131072, 9676800, 16777216, 2000000000})
    {
        Load(Boundary(tick - 1, 30));
        CHECK(StepSea(1) == (tick == 2000000000 ? 0 : 1));
        CHECK(SeaTick() == tick && !SeaExtinct());
        const auto saved = Capture();
        const auto frame = Observe();
        CheckFrame(*reinterpret_cast<const Packet*>(frame.data()));
        Load(saved);
        if (tick < 2000000000)
        {
            CHECK(StepSea(1) == 1 && SeaTick() == tick + 1);
            Load(Capture());
        }
        else
        {
            CHECK(StepSea(INT_MAX) == 0 && Capture() == saved);
            Load(Boundary(tick - 1, 30));
            CHECK(StepSea(INT_MAX) == 0 && Capture() == saved);
        }
        std::printf("Synthetic clock %d, %s\n", tick, tick == 2000000000 ? "safe stop" : "crossed");
    }
    auto exhausted = Boundary(2, 30);
    exhaust_events(Header(exhausted).Context());
    Seal(exhausted);
    Load(exhausted);
    CHECK(StepSea(1) == 0 && !SeaExtinct() && Capture() == exhausted);

    exhausted = Boundary(2, 30);
    Header(exhausted).History.total = INT_MAX;
    Seal(exhausted);
    Load(exhausted);
    CHECK(StepSea(1) == 0 && !SeaExtinct() && Capture() == exhausted);
    std::puts("Synthetic event and history cursors stopped before overflow");
}

void OrdinaryGrowth()
{
    CHECK(StartSea(91638) == 1 && StepSea(131071) == 1);
    const auto before = Capture();
    const auto full = Observe();
    const auto& p = *reinterpret_cast<const Packet*>(full.data());
    std::printf("Wild 91638 tick %d, %d lives, %d deaths, %zu checkpoint bytes\n",
        p.Start, p.History.serial, p.History.deaths, before.size());
    CHECK(p.History.serial > 1024);
    CheckFrame(p);
    CheckSuffix(full, 1023);
    CHECK(StepSea(961) == 1);
    const auto continued = Capture();
    Load(before);
    CHECK(StepSea(1) == 1 && SeaTick() == 131072);
    const auto thinned = Observe();
    CheckFrame(*reinterpret_cast<const Packet*>(thinned.data()));
    Load(Capture());
    CHECK(StepSea(960) == 1 && Capture() == continued);
    std::puts("Ordinary ledger growth and chart thinning passed");
}

int main(int argc, char** argv)
{
    CHECK(!SeaBytes() && !SeaExtinct() && !ObservationBytes(0));
    CHECK(StepSea(1) < 0);
    if (argc > 1 && !std::strcmp(argv[1], "growth"))
    {
        OrdinaryGrowth();
        return 0;
    }
    if (argc > 1)
    {
        Load(ReadFile("quiet.bin"));
        CHECK(StepSea(960) == 1 && Capture() == ReadFile("quiet-final.bin"));
        Load(ReadFile("busy.bin"));
        CHECK(StepSea(960) == 1 && Capture() == ReadFile("busy-final.bin"));
        const auto stopped = ReadFile("extinct.bin");
        Load(stopped);
        CHECK(SeaExtinct() && StepSea(960) == 0 && Capture() == stopped);
        std::puts("Cold continuation and permanent extinction passed");
        return 0;
    }
    std::printf("Packet %zu, context %u, life %zu bytes\n", sizeof(Packet), ll_size(), sizeof(Life));
    Decisions();
    Control(91932, 3813859632u, "quiet.bin", "quiet-final.bin");
    Control(91638, 4226322384u, "busy.bin", "busy-final.bin");
    Extinction();
    Validation();
    Growth(199999);
    Growth(245759);
    ClockBoundaries();
    return 0;
}
