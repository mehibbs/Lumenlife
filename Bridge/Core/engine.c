// Lumenlife. Deterministic 16 Hz simulation. All persistent state is one flat,
// pointer-free object so a replay bookmark is an exact byte copy.
// TEST markers name observation points in disposable test copies. Keep each
// unique and on the same side of the operation when editing a phase.
typedef unsigned int uint;
typedef unsigned char byte;
#ifdef LL_DESKTOP
#include <stddef.h>
#include <math.h>
#include <string.h>
#include "food_yield.h"
typedef size_t usize;
#define __builtin_fabsf fabsf
#define __builtin_sqrtf sqrtf
#define API(name) static
#define OFF(t, m) offsetof(t,m)
#else
typedef __SIZE_TYPE__ usize;
#define API(name) __attribute__((export_name(#name)))
#define OFF(t, m) __builtin_offsetof(t,m)
#endif
#include "material_types.h"
#define MAX 256
#define FOOD 320
#define LOG 384
#define PATH 32
#define HZ 16
#define W 1800
#define H 1170
#define K 5
#define G 6
#define IN 32
#define HID 10
#define MOT 4
#define F (IN+HID)
#define DEPTH 4
#define ACT 6
#define EDGE 5
#define GW 181
#define GH 118
#define CELLS 150
#define PI 3.14159265f
#define TAU 6.28318531f

#ifndef LL_DESKTOP
void *memset(void *p, int v, usize n) {
    byte *a = p;
    for (usize i = 0; i < n; i++)
        a[i] = v;
    return p;
}
void *memcpy(void *p, const void *q, usize n) {
    byte *a = p;
    const byte *b = q;
    for (usize i = 0; i < n; i++)
        a[i] = b[i];
    return p;
}
#endif
static float mn(float a, float b) {
    return a < b ? a : b;
}
static float mx(float a, float b) {
    return a > b ? a : b;
}
static float limit(float a, float b, float c) {
    return mn(c, mx(a, b));
}
static float sq(float a) {
    return a * a;
}
static float root(float a) {
    return __builtin_sqrtf(a);
}
static float diff(float a) {
    if (a > PI)
        a -= TAU;
    if (a < -PI)
        a += TAU;
    return a;
}
static float sn(float x) {
    x = diff(x);
    float y = 1.27323954f * x - 0.405284735f * x * __builtin_fabsf(x);
    return y * (0.775f + 0.225f * __builtin_fabsf(y));
}
static float cs(float x) {
    return sn(x + 1.5707963f);
}
enum {
    START = 1,
    BORN,
    DIED,
    PAIR,
    DRAIN,
    TAUGHT,
    GIFT,
    TRUCE,
    LAND,
    ASHORE,
    EXTINCT,
    FEUD,
    BRANCH,
    BLOOM,
    SANCTUARY,
    BLIGHT,
    LANDBORN
};
// Indices into the existing Mote arrays. The palm has its own controller.
enum {
    BODY_GENE_SPEED = 0,
    BODY_GENE_SENSES = 1,
    BODY_GENE_SIZE = 2,
    BODY_GENE_LEARNING = 3,
    BODY_GENE_IMITATION = 4,
    BODY_GENE_FOOTING = 5
};
enum { MOVE_MOTOR_TURN = 0, MOVE_MOTOR_PACE = 1, MOVE_MOTOR_EXCHANGE = 2 };

enum { LIGHT_EMPTY = 0, LIGHT_SINGLE = 1, LIGHT_PEARL = 2 };
// The light pool stores resource types. Gain records also include transfers.
#ifndef LL_DESKTOP
enum { LL6_SOLO = 1, LL6_PAIR = 2, LL6_DRAIN = 3 };
#endif
enum { GRID_COLUMNS = 15, GRID_ROWS = 10, GRID_SPACING = 120 };
_Static_assert(CELLS == GRID_COLUMNS * GRID_ROWS, "Contact grid storage");

// Birth and scheduling dates count ticks. Light lifetimes are whole seconds.
enum {
    RAIN_PERIOD_TICKS = 116 * HZ,
    SINGLE_LIFETIME_SECONDS = 86,
    PEARL_LIFETIME_SECONDS = 112,
    BREED_INTERVAL_TICKS = 24 * HZ,
    REPOPULATE_DELAY_TICKS = 3 * HZ
};
enum { ENERGY_CAP = 122, BREED_THRESHOLD = 99, BIRTH_COST = 48, NEWBORN_ENERGY = 46 };

#define MAX_ZONES 4
typedef struct {
    int type, start, end;
    float x, y;
} Zone;
typedef struct {
    int id;
    float value;
} Trust;
typedef struct {
    float x, y;
    int type, birth;
} Light;
enum { PALM_INPUTS = 22 /* TEST:extra-palm-inputs */, PALM_AXES = 3 };
typedef struct {
    float policy[PALM_AXES][PALM_INPUTS], origin[PALM_AXES][PALM_INPUTS],
        elig[PALM_AXES][PALM_INPUTS];
    float shown[PALM_AXES], atBirth, now, distance, retained, local[8];
    int decisions;
} LLPalm;
typedef struct {
    int tick, type, a, ca, b, cb, detail;
    float x, y;
} Event;
typedef struct {
    int id, parent, clan, gen, birth, kids, lastKid, act, mentor, lessons, meals, joins, raids,
        gifts, shore, trailN;
    float x, y, vx, vy, energy, angle, stance, flash, hue, reward, baseline, alarm, credit, travel,
        ageLimit, uptake;
    float gene[G], parentGene[G];
    int run, ancestorClan;
    float ancestorHue, walkCycle;
    int walking, groundBorn;
    float prior[ACT], probs[ACT];
    Trust ties[EDGE];
    float trail[PATH][2];
    // The original neural block and everything through lightBirth keep the
    // previous save layout. Both recurrent and output weights now learn online.
    float hidden[HID][F], base[MOT][F], brain[MOT][F], elig[MOT][F];
    float value[F], trace[F], memory[HID], motor[MOT], shown[MOT];
    int think, target, light, cool, guard, breed, demo, did, arrival, landTicks;
    float steerX, steerY, show, boost, injury;
    float calls[4];
    int lightBirth;
    // Heritable initial weights, shared policy/value eligibility, and a small
    // tape of recent transitions. Row 0 holds the last decision, newest first.
    float bornHidden[HID][F], hiddenTrace[HID][F];
    float input[DEPTH][F], slope[DEPTH][HID];
    float neural[6];
    int holding;
    float grip, reach, power, assist, originReach, originPower;
    LLPalm palm;
} Mote;
typedef struct {
    int tick, n, serial, epoch, births, deaths, joins, raids, gifts, lessons, record, logN,
        firstLand, wipe;
    uint rng;
    float rain;
    Mote life[MAX];
    Light lights[FOOD];
    Event events[LOG];
    float fertility[96];
    float traces[2][60 * 39];
    int charges, recharge;
    Zone zones[MAX_ZONES];
    LLMaterials materials;
    int handControl;
} World;
#ifdef LL_DESKTOP
// Each PIE session owns its simulation. All calls run on the game thread.
// Temporary spatial grid heads and perception scratch space rebuild each tick.
// Sidecar keeps the historic World byte layout intact. Checkpoints copy
// everything, including pursuit observations, reserves and food remains.
enum { TIDE_FANG, TIDE_PLATE, TIDE_VEIL, TIDE_BURST, TIDE_ROT, TIDE_GENES };
typedef struct {
    float genes[TIDE_GENES], fatigue, effort;
    int pursuits, scavenges, drainer;
    float gathered, stolen, recycled;
    int track, start, along;
    float initialRange, lastRange;
} TideBody;
typedef struct {
    LLRemains body;
    int tick;
    float mass;
} TideFall;
typedef struct {
    int wild, head, count, falls;
    TideBody bodies[MAX];
    LLBeat beats[LL_BEATS];
    TideFall fall[LL_REMAINS];
} Tide;
// A wild 9.0 sea keeps the extra inputs and their readout alongside the
// original animal. This leaves both historical state formats intact.
typedef struct {
    LLSocialMemory peers[LL_SOCIAL_SLOTS];
    int decision, neighbour;
    float input[LL_SOCIAL_INPUTS], drive[MOT];
    float brain[MOT][LL_SOCIAL_INPUTS], base[MOT][LL_SOCIAL_INPUTS], elig[MOT][LL_SOCIAL_INPUTS];
    float value[LL_SOCIAL_INPUTS], trace[LL_SOCIAL_INPUTS];
} SocialBody;
// Rule 112 and social memory are mutually exclusive. Keep the discriminator
// outside the union and preserve the complete pre-112 checkpoint layout.
typedef struct {
    uint version;
    LLFoodBook book;
    LLFoodTag tags[FOOD];
    LLTasteActor actors[MAX];
} TasteState;
typedef struct {
    int enabled;
    union {
        SocialBody bodies[MAX];
        TasteState taste;
    };
} SocialState;
_Static_assert(sizeof(TasteState) <= sizeof(SocialBody) * MAX, "Taste storage budget");
_Static_assert(offsetof(SocialState, bodies) == sizeof(int) &&
                   sizeof(SocialState) == sizeof(int) + sizeof(SocialBody) * MAX,
               "Social layout");
