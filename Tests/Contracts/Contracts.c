#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "LumenCore.h"
#include "LumeLives.h"
#include "LumeInquiry.h"
#include "LumeFaces.h"
#include "LumeBlueprint.h"
#include "LumeFlow.h"
#include "LumeFooting.h"
#include "LumeRenewal.h"

// Public headers only. Compile the same caller as C11 and C++17 against
// the C library. The offsets and FNV-1a projections were measured against
// v12.9 (9d9700c0d2064f18b799a2eddd098f0e7513a37a) on MSVC x64.
#ifdef __cplusplus
#include <type_traits>
#define ABI_TYPE(T) (std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T> && alignof(T) == 4)
#define ABI_ASSERT static_assert
#else
#define ABI_TYPE(T) (_Alignof(T) == 4)
#define ABI_ASSERT _Static_assert
#endif
#define LAYOUT(T, bytes, a, x, b, y) \
    ABI_ASSERT(ABI_TYPE(T) && sizeof(T) == bytes && offsetof(T, a) == x && offsetof(T, b) == y, \
               #T " layout changed at " #a " or " #b)

LAYOUT(LLActor, 404, motor, 172, trail, 260);
LAYOUT(LLMind, 2020, previous, 132, motorWeights, 1852);
LAYOUT(LLPicture, 178180, actors, 72, materials, 107336);
LAYOUT(LLPicture, 178180, beats, 160260, remains, 174596);
LAYOUT(LLMaterials, 52912, pieces, 176, visits, 41648);
LAYOUT(LLHistory, 53660, marks, 88, events, 35228);
LAYOUT(LLPerson, 136, firstMeal, 36, teachers, 40);
LAYOUT(LLMemory, 36, root, 20, x, 28);
LAYOUT(LLEntry, 100, gene, 28, shore, 72);
LAYOUT(LLLifeWatch, 1032, serial, 4, ids, 8);
LAYOUT(LL6Layout, 48, trialBytes, 12, decisionTicks, 44);
LAYOUT(LL6Trial, 876, decision, 44, moment, 472);
LAYOUT(LLSocialView, 460, peers, 24, input, 412);
LAYOUT(LLFaceHistory, 25464, count, 20, peers, 24);
LAYOUT(LLShoreScope, 24, tick, 16, complete, 20);
LAYOUT(LLShoreBody, 416, grip, 52, pair, 160);
LAYOUT(LLShoreTick, 50228, meal, 4144, effort, 45108);
LAYOUT(LLBlueprintPickup, 420, shaft, 60, comparison, 264);
LAYOUT(LLFlowTick, 38468, masked, 64, move, 68);
LAYOUT(LLFootingTick, 96552, actor, 40, bearing, 78888);
LAYOUT(LLRenewalTick, 70188, link, 24620, shade, 56876);
LAYOUT(LLTasteFrame, 17180, food, 28, actors, 8988);
LAYOUT(LLTasteTick, 21788, meals, 24, meal, 28);

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Contract failed at line %d: %s\n", __LINE__, #condition); \
        exit(1); \
    } \
} while (0)

// Deterministic fingerprints of the public projections. Test mutability
// independently by comparing the entire input buffers, including sidecars.
static unsigned append(unsigned hash, const void *record, size_t bytes) {
    const unsigned char *p = (const unsigned char *)record;
    for (size_t i = 0; i < bytes; ++i)
        hash = (hash ^ p[i]) * 16777619u;
    return hash;
}

static LLPicture picture;
static LLHistory notes, savedNotes;
static LLTasteFrame taste;

static unsigned observe(void *world, unsigned rule) {
    enum { MAP_BYTES = 181 * 118 };
    unsigned char map[MAP_BYTES + 2] = {0};
    map[0] = map[MAP_BYTES + 1] = 0xa5;
    ll_map(world, map + 1);
    CHECK(map[0] == 0xa5 && map[MAP_BYTES + 1] == 0xa5);
    unsigned hash = append(2166136261u, map + 1, MAP_BYTES);

    // Normalise untouched capacity before comparing fixed-size snapshots.
    memset(&picture, 0, sizeof picture);
    ll_view(world, &picture);
    CHECK(picture.tick == notes.tick && picture.count == notes.count);
    CHECK(picture.count > 0 && picture.count <= LL_LIVES_SLOTS);
    CHECK(ll_rules(world) == rule && ll_valid(world));
    CHECK(ll_bytes(world) == world);
    CHECK((const unsigned char *)ll_materials(world) == ll_bytes(world) + 2554168);
    CHECK(!memcmp(ll_materials(world), &picture.materials, sizeof picture.materials));
    hash = append(hash, &picture, sizeof picture);

    int decisions = 0;
    for (int i = 0; i < picture.count; ++i) {
        const LLActor *actor = &picture.actors[i];
        LLMind mind;
        CHECK(notes.people[i].id == actor->id);
        CHECK(ll_mind(world, actor->id, &mind) == (actor->decisions > 0));
        if (actor->decisions) {
            CHECK(mind.tick <= picture.tick && picture.tick - mind.tick < 6);
            hash = append(hash, &mind, sizeof mind);
            ++decisions;
        }
        if (rule == LL_RULE_SOCIAL) {
            LLSocialView peer;
            CHECK(ll_social(world, actor->id, &peer));
            CHECK(peer.version == LL_SOCIAL_ABI && peer.tick == picture.tick);
            CHECK(!memcmp(peer.preference, actor->prob, sizeof peer.preference));
            hash = append(hash, &peer, sizeof peer);
        }
        if (rule == LL_RULE_WORKING_SHORE_V2 || rule == LL_RULE_TASTE) {
            LLShoreBody body;
            LLShoreGrip grip;
            CHECK(ll_shore_body(world, actor->id, &body) && body.scope.complete);
            CHECK(ll_shore_grip(world, actor->id, &grip));
            CHECK(!memcmp(&grip, &body.grip, sizeof grip));
            hash = append(hash, &body, sizeof body);
        }
        if (rule == LL_RULE_TASTE) {
            LLBlueprintBody pose;
            LLBlueprintBirth birth;
            CHECK(ll_blueprint_body(world, actor->id, &pose) && pose.scope.complete);
            CHECK(ll_blueprint_birth(world, actor->id, &birth));
            CHECK(pose.birth == birth.birth && pose.scope.tick == picture.tick);
            hash = append(hash, &pose, sizeof pose);
            hash = append(hash, &birth, sizeof birth);
        }
    }
    CHECK(decisions > 0);
    if (rule == LL_RULE_TASTE) {
        CHECK(ll_taste_frame(world, &taste));
        CHECK(taste.count == picture.count && taste.numFood == picture.numFood);
        for (int i = 0; i < taste.count; ++i)
            CHECK(taste.actors[i].id == picture.actors[i].id);
        hash = append(hash, &taste, sizeof taste);
    }
    return hash;
}

static void check_reads(void *world, void *copy, unsigned seed, unsigned rule, int tick,
                        unsigned expected) {
    CHECK(ll_init_rules(world, seed, rule));
    ll_history_init(world, &notes);
    memcpy(copy, world, ll_size());
    // At genesis actor 1 has no decision. A missing social ID has a
    // different failure contract, even on a world with social memory.
    LLMind mind, untouched;
    memset(&untouched, 0xa5, sizeof untouched);
    memcpy(&mind, &untouched, sizeof mind);
    CHECK(!ll_mind(world, 1, &mind) && !memcmp(&mind, &untouched, sizeof mind));
    LLSocialView missing;
    memset(&missing, 0xa5, sizeof missing);
    CHECK(!ll_social(world, 0, &missing));
    static const unsigned char empty[sizeof missing] = {0};
    CHECK(!memcmp(&missing, empty, sizeof missing));
    CHECK(!memcmp(world, copy, ll_size()));
    ll_history_step(world, &notes, tick);
    CHECK(ll_tick(world) == tick);
    memcpy(copy, world, ll_size());
    memcpy(&savedNotes, &notes, sizeof notes);

    unsigned hash = observe(world, rule);
    CHECK(!memcmp(world, copy, ll_size()) && !memcmp(&notes, &savedNotes, sizeof notes));
    printf("seed=%u rule=%u tick=%d projection=%08x\n", seed, rule, tick, hash);
    CHECK(hash == expected);

    // Check that a read has not changed the next decision through shared scratch.
    ll_history_step(world, &notes, 6);
    ll_history_step(copy, &savedNotes, 6);
    CHECK(!memcmp(world, copy, ll_size()) && !memcmp(&notes, &savedNotes, sizeof notes));
}

static void check_rejected_lesson(void *copy) {
    // This valid request names a nonexistent lesson at tick one.
    ll_init_shore(copy, 306);
    ll_history_init(copy, &notes);
    LL6Trial trial;
    LL6Key key = {306, 1, 1, 1, 1, 2, notes.total + 1};
    CHECK(ll6_start(copy, &notes, &trial, key, LL6_KEEP));
    CHECK(!ll6_step(copy, &notes, &trial));
    CHECK(ll_tick(copy) == 1 && notes.tick == 1 && trial.moment.tick == 1);
}

int main(void) {
    const LL6Layout layout = ll6_layout();
    CHECK(ll_size() == 2837384 && ll_state_size() == 2607084);
    CHECK(layout.version == LL6_ABI && layout.bytes == sizeof layout);
    CHECK(layout.contextBytes == ll_size() && layout.trialBytes == sizeof(LL6Trial));
    CHECK(layout.ticksPerSecond == 16 && layout.decisionTicks == 6);
    void *world = malloc(ll_size());
    void *copy = malloc(ll_size());
    CHECK(world && copy);
    check_reads(world, copy, 306, LL_RULE_SHORE, 277, 0xb2aaf103u);
    check_reads(world, copy, 709, LL_RULE_SOCIAL, 1744, 0x68027cb0u);
    check_reads(world, copy, 91932, LL_RULE_WORKING_SHORE_V2, 9600, 0x0f6b6d30u);
    check_reads(world, copy, 71038, LL_RULE_TASTE, 1002, 0x4a94262fu);
    check_rejected_lesson(copy);
    free(copy);
    free(world);
    puts("PASS public layout, snapshots, read isolation and failed lesson boundary");
    return 0;
}