// Working Shore state, separate from the historical hashes. Pair keys
// belong to living slots. Allocation counters belong to fixed light slots.
// Require every disabled byte to be zero.
typedef struct {
    uint rules;
    byte pair[MAX];
    uint generation[FOOD];
    float bias[MAX]; // appended after the complete rule 100 checkpoint prefix
} ShoreState;
static int shore_v2(uint rules) {
    return rules == LL_RULE_WORKING_SHORE_V2 || rules == LL_RULE_SHORE_FIXED ||
           rules == LL_RULE_SHORE_MARKER;
}
static int footing_rule(uint rules) {
    return rules == LL_RULE_FOOTING || rules == LL_RULE_FOOTING_FLOW;
}
static int flow_rule(uint rules) {
    return rules == LL_RULE_FLOW || rules == LL_RULE_FLOW_CURRENT ||
           rules == LL_RULE_FLOW_UNTOUCHED || rules == LL_RULE_FOOTING_FLOW;
}
static int blueprint_rule(uint rules) {
    return rules == LL_RULE_BLUEPRINT || rules == LL_RULE_BLUEPRINT_FIXED ||
           rules == LL_RULE_BLUEPRINT_MARKER || rules == LL_RULE_TASTE;
}
static int shore_rule(uint rules) {
    return rules == LL_RULE_WORKING_SHORE_V1 || shore_v2(rules) || flow_rule(rules) ||
           rules == LL_RULE_FOOTING || rules == LL_RULE_RENEWAL || blueprint_rule(rules);
}
static int shore_disabled(const ShoreState *state) {
    static const ShoreState empty = {0};
    return !memcmp(state, &empty, sizeof empty);
}
// One immutable instruction per occupied slot. The era is shared by all
// living actors. Pair, terminal and operation ordinal are fixed at 1, 1, 0.
typedef struct {
    int id, origin, parentOrigin;
    signed char inherited, delta, units;
    byte reserved;
} BlueprintGene;
typedef struct {
    uint version, rules;
    BlueprintGene gene[MAX];
} BlueprintState;
_Static_assert(sizeof(BlueprintGene) == 16 && sizeof(BlueprintState) == 8 + 16 * MAX,
               "Canonical blueprint bytes");
typedef struct {
    World state;
    byte terrain[GW * GH];
    uint seed;
    int pioneer;
    int livingShore;
    Tide tide;
    SocialState social;
    ShoreState shore;
    BlueprintState blueprint;
} LLContext;
static LLContext *activeContext;
static LLShoreTick *shoreRecord;
static LLFlowTick *flowRecord;
static const LLFlowOmit *flowOmit;
// Observation on one disposable step. Never retained by the checkpoint.
typedef struct {
    LLBlueprintPickup *out;
    int reed;
    const LLBlueprintSwap *swap;
} BlueprintProbe;
static BlueprintProbe *blueprintProbe;
static void blueprint_measure(const Mote *a);
#define s (activeContext->state)
#define topo (activeContext->terrain)
#else
static World s;
static byte topo[GW * GH];
#endif
static int bodyHead[CELLS], lightHead[CELLS], bodyNext[MAX], lightNext[FOOD];
static uint hash(uint k) {
    k ^= k >> 16;
    k *= 0x7feb352d;
    k ^= k >> 15;
    k *= 0x846ca68b;
    k ^= k >> 16;
    return k;
}
static float rnd(void) {
    s.rng += 0x9e3779b9;
    return (hash(s.rng) >> 8) * (1.f / 16777216.f);
}
static float noise(void) {
    return (rnd() + rnd() + rnd() - 1.5f) * 2;
}
static int pick(int n) {
    return (int)(rnd() * n);
}
static float d2(float x, float y, float u, float v) {
    return sq(x - u) + sq(y - v);
}
static int grid(float x, float y) {
    // World units. The last row stops at the bottom of the 1170-unit sea.
    return (int)limit(x / GRID_SPACING, 0, GRID_COLUMNS - 1) +
           GRID_COLUMNS * (int)limit(y / GRID_SPACING, 0, GRID_ROWS - 1);
}
static void record(int type, Mote *a, Mote *b, int detail) {
#ifdef LL_DESKTOP
    if (type == ASHORE && a && !activeContext->pioneer)
        activeContext->pioneer = a->id;
#endif
    Event *e = &s.events[s.logN++ % LOG];
    *e = (Event){s.tick,          type,   a ? a->id : 0,    a ? a->clan : 0, b ? b->id : 0,
                 b ? b->clan : 0, detail, a ? a->x : W / 2, a ? a->y : H / 2};
}
// A smooth height field shared with the renderer. Water recedes over several minutes.
static void geography(uint seed) {
    for (int y = 0; y < GH; y++)
        for (int x = 0; x < GW; x++) {
            float h = 0, amp = 0.58f;
            for (int l = 0; l < 5; l++, amp *= 0.55f) {
                float v = (float)(1 << l) / 44, fx = x * v + 0.43f, fy = y * v + 0.23f;
                int ix = (int)fx, iy = (int)fy;
                fx -= ix;
                fy -= iy;
                fx *= fx * (3 - 2 * fx);
                fy *= fy * (3 - 2 * fy);
                uint b = seed + ix + iy * 401 + l * 38717;
                float f = (1 - fy) * ((1 - fx) * (hash(b) >> 16) + fx * (hash(b + 1) >> 16)) +
                          fy * ((1 - fx) * (hash(b + 401) >> 16) + fx * (hash(b + 402) >> 16));
                h += amp * (f / 65536.f - .5f);
            }
            topo[x + GW * y] = (byte)limit(124 + h * 305, 0, 255);
        }
}
#ifdef LL_DESKTOP
// Reference mode never diverges from 3.0. The optional ecology begins one tick
// after the confirmed landing, so all creatures change medium rules together.
static int frontier(void) {
    return activeContext->livingShore && s.firstLand && s.tick > s.firstLand;
}
static float shoreBlend(void) {
    return frontier() ? mn(1.f, (s.tick - s.firstLand) / (float)HZ) : 0.f;
}
#else
static int frontier(void) {
    return 0;
}
static float shoreBlend(void) {
    return 0;
}
#endif
#include "tides.h"
static int maturity(Mote *a) {
    return (int)((23 + 13 * a->gene[BODY_GENE_SIZE]) * HZ);
}
static float rBody(Mote *a) {
    return (7.4f + 9 * a->gene[BODY_GENE_SIZE]) *
           (.65f + .35f * mn(1, (float)(s.tick - a->birth) / maturity(a)));
}
static int slot(Mote *a) {
    return (int)(a - s.life);
}
#ifdef LL_DESKTOP
// Key the draw by birth identity, never by compacted slot, current tick,
// rule or state of the learner. Marker and functional copies use the
// same draw on matched paths. This stream cannot consume a world draw.
static uint shore_birth_key(const LLContext *ctx, const Mote *a) {
    uint key = hash(ctx->seed ^ 0x8c6739d5u);
    key = hash(key ^ (uint)ctx->state.epoch);
    return hash(hash(key ^ (uint)a->parent) ^ (uint)a->id);
}
static float shore_mutation(uint key, int parent) {
    // Symmetric 24-bit founder distribution. A child can change by at most
    // one eighth of a unit, reflected at the bounds to avoid a pile-up.
    float draw = ((int)(key >> 8) * 2 - 16777215) * (1.f / 16777216.f);
    return parent ? .125f * draw : draw;
}
// Shared anatomy stream GRW/1. Neither the selected arm nor the ordinary
// generator enters the key. The last mix is operation ordinal zero.
static uint blueprint_key(const LLContext *ctx, const Mote *a) {
    if (!a->parent || ctx->shore.rules == LL_RULE_BLUEPRINT_FIXED)
        return 0;
    uint key = hash(ctx->seed ^ 0x47525701u);
    key = hash(key ^ (uint)ctx->state.epoch);
    key = hash(key ^ (uint)a->parent);
    return hash(hash(key ^ (uint)a->id));
}
static BlueprintGene blueprint_gene(const LLContext *ctx, const Mote *a, int origin,
                                    int inherited) {
    int delta = 0;
    if (a->parent && ctx->shore.rules != LL_RULE_BLUEPRINT_FIXED) {
        uint draw = blueprint_key(ctx, a) & 15u;
        delta = draw == 0 ? -1 : draw == 1 ? 1 : 0;
    }
    int next = inherited + delta;
    if (next > LL_BLUEPRINT_LIMIT || next < -LL_BLUEPRINT_LIMIT)
        next = inherited - delta;
    return (BlueprintGene){a->id,
                           (!a->parent || delta) ? a->id : origin,
                           origin,
                           (signed char)inherited,
                           (signed char)delta,
                           (signed char)next,
                           0};
}
static int blueprint_applied(const LLContext *ctx, int i) {
    return ctx->shore.rules == LL_RULE_BLUEPRINT || ctx->shore.rules == LL_RULE_TASTE
               ? ctx->blueprint.gene[i].units
               : 0;
}
static int blueprint_valid(const LLContext *ctx) {
    static const BlueprintState empty = {0};
    const BlueprintState *b = &ctx->blueprint;
    uint rules = ctx->shore.rules;
    if (!blueprint_rule(rules))
        return !memcmp(b, &empty, sizeof empty);
    const World *w = &ctx->state;
    if (b->version != LL_BLUEPRINT_ABI || b->rules != rules || w->n < 0 || w->n > MAX ||
        w->tick < 0 || w->tick > 2000000000 || w->epoch < 1 || w->epoch > w->tick + 1 ||
        w->serial < w->n || w->deaths != w->serial - w->n || ctx->livingShore != 1 ||
        ctx->tide.wild != 1 || ctx->social.enabled)
        return 0;
    if (memcmp(b->gene + w->n, empty.gene, (MAX - w->n) * sizeof(BlueprintGene)))
        return 0;
    for (int i = 0; i < w->n; i++) {
        const Mote *a = w->life + i;
        const BlueprintGene *g = b->gene + i;
        if (a->id < 1 || a->id > w->serial || a->parent < 0 || a->parent >= a->id ||
            a->birth < -24 * HZ || a->birth > w->tick || ctx->shore.pair[i] != 1 ||
            g->inherited < -LL_BLUEPRINT_LIMIT || g->inherited > LL_BLUEPRINT_LIMIT ||
            (rules == LL_RULE_BLUEPRINT_FIXED && g->inherited))
            return 0;
        if (!a->parent) {
            if (g->parentOrigin || g->inherited)
                return 0;
        } else {
            if (g->parentOrigin < 1 || g->parentOrigin > a->parent)
                return 0;
            // A dead parent's record lives in the ledger. While it is present,
            // also check the actual source of this transmission after compaction.
            for (int j = 0; j < w->n; j++)
                if (b->gene[j].id == a->parent) {
                    if (g->parentOrigin != b->gene[j].origin || g->inherited != b->gene[j].units)
                        return 0;
                    break;
                }
        }
        BlueprintGene expected = blueprint_gene(ctx, a, g->parentOrigin, g->inherited);
        if (memcmp(g, &expected, sizeof expected))
            return 0;
    }
    return 1;
}
static void shore_birth(Mote *a, Mote *parent) {
    ShoreState *state = &activeContext->shore;
    int i = slot(a);
    // V1 binds the front pair for life. V2 starts with no sensor reading.
    state->pair[i] = shore_v2(state->rules) ? 0 : 1;
    state->bias[i] = 0;
    if (blueprint_rule(state->rules)) {
        BlueprintGene *gene = activeContext->blueprint.gene;
        const BlueprintGene *source = parent ? gene + slot(parent) : NULL;
        gene[i] = blueprint_gene(activeContext, a, source ? source->origin : 0,
                                 source ? source->units : 0);
    }
    if (!shore_v2(state->rules) || state->rules == LL_RULE_SHORE_FIXED)
        return;
    float inherited = parent ? state->bias[slot(parent)] : 0;
    float value = inherited + shore_mutation(shore_birth_key(activeContext, a), a->parent);
    state->bias[i] = value > 1 ? 2 - value : value < -1 ? -2 - value : value;
}
static void shore_remove(int i, int last) {
    ShoreState *state = &activeContext->shore;
    state->pair[i] = state->pair[last];
    state->pair[last] = 0;
    state->bias[i] = state->bias[last];
    state->bias[last] = 0;
    if (blueprint_rule(state->rules)) {
        BlueprintGene *gene = activeContext->blueprint.gene;
        gene[i] = gene[last];
        gene[last] = (BlueprintGene){0};
    }
}
#endif
#ifdef LL_LAB
#include "../../Tests/Lab.h"
#endif
static void senseGrid(void) {
    memset(bodyHead, -1, sizeof bodyHead);
    memset(lightHead, -1, sizeof lightHead);
    for (int i = 0; i < s.n; i++) {
        Mote *a = &s.life[i];
        int cell = grid(a->x, a->y);
        bodyNext[i] = bodyHead[cell];
        bodyHead[cell] = i;
    }
    for (int i = 0; i < FOOD; i++)
        if (s.lights[i].type) {
            Light *p = &s.lights[i];
            int cell = grid(p->x, p->y);
            lightNext[i] = lightHead[cell];
            lightHead[cell] = i;
        }
}
/* TEST:before-habitat */
#include "habitat.h"
#include "night.h"
#ifdef LL_DESKTOP
/* TEST:before-wild */
#include "wild.h"
#include "taste.h"
#endif
/* TEST:before-signals */
#include "signals.h"
#include "traces.h"
/* TEST:light-declarations */
static void spawnLight(int type, float x, float y) {
    /* TEST:light-offered */
#ifdef LL_LAB
    if (lab.switching)
        return; // the lab offers a fixed, counterbalanced schedule
#endif
    /* TEST:before-light-search */
    // Draw the starting slot even in a full pool. Random coordinates are
    // drawn only for an accepted offer with no supplied location (x < 0).
    int i = pick(FOOD);
    for (int attempt = 0; attempt < FOOD; attempt++, i = (i + 1) % FOOD) {
        if (s.lights[i].type)
            continue;
        if (x < 0) {
            /* TEST:random-light */
            x = 32 + rnd() * (W - 64);
            y = 32 + rnd() * (H - 64);
            if (rnd() < .26f && !land(x, y)) {
                x = 32 + rnd() * (W - 64);
                y = 32 + rnd() * (H - 64);
            }
            habitat_site(&x, &y);
            /* TEST:light-site */
        }
        s.lights[i] = (Light){x, y, type, s.tick};
        /* TEST:light-added */
#ifdef LL_DESKTOP
        if (activeContext->shore.rules)
            activeContext->shore.generation[i]++;
        /* TEST:light-generation */
        if (activeContext->shore.rules == LL_RULE_TASTE)
            taste_arrive(i);
#endif
        return;
    }
    /* TEST:light-rejected */
}
#include "influence.h"
static float affinity(Mote *a, int id) {
    for (int i = 0; i < EDGE; i++)
        if (a->ties[i].id == id)
            return a->ties[i].value;
    return 0;
}
static void relate(Mote *a, Mote *b, float dv) {
    int j = 0;
    for (int i = 0; i < EDGE; i++) {
        if (a->ties[i].id == b->id) {
            j = i;
            break;
        }
        if (__builtin_fabsf(a->ties[i].value) < __builtin_fabsf(a->ties[j].value))
            j = i;
    }
    Trust *v = &a->ties[j];
    if (v->id != b->id)
        *v = (Trust){b->id, 0};
    float old = v->value;
    v->value = limit(old + dv, -1, 1);
    if (a->id < b->id) {
        if (old < .66f && v->value >= .66f)
            record(TRUCE, a, b, 0);
        if (old > -.66f && v->value <= -.66f)
            record(FEUD, a, b, 0);
    }
}
#ifdef LL_DESKTOP
#include "social.h"
#endif
/* TEST:before-brain */
#include "brain.h"
static void materials_sense(Mote *a, float *f);
/* TEST:before-palm */
#include "palm.h"
/* TEST:after-palm */

static void init_founder(Mote *founder) {
    // After 16 retries the last position stands, even if crowded. Each retry uses two draws.
    founder->birth -= pick(24 * HZ);
    founder->x = 55 + rnd() * (W - 110);
    founder->y = 46 + rnd() * (H - 92);
    for (int retry = 0; retry < 16; retry++) {
        int clear = 1;
        for (int j = 0; j < slot(founder); j++)
            if (d2(founder->x, founder->y, s.life[j].x, s.life[j].y) < 5400)
                clear = 0;
        if (clear)
            break;
        founder->x = 55 + rnd() * (W - 110);
        founder->y = 46 + rnd() * (H - 92);
    }
    founder->energy = 54 + 39 * rnd();
    founder->hue = 8 * noise();
    for (int i = 0; i < G; i++)
        founder->parentGene[i] = founder->gene[i] = .16f + .68f * rnd();
}

static void init_offspring(Mote *child, Mote *parent) {
    parent->lastKid = child->id;
    parent->kids++;
    parent->breed = s.tick + BREED_INTERVAL_TICKS;
    child->parent = parent->id;
    child->gen = parent->gen + 1;
    child->x = limit(parent->x + cs(child->angle) * 22, 26, W - 26);
    child->y = limit(parent->y + sn(child->angle) * 22, 26, H - 26);
    child->energy = NEWBORN_ENERGY;
    parent->energy -= BIRTH_COST;
    child->hue = limit(parent->hue + noise() * 3, -17, 17);
    float mutationScale = rnd() < .05f ? .19f : .044f;
    for (int i = 0; i < G; i++) {
        child->parentGene[i] = parent->gene[i];
        child->gene[i] = limit(parent->gene[i] + noise() * mutationScale, .025f, .975f);
    }
    // A large mutation can start a branch only if a palette slot is free.
    // Report the branch before the birth that established it.
    float geneDistanceSquared = 0;
    for (int i = 0; i < G; i++)
        geneDistanceSquared += sq(parent->gene[i] - child->gene[i]);
    if (geneDistanceSquared > .12f) {
        int occupiedClans = 0;
        for (int i = 0; i < s.n; i++)
            occupiedClans |= 1 << s.life[i].clan;
        for (int i = 0; i < K; i++)
            if (!(occupiedClans & (1 << i))) {
                child->clan = i;
                record(BRANCH, child, parent, 0);
                break;
            }
    }
    relate(child, parent, .39f);
    relate(parent, child, .39f);
    s.births++;
    record(BORN, child, parent, child->gen);
}

// The caller adds this slot to the population only after inheritance completes.
static void spawn(Mote *a, Mote *p, int clan) {
    memset(a, 0, sizeof *a);
    a->id = ++s.serial;
    a->clan = clan;
    a->gen = 1;
    a->act = 0;
    a->birth = s.tick;
    a->think = s.tick + pick(6);
    a->target = a->light = -1;
    a->angle = rnd() * TAU - PI;
    a->steerX = cs(a->angle);
    a->steerY = sn(a->angle);

    if (!p)
        init_founder(a);
    else
        init_offspring(a, p);

    a->ancestorClan = p ? p->clan : clan;
    a->ancestorHue = p ? p->hue : a->hue;
    a->groundBorn = a->walking = frontier() ? (dryArea(a) >= .74f) : land(a->x, a->y);
    a->stance = a->walking;
    if (p && a->groundBorn)
        record(LANDBORN, a, p, legs(a));
#ifdef LL_DESKTOP
    tide_birth(a, p);
    /* TEST:after-tide-birth */
    if (activeContext->shore.rules)
        shore_birth(a, p);
    if (activeContext->shore.rules == LL_RULE_TASTE)
        taste_birth(a, p);
    if (activeContext->social.enabled)
        social_birth(a, p);
#endif
    // Inherit in this order. The controller draws mutations before the lifespan draw.
    /* TEST:before-signals-birth */
    signals_birth(a, p);
    /* TEST:before-inherit */
    inherit(a, p);
    palm_inherit(a, p);
    /* TEST:after-inherit */
    if (a->gen > s.record)
        s.record = a->gen;
    /* TEST:generation-recorded */
    a->ageLimit = HZ * (138 + 68 * rnd() + a->gene[BODY_GENE_SIZE] * 32);
    /* TEST:age-assigned */
    a->breed = s.tick + mx(0, maturity(a) - (s.tick - a->birth));
    for (int j = 0; j < PATH; j++) {
        a->trail[j][0] = a->x;
        a->trail[j][1] = a->y;
    }
}

/* TEST:gain-definition */
static float gain(Mote *a, float amount, int kind, int partnerId) {
    amount = mn(amount, ENERGY_CAP - a->energy);
    if (amount <= 0)
        return 0;
    a->energy = mn(ENERGY_CAP, a->energy + amount);
    /* TEST:before-reward */
    a->reward += amount;
    a->flash = 1;
    a->demo = s.tick + HZ * 2;
    memcpy(a->shown, a->motor, sizeof a->shown);
    a->show = amount;
    if (s.materials.count)
        a->palm.shown[0] = a->grip;
    /* TEST:display-ready */
#ifdef LL_DESKTOP
    TideBody *v = tide_body(a);
    if (kind == LL6_DRAIN)
        v->stolen += amount;
    else if (kind == LL6_REMAINS)
        v->recycled += amount;
    else
        v->gathered += amount;
    if (watch6) {
        if (a->id == watch6->key.teacher) {
            LL6Gain *g = &watch6->lastGain;
            if (g->tick && s.tick - g->tick < 2 * HZ)
                g->replaced++;
            g->tick = s.tick;
            g->kind = kind;
            g->amount = amount;
            g->partner = partnerId;
            memcpy(g->shown, a->shown, sizeof a->shown);
            g->shown[MOT] = a->palm.shown[0];
        }
        if (a->id == watch6->key.pupil && s.tick >= watch6->key.tick && kind != LL6_DRAIN) {
            LL6Moment *m = &watch6->moment;
            m->food += amount;
            m->solo += kind == LL6_SOLO;
            m->paired += kind == LL6_PAIR;
        }
    }
#endif
#ifdef LL_LAB
    /* TEST:before-lab-gain */
    lab_gain(a, amount, kind);
    /* TEST:after-lab-gain */
#endif
    return amount;
}
/* TEST:after-gain-definition */
#ifdef LL_DESKTOP
static void tide_scavenge(Mote *a, float radius) {
    Tide *t = &activeContext->tide;
    for (int i = 0; i < t->falls; i++) {
        TideFall *fall = &t->fall[i];
        LLRemains *r = &fall->body;
        if (d2(a->x, a->y, r->x, r->y) >= sq(radius + .72f * r->radius))
            continue;
        TideBody *v = tide_body(a);
        float amount = gain(a, fall->mass * (.22f + .73f * v->genes[TIDE_ROT]), LL6_REMAINS, r->id);
        if (amount <= 0)
            return;
        /* TEST:remains-paid */
        tide_beat(LL_SCAVENGE, a, r->id, r->x, r->y, amount);
        v->scavenges++;
        tide_return(fall, fall->mass - amount);
        tide_clear(i);
        return;
    }
}
#endif
#include "materials.h"
#ifdef LL_DESKTOP
#include "working_shore.h"
#include "shore_flow.h"
_Static_assert(FOOD == LL_FLOW_LIGHTS && FOOD == REED_LIGHTS && HZ == 16, "Flow pool and expiry");
// Check identities after this tick's supply and decay, including a light
// first supplied on the contact tick. Loss or regrip ends the intervention.
static int flow_match(LLFlowMask *mask) {
    const LLFlowOmit *o = flowOmit;
    if (!o || s.epoch != o->scope.epoch || s.tick - o->scope.tick >= LL_SHORE_OUTCOME_TICKS ||
        o->reed.slot > s.materials.count)
        return 0;
    const LLFrond *p = s.materials.pieces + o->reed.slot - 1;
    const Light *l = s.lights + o->light.slot - 1;
    if (p->owner || p->born != o->reed.born || p->revision != o->revision ||
        p->grabTick != o->grabTick || l->type != LIGHT_SINGLE || l->birth != o->light.born ||
        activeContext->shore.generation[o->light.slot - 1] != o->light.generation)
        return 0;
    *mask = (LLFlowMask){o->light.slot, o->light.born, o->light.generation, o->reed.slot,
                         o->reed.born,  o->revision,   o->grabTick};
    return 1;
}
// Resolve a complete frozen batch before touching any light. Neither the
// old sensing grid nor any caller-owned records are inputs to the query.
static void drift_lights(void) {
    LLReedScene scene = {s.tick, NULL, NULL, activeContext, shore_light, shore_height};
    uint rules = activeContext->shore.rules;
    int mode = rules == LL_RULE_FLOW_CURRENT     ? FLOW_CURRENT
               : rules == LL_RULE_FLOW_UNTOUCHED ? FLOW_UNWORKED
                                                 : FLOW_ALL;
    LLFlowMask mask;
    int masked = flow_match(&mask);
    LLFlowBatch batch;
    if (!shore_flow(&scene, s.materials.pieces, s.materials.count, mode, masked ? &mask : NULL,
                    &batch))
        goto invalid;
    for (int i = 0; i < batch.stats.count; i++) {
        const LLFlowMove *m = batch.move + i;
        if ((i && m->light <= batch.move[i - 1].light) || !flow_current(&scene, m))
            goto invalid;
    }
    if (flowRecord) {
        const LLFlowStats *stats = &batch.stats;
        flowRecord->scope =
            (LLShoreScope){LL_FLOW_ABI, rules, activeContext->seed, s.epoch, s.tick, 1};
        flowRecord->count = stats->count;
        flowRecord->singles = stats->singles;
        flowRecord->shallow = stats->shallow;
        flowRecord->vetoed = stats->vetoed;
        flowRecord->reeds = stats->reeds;
        flowRecord->visits = stats->visits;
        flowRecord->pairs = stats->pairs;
        flowRecord->contacts = stats->contacts;
        flowRecord->stalled = stats->stalled;
        flowRecord->jams = stats->jams;
        flowRecord->masked = masked;
    }
    for (int i = 0; i < batch.stats.count; i++) {
        const LLFlowMove *m = batch.move + i;
        Light *p = s.lights + m->light - 1;
        p->x = m->x1;
        p->y = m->y1;
        if (!flowRecord)
            continue;
        LLFlowPath *path = flowRecord->move + i;
        *path = (LLFlowPath){{m->light, m->birth, m->generation},
                             m->expires,
                             m->x0,
                             m->y0,
                             m->freeX,
                             m->freeY,
                             m->x1,
                             m->y1,
                             {m->piece, m->born},
                             m->revision,
                             m->grabTick,
                             m->kind,
                             m->contenders,
                             m->limit,
                             m->fraction,
                             m->contactX,
                             m->contactY,
                             m->radius};
        if (m->piece) {
            const LLFrond *reed = s.materials.pieces + m->piece - 1;
            path->maker = reed->maker;
            path->placed = reed->placed;
            path->pose = (LLShorePose){reed->x, reed->y, reed->angle};
            path->half = reed->half;
            path->width = reed->width;
            path->wet = reed->wet;
            path->wear = reed->wear;
        }
    }
    return;
invalid:
    if (shoreRecord)
        shoreRecord->scope.complete = 0;
}
#endif
static void materials_end(void) {
#ifdef LL_DESKTOP
    if (activeContext->shore.rules) {
        shore_end();
        return;
    }
#endif
    mat_finish();
}
#ifdef LL_DESKTOP
#include "shore_footing.h"
#else
typedef void ShoreFooting;
#endif

static void refresh_motors(Mote *a) {
    int priorLessons = a->lessons;
    decide(a);
    /* TEST:decision-made */
    if (s.materials.count)
        palm_decide(a, a->lessons != priorLessons ? a->mentor : 0);
    /* TEST:motors-ready */
#ifdef LL_DESKTOP
    if (watch6 && watch6->decision.tick == s.tick && a->id == watch6->key.pupil) {
        LL6Decision *d = &watch6->decision;
        memcpy(d->actual, a->motor, sizeof a->motor);
        d->actual[MOT] = a->grip;
    }
#endif
}

static void turn_and_reflect(Mote *a, float x, float y) {
    a->angle = diff(a->angle + .085f * a->motor[MOVE_MOTOR_TURN]);
    // Soft elastic collision with the edge of the medium.
    if ((x <= 23 && cs(a->angle) < 0) || (x >= W - 23 && cs(a->angle) > 0)) {
        a->angle = diff(PI - a->angle);
        a->vx *= -.85f;
    }
    if ((y <= 23 && sn(a->angle) < 0) || (y >= H - 23 && sn(a->angle) > 0)) {
        a->angle = -a->angle;
        a->vy *= -.85f;
    }
}

static void integrate_velocity(Mote *a, float x, float y, float speed) {
    // Velocity is in world units per second. Integrate one tick before charging.
    a->vx += .31f * (cs(a->angle) * speed - a->vx);
    a->vy += .31f * (sn(a->angle) * speed - a->vy);
    a->x = limit(x + a->vx / HZ, 22, W - 22);
    a->y = limit(y + a->vy / HZ, 22, H - 22);
    travel(a, x, y);
#ifdef LL_DESKTOP
    if (watch6 && a->id == watch6->key.pupil && s.tick >= watch6->key.tick)
        watch6->moment.travel += root(d2(x, y, a->x, a->y));
#endif
}

static void fade_after_motion(Mote *a) {
    a->alarm *= .972f;
    a->boost *= .965f;
    a->injury *= .89f;
    a->flash *= .88f;
    if (!(s.tick % HZ)) {
        for (int i = 0; i < EDGE; i++)
            a->ties[i].value *= .994f;
#ifdef LL_DESKTOP
        if (activeContext->social.enabled)
            social_fade(social_body(a));
#endif
    }
}

static void move_sample(Mote *a, float sampledDry, const ShoreFooting *bearing) {
    // Between decisions the actor keeps its previous motor outputs.
    if (a->think <= s.tick)
        refresh_motors(a);
    /* TEST:before-motion */
    float x = a->x, y = a->y;
    float pace = .93f + .67f * a->motor[MOVE_MOTOR_PACE];
    float support = bearing ? sampledDry : (frontier() ? dryArea(a) : (float)land(x, y));
    // Hysteresis keeps a walker on land until support drops to 36%.
    int on = a->walking ? support > .36f : support >= .74f;

    turn_and_reflect(a, x, y);
    /* TEST:heading-applied */
    float footingTrait = a->gene[BODY_GENE_FOOTING];
    float speedTrait = a->gene[BODY_GENE_SPEED];
    float sizeTrait = a->gene[BODY_GENE_SIZE];
    float freeSpeed = (28 + 38 * speedTrait) * (1.08f - .19f * sizeTrait) * pace;
#ifdef LL_DESKTOP
    if (wild_sea())
        freeSpeed *= tide_swim(a, pace);
#endif
    float speed = locomotion(a, freeSpeed, on, support);
    if (s.materials.count)
        speed *= materials_drag(a);
#ifdef LL_DESKTOP
    if (bearing) {
        float unassistedSpeed = speed;
        speed = shore_footing_speed(speed, support, shoreBlend(), bearing);
        if (footingRecord) {
            LLFootingActor *row = footingRecord->actor + slot(a);
            row->baseSpeed = unassistedSpeed;
            row->speed = speed;
        }
    }
#endif
    integrate_velocity(a, x, y, speed);

    // Convert base cost from energy per second to energy per tick. Keep the
    // pre-move support decision, then apply local influences at the new position.
    float cost = (.243f + .225f * speedTrait * speedTrait * pace * pace + .13f * sizeTrait +
                  .12f * a->gene[BODY_GENE_SENSES] + .05f * a->gene[BODY_GENE_LEARNING] +
                  (on ? (frontier() ? .094f : .33f) * (1 - footingTrait) : .064f * footingTrait) +
                  (.094f * sq(a->motor[MOVE_MOTOR_EXCHANGE]))) /
                 HZ;
#ifdef LL_DESKTOP
    if (wild_sea())
        cost += tide_cost(a);
    /* TEST:after-tide-cost */
#endif
    if (frontier())
        cost *= 1 - 0.24f * a->stance;
    cost *= 1 - .68f * influenceAt(a->x, a->y, 2);
    cost += 2.75f * influenceAt(a->x, a->y, 3) / HZ;
    if (s.materials.count)
        cost = materials_cost(a, cost);
    /* TEST:movement-charge */
    a->energy -= cost;
    a->reward -= cost;
    /* TEST:movement-charged */
#ifdef LL_DESKTOP
    if (footingRecord) {
        LLFootingActor *row = footingRecord->actor + slot(a);
        row->cost = cost;
        row->shadeKnown = 1;
    }
#endif
#ifdef LL_LAB
    lab.cost += cost;
    if (lab.switching && lab.cohort[a->id]) {
        lab.cohortCost += cost;
        lab.distance += root(d2(x, y, a->x, a->y));
    }
#endif
    fade_after_motion(a);
}

static void move(Mote *a) {
    move_sample(a, 0, 0);
}
#ifdef LL_DESKTOP
#include "footing_step.h"
#endif
static void meet(Mote *a, Mote *b) {
    /* TEST:meet */
    if (a->cool > s.tick || b->guard > s.tick || b->energy <= 0)
        return;
    float exchangeDrive = a->motor[MOVE_MOTOR_EXCHANGE];
    // q is the transfer before any loss to conversion or the energy cap.
    float q;
    if (exchangeDrive > .28f) {
        if (influenceAt(b->x, b->y, 2) > .1f)
            return;
        float draw = (2 + 9 * exchangeDrive) *
                     (.93f + .48f * (a->gene[BODY_GENE_SIZE] - b->gene[BODY_GENE_SIZE]));
        float conversion = .73f;
#ifdef LL_DESKTOP
        if (wild_sea()) {
            draw = tide_draw(a, b, draw);
            /* TEST:drain-offer */
            conversion = tide_conversion(a);
        }
#endif
        q = mn(b->energy, draw);
        if (q < .01f)
            return;
        /* TEST:before-drain */
        b->energy -= q;
        b->reward -= q;
        b->alarm = 1;
        b->injury = 1;
        float credited = gain(a, q * conversion, LL6_DRAIN, b->id);
#ifdef LL_DESKTOP
        /* TEST:drain-paid */
        tide_attack(a, b, credited);
        /* TEST:attack-recorded */
        if (activeContext->social.enabled)
            social_exchange(a, b, q, 0);
        if (watchFaces)
            ll_face_event(LL_FACE_DRAIN, a->id, b->id, credited, q);
#endif
#ifdef LL_LAB
        lab.taken += q;
#endif
        b->guard = s.tick + HZ * 3;
        a->cool = s.tick + HZ * 5;
        a->raids++;
        s.raids++;
        relate(a, b, -.31f);
        relate(b, a, -.48f);
        record(DRAIN, a, b, (int)q);
    } else if (exchangeDrive < -.28f) {
        q = mn(mn(ENERGY_CAP - b->energy, a->energy - 1), -9 * exchangeDrive);
        if (q < 1)
            return;
        /* TEST:before-gift */
        a->energy -= q;
        a->reward -= q;
        b->energy += q;
        b->reward += q;
#ifdef LL_LAB
        /* TEST:gift-paid */
        lab.given += q;
#endif
        a->cool = s.tick + HZ * 5;
        b->guard = s.tick + HZ;
        b->flash = 1;
        a->gifts++;
        s.gifts++;
#ifdef LL_DESKTOP
        tide_beat(LL_GIVE, a, b->id, a->x, a->y, q);
        /* TEST:gift-recorded */
        if (activeContext->social.enabled)
            social_exchange(a, b, q, 1);
        if (watchFaces)
            ll_face_event(LL_FACE_GIFT, a->id, b->id, q, q);
#endif
        relate(a, b, .41f);
        relate(b, a, .48f);
        record(GIFT, a, b, (int)q);
    }
}
static Mote *partner(Mote *a, Light *p, Mote *near) {
    if (near && near->energy > 0 && d2(near->x, near->y, p->x, p->y) < sq(24 + rBody(near)))
        return near;
    int pearlCell = grid(p->x, p->y);
    for (int y = mx(0, pearlCell / GRID_COLUMNS - 1);
         y <= mn(GRID_ROWS - 1, pearlCell / GRID_COLUMNS + 1); y++)
        for (int x = mx(0, pearlCell % GRID_COLUMNS - 1);
             x <= mn(GRID_COLUMNS - 1, pearlCell % GRID_COLUMNS + 1); x++)
            for (int i = bodyHead[y * GRID_COLUMNS + x]; i >= 0; i = bodyNext[i]) {
                Mote *b = &s.life[i];
                if (b != a && b->energy > 0 && d2(b->x, b->y, p->x, p->y) < sq(24 + rBody(b)))
                    return b;
            }
    return 0;
}

// Earlier pushes change the position used for the next distance test. Keep
// the cell traversal and the order of exchange, separation and mouth recording.
static Mote *resolve_body_contacts(Mote *a, int cell, float radius) {
    Mote *near = 0;
    for (int cy = mx(0, cell / GRID_COLUMNS - 1); cy <= mn(GRID_ROWS - 1, cell / GRID_COLUMNS + 1);
         cy++)
        for (int cx = mx(0, cell % GRID_COLUMNS - 1);
             cx <= mn(GRID_COLUMNS - 1, cell % GRID_COLUMNS + 1); cx++) {
            int neighborCell = cy * GRID_COLUMNS + cx;
            for (int i = bodyHead[neighborCell]; i >= 0; i = bodyNext[i]) {
                Mote *b = &s.life[i];
                if (b == a || b->energy <= 0)
                    continue;
                float dx = a->x - b->x, dy = a->y - b->y, distanceSquared = dx * dx + dy * dy;
                if (distanceSquared > 72 * 72)
                    continue;
                if (!near || distanceSquared < d2(a->x, a->y, near->x, near->y))
                    near = b;
                float bodyRadii = radius + rBody(b);
                if (distanceSquared < sq(bodyRadii + 9))
                    meet(a, b);
                if (distanceSquared < sq(bodyRadii) && distanceSquared > .001f) {
                    float push = (bodyRadii / root(distanceSquared) - 1) * .37f;
                    a->x = limit(a->x + dx * push, 22, W - 22);
                    a->y = limit(a->y + dy * push, 22, H - 22);
                }
            }
        }
#ifdef LL_DESKTOP
    /* TEST:mouth */
    if (shoreRecord)
        shoreRecord->mouth[shoreRecord->mouths++] = (LLShoreMouth){a->id, a->x, a->y, radius + 7};
#endif
    return near;
}

// Deplete the habitat even when the actor has already reached its energy cap.
static void gather_single(Mote *a, Light *p, int i) {
    /* TEST:solo-begin */
    habitat_used(p->x, p->y, LIGHT_SINGLE);
    float nutrition = land(p->x, p->y) ? (frontier() ? 15 : 13) : 10;
#ifdef LL_LAB
    if (lab.switching)
        nutrition = 13;
#endif
#ifdef LL_DESKTOP
    float tasteGross = nutrition;
    nutrition = tide_nutrition(a, p, nutrition);
    if (activeContext->shore.rules == LL_RULE_TASTE)
        nutrition = taste_offer(a, i, tasteGross, nutrition);
#endif
    /* TEST:solo-offer */
    float value = gain(a, nutrition, LL6_SOLO, 0);
    /* TEST:solo-paid */
    a->meals++;
    p->type = LIGHT_EMPTY;
#ifdef LL_DESKTOP
    if (activeContext->shore.rules == LL_RULE_TASTE)
        taste_paid(a, i, value);
    tide_beat(LL_FEED, a, 0, p->x, p->y, value);
    if (shoreRecord)
        shoreRecord->meal[shoreRecord->meals++] = (LLShoreMeal){
            {i + 1, p->birth, activeContext->shore.generation[i]}, a->id, p->x, p->y, value};
#endif
    /* TEST:solo-end */
}

// Deplete once. Credit the actor first, then its partner.
static void share_pearl(Mote *a, Mote *near, Light *p, int i) {
    /* TEST:pair-begin */
    habitat_used(p->x, p->y, LIGHT_PEARL);
    float actorNutrition = 13, partnerNutrition = 13;
#ifdef LL_DESKTOP
    actorNutrition = tide_nutrition(a, p, actorNutrition);
    partnerNutrition = tide_nutrition(near, p, partnerNutrition);
#endif
    float value = gain(a, actorNutrition, LL6_PAIR, near->id);
    float otherValue = gain(near, partnerNutrition, LL6_PAIR, a->id);
    /* TEST:pair-paid */
#ifdef LL_DESKTOP
    if (activeContext->social.enabled) {
        social_meal(a, near, value);
        social_meal(near, a, otherValue);
        if (watchFaces)
            ll_face_event(LL_FACE_MEAL, a->id, near->id, value, otherValue);
    }
    tide_beat(LL_SHARE, a, near->id, p->x, p->y, value);
#endif
    a->boost = near->boost = 1;
    a->joins++;
    near->joins++;
    s.joins++;
    relate(a, near, .43f);
    relate(near, a, .43f);
    /* TEST:pair-consumed */
    p->type = LIGHT_EMPTY;
    record(PAIR, a, near, 13);
#ifdef LL_DESKTOP
    if (activeContext->shore.rules == LL_RULE_TASTE)
        taste_clear(i);
#endif
}

static void contact(Mote *a) {
    int cell = grid(a->x, a->y);
    float radius = rBody(a);
    // Both searches start in the pre-push cell, even if the actor crosses its edge.
    Mote *near = resolve_body_contacts(a, cell, radius);
    for (int cy = mx(0, cell / GRID_COLUMNS - 1); cy <= mn(GRID_ROWS - 1, cell / GRID_COLUMNS + 1);
         cy++)
        for (int cx = mx(0, cell % GRID_COLUMNS - 1);
             cx <= mn(GRID_COLUMNS - 1, cell % GRID_COLUMNS + 1); cx++)
            for (int i = lightHead[cy * GRID_COLUMNS + cx]; i >= 0; i = lightNext[i]) {
                Light *p = &s.lights[i];
                if (!p->type)
                    continue;
                float distanceSquared = d2(a->x, a->y, p->x, p->y);
                if (p->type == LIGHT_SINGLE && distanceSquared < sq(radius + 7)) {
                    gather_single(a, p, i);
                } else if (p->type == LIGHT_PEARL && distanceSquared < sq(radius + 21)) {
                    // Preserve the candidate for the next pearl. A failed search clears it.
                    near = partner(a, p, near);
                    if (near)
                        share_pearl(a, near, p, i);
                }
            }
#ifdef LL_DESKTOP
    if (wild_sea())
        tide_scavenge(a, radius);
#endif
}

static void populate(int count) {
    s.epoch++;
    s.wipe = 0;
    for (int i = 0; i < count; i++) {
        spawn(&s.life[s.n], 0, i % K);
        s.n++;
    }
    for (int i = 0; i < 58; i++)
        spawnLight(i % 9 ? LIGHT_SINGLE : LIGHT_PEARL, -1, 0);
    record(START, 0, 0, s.epoch);
}

/* TEST:step-declarations */
static void begin_tick(void) {
    /* TEST:before-tick */
    s.tick++; /* TEST:tick-advanced */
    night = darkness();
    zone_step();
    if (!s.n && s.tick >= s.wipe)
        populate(30);
    if (s.tick == 180 * HZ)
        record(LAND, 0, 0, 0);
}

static void replenish_lights(void) {
    // Independent energy input. No survivor selection or species quota.
    float rainAngle = (s.tick % RAIN_PERIOD_TICKS) * (TAU / RAIN_PERIOD_TICKS) - PI;
    /* TEST:before-rain-accrual */
    s.rain += (1.96f + .54f * sn(rainAngle)) / HZ;
    if (frontier())
        s.rain += 0.8f * limit((s.tick - s.firstLand) / (45.f * HZ), 0, 1) / HZ;
    // Rain is a fractional count of offers. A full pool still spends the offer.
    /* TEST:before-rain */
    while (s.rain >= 1) {
        s.rain--;
        spawnLight(rnd() < .086f ? LIGHT_PEARL : LIGHT_SINGLE, -1, 0);
    }
    /* TEST:after-rain */
}

// Check whole seconds only. A light exactly at its lifetime survives this check.
static void expire_lights(void) {
    if (!(s.tick % HZ))
        for (int i = 0; i < FOOD; i++) {
            Light *p = &s.lights[i];
            if (s.tick - p->birth >
                HZ * (p->type == LIGHT_PEARL ? PEARL_LIFETIME_SECONDS : SINGLE_LIFETIME_SECONDS))
                /* TEST:light-expiring */ p->type = LIGHT_EMPTY; /* TEST:light-expired */
#ifdef LL_DESKTOP
            if (activeContext->shore.rules == LL_RULE_TASTE && !p->type)
                taste_clear(i);
#endif
        }
}

static void update_resources(void) {
    // Offer first, so expiring slots cannot be reused by this tick's rain.
    replenish_lights();
    expire_lights();
    if (!(s.tick % HZ)) {
        habitat_step();
        night_grow();
#ifdef LL_DESKTOP
        if (wild_sea())
            tide_decay();
#endif
    }
#ifdef LL_DESKTOP
    /* TEST:before-flow */
    if (flow_rule(activeContext->shore.rules))
        drift_lights();
#endif
}

static void resolve_contacts(int offset) {
    for (int k = 0; k < s.n; k++) {
        Mote *a = &s.life[(k + offset) % s.n];
        if (a->energy > 0)
            contact(a);
        // Record every other tick, including actors awaiting removal.
        if (!(s.tick % 2)) {
            int trailIndex = a->trailN++ % PATH;
            a->trail[trailIndex][0] = a->x;
            a->trail[trailIndex][1] = a->y;
        }
    }
}

static void settle_population(void);

static void step(void) {
    begin_tick();
    update_resources();

    // Freeze cell membership before movement. Contacts use this same grid
    // but read positions and energy as each actor changes them.
    /* TEST:before-grid */
    senseGrid();
    /* TEST:after-grid */

    // Finish all emissions and upkeep before the first actor can decide.
    for (int i = 0; i < s.n; i++)
        signals_step(&s.life[i]);
    traces_step();
    /* TEST:traces-ready */
    materials_begin();
    /* TEST:after-upkeep */

    // Footing uses one shared support sample. Both routes move actors in slot order.
#ifdef LL_DESKTOP
    if (footing_rule(activeContext->shore.rules) && (footingRecord || s.materials.links))
        footing_move();
    else
#endif
        /* TEST:ordinary-move */
        for (int i = 0; i < s.n; i++)
            move(&s.life[i]);

    // Rotate the contact order with one draw, skipped when the sea is empty.
    /* TEST:before-contacts */
    int offset = s.n ? pick(s.n) : 0;
    /* TEST:contact-order */
    resolve_contacts(offset);
    /* TEST:after-contacts */

    // Hauling can still change the world before deaths and births are resolved.
    if (s.materials.count)
        materials_end();
    /* TEST:after-haul */
    settle_population();
}

static void remove_dead(Mote *a, int i) {
    record(DIED, a, 0, a->energy <= 0 ? 0 : 1);
    s.deaths++;
#ifdef LL_DESKTOP
    /* TEST:before-tide-death */
    tide_death(a);
    /* TEST:before-tide-remove */
    tide_remove(i, s.n - 1);
    /* TEST:after-tide-remove */
    if (activeContext->shore.rules)
        shore_remove(i, s.n - 1);
    if (activeContext->shore.rules == LL_RULE_TASTE)
        taste_remove(i, s.n - 1);
    if (activeContext->social.enabled)
        social_remove(i, s.n - 1);
    if (!wild_sea())
#endif
        if (a->energy > 14)
            spawnLight(LIGHT_SINGLE, a->x, a->y);
    // The side arrays have already copied the last slot. Compact the body array last.
    --s.n;
    if (i != s.n)
        *a = s.life[s.n];
    memset(&s.life[s.n], 0, sizeof(Mote));
    if (!s.n) {
        s.wipe = s.tick + REPOPULATE_DELAY_TICKS;
        record(EXTINCT, 0, 0, s.epoch);
    }
}

static void settle_population(void) {
    // Walk backwards. The last slot can hold a newborn or a survivor already
    // visited this tick. Moving it into a vacancy must not give it another turn.
    for (int i = s.n - 1; i >= 0; i--) {
        Mote *a = &s.life[i];
#ifdef LL_DESKTOP
        if (footingRecord) {
            LLFootingActor *row = footingRecord->actor + i;
            row->x1 = a->x;
            row->y1 = a->y;
            row->energy1 = a->energy;
            row->died = a->energy <= 0 || s.tick - a->birth >= a->ageLimit;
        }
#endif
        if (a->energy <= 0 || s.tick - a->birth >= a->ageLimit) {
            remove_dead(a, i);
        } else if (a->energy >= BREED_THRESHOLD && s.tick >= a->breed && s.n < MAX) {
            spawn(&s.life[s.n], a, a->clan);
            s.n++;
#ifdef LL_DESKTOP
            if (footingRecord)
                footingRecord->actor[i].energy1 = a->energy;
#endif
        }
    }
}

API(init) void init(uint seed, int n) {
    memset(&s, 0, sizeof s);
    s.rng = seed;
    s.charges = 3;
    geography(seed);
    habitat_init();
    populate((int)limit(n, 1, MAX));
}
API(advance) void advance(int ticks) {
    for (int i = 0; i < ticks; i++)
        step();
}
API(reseed) void reseed(uint key) {
    s.rng = hash(s.rng ^ key);
}
// 1.x and 2.x hidden weights were fixed for life. Old per-action memories,
// accumulated learning and readout traces stay intact on import.
API(upgradeBrain) void upgradeBrain(void) {
    for (int i = 0; i < s.n && i < MAX; i++) {
        Mote *a = s.life + i;
        memset(a->bornHidden, 0, sizeof(Mote) - OFF(Mote, bornHidden));
        memcpy(a->bornHidden, a->hidden, sizeof a->hidden);
    }
}
// One-way migration of version 1. The creature prefix was reserved
// in that ABI. No random numbers are consumed during the conversion.
API(upgrade) void upgrade(void) {
    upgradeBrain();
    s.charges = 3;
    s.recharge = 0;
    for (int i = 0; i < s.n && i < MAX; i++) {
        Mote *a = s.life + i;
        a->ancestorClan = a->clan;
        a->ancestorHue = a->hue;
        a->stance = a->walking = land(a->x, a->y);
    }
}
API(landAge) uint landAge(void) {
    return OFF(Mote, landTicks);
}
API(features) uint features(void) {
    return F;
}
API(hidden) uint hidden(void) {
    return OFF(Mote, hidden);
}
API(bornHidden) uint bornHidden(void) {
    return OFF(Mote, bornHidden);
}
API(policy) uint policy(void) {
    return OFF(Mote, brain);
}
API(memoryState) uint memoryState(void) {
    return OFF(Mote, memory);
}
API(experience) uint experience(void) {
    return OFF(Mote, input);
}
API(neural) uint neural(void) {
    return OFF(Mote, neural);
}
API(think) uint think(void) {
    return OFF(Mote, think);
}
API(motors) uint motors(void) {
    return OFF(Mote, motor);
}
#ifndef LL_DESKTOP
API(ptr) uint ptr(void) {
    return (uint)(usize)&s;
}
#endif
API(bytes) uint bytes(void) {
    return sizeof s;
}
API(body) uint body(void) {
    return OFF(World, life);
}
API(stride) uint stride(void) {
    return sizeof(Mote);
}
API(lights) uint lights(void) {
    return OFF(World, lights);
}
API(events) uint events(void) {
    return OFF(World, events);
}
#ifndef LL_DESKTOP
API(terrain) uint terrain(void) {
    return (uint)(usize)topo;
}
#endif
API(level) int level(void) {
    return coast();
}
API(calls) uint calls(void) {
    return OFF(Mote, calls);
}
API(valid) int valid(void) {
    if (!materials_valid() || !habitat_valid() || !traces_valid() || s.charges < 0 ||
        s.charges > 3 || s.recharge < 0 || s.recharge >= 28 * HZ)
        return 0;
    for (int i = 0; i < MAX_ZONES; i++) {
        Zone *z = s.zones + i;
        if (z->type < 0 || z->type > 3 || !(z->x >= 0 && z->x <= W && z->y >= 0 && z->y <= H))
            return 0;
    }
    if (s.n < 0 || s.n > MAX || s.tick < 0 || s.tick > 2000000000 || s.logN < 0 ||
        !(s.rain >= 0 && s.rain < 2))
        return 0;
#ifdef LL_DESKTOP
    if (!tide_valid() || !blueprint_valid(activeContext) || !taste_valid(activeContext, 1) ||
        !social_valid() || !shore_valid())
        return 0;
#endif
    for (int i = 0; i < s.n; i++) {
        Mote *a = &s.life[i];
        if (!brain_valid(a) || !palm_valid(a))
            return 0;
        for (int j = 0; j < 4; j++)
            if (!(a->calls[j] >= -1 && a->calls[j] <= 1))
                return 0;
        if (a->ancestorClan < 0 || a->ancestorClan >= K ||
            !(a->walkCycle >= 0 && a->walkCycle < 1e6f && a->stance >= 0 && a->stance <= 1))
            return 0;
        if (a->clan < 0 || a->clan >= K || a->light < -1 || a->light >= FOOD || a->act < 0 ||
            a->act >= ACT || a->did < 0 || a->did >= ACT || a->trailN < 0 || a->id < 1 ||
            !(a->x >= 0 && a->x <= W && a->y >= 0 && a->y <= H))
            return 0;
        for (int j = 0; j < G; j++)
            if (!(a->gene[j] >= 0 && a->gene[j] <= 1))
                return 0;
    }
    return 1;
}
