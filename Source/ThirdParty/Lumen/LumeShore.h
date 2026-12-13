#pragma once

// Native rule selection and value-only Working Shore records. Storage belongs
// to the caller. Never put an observation or an observer pointer in a checkpoint.
#ifdef __cplusplus
extern "C" {
#endif

// Rules are fixed at creation. An ABI revision never selects a new ecology.
enum {
    LL_RULE_UNKNOWN=0, LL_RULE_REFERENCE=1, LL_RULE_SHORE=2,
    LL_RULE_WILD=3, LL_RULE_SOCIAL=4, LL_RULE_WORKING_SHORE_V1=100
};
enum { LL_SHORE_ABI=100001, LL_SHORE_HZ=16, LL_SHORE_OUTCOME_TICKS=96 };

// As for ll_init, supply ll_size() bytes. Unsupported rules return zero
// and leave the destination intact.
int ll_init_rules(void *ctx,unsigned int seed,unsigned int rules);
unsigned int ll_rules(const void *ctx);

// Additional checks alongside ll_hash, ll_tide_hash and ll_social_hash.
// Compare the explicit rule ID too. All three additions are zero for legacy
// rules. A zero return means invalid or unavailable, even if out is all zero.
typedef struct { unsigned int rules,body,lights; } LLShoreHashes;
int ll_shore_hashes(const void *ctx,LLShoreHashes *out);

// Keep each record with its completed tick and the caller's run identity.
// Seed alone cannot distinguish restarted or diverging runs. Zero version or
// complete=0 withholds the observation. Never bridge a gap or a change of era.
typedef struct {
    unsigned int version,rules,seed;
    int epoch,tick,complete;
} LLShoreScope;

// One-based native slots (never compact picture indices). Zero is unknown.
// Birth tick zero is real. Placement changes revision, regrowth changes born.
// Increment generation on every light allocation, even on the same paused
// tick. Movement preserves all three fields and the original expiry schedule.
typedef struct { int slot,born; } LLShoreReed;
typedef struct { int slot,born; unsigned int generation; } LLShoreLight;

// Actor serials survive compaction. Pair keys run from 1 (front) to pairs.
// The sensor and grip motor share boundPair. Only a held reed has an active
// pair and loaded point. Coordinates are native simulation XY, angles radians.
typedef struct {
    int id,birth,pairs,boundPair,activePair;
    LLShoreReed reed;
    float handX,handY,loadedX,loadedY,grabOffset,slipX,slipY;
} LLShoreGrip;

enum {
    LL_SHORE_UNKNOWN=0, LL_SHORE_HELD=1, LL_SHORE_RELEASE_GRIP=2,
    LL_SHORE_RELEASE_STRAIN=3, LL_SHORE_RELEASE_DEATH=4, LL_SHORE_RELEASE_DISABLED=5
};
typedef struct { float x,y,angle; } LLShorePose;

// Decision uses the current grid before movement. After ordinary feeding,
// freeze all still-live single lights and the held poses before mat_haul.
// Capture the same reed after haul and link handling, before death swaps and
// births. Keep the incoming holder and pair on release. Only HELD can sweep.
typedef struct {
    LLShoreReed reed;
    int revision,holder,pair,release;
    float half,width,grabOffset; // half length, full width, signed axial offset
    LLShorePose before,after;
} LLShoreHaul;

// One winner per light from the frozen inputs. Minimum fraction in [0,1],
// then lowest reed slot, then birth tick. Report in light slot order. Apply
// changes together before the next grid. There is no second feeding pass.
// A fixed next-step reach comparison and a later meal are separate evidence.
typedef struct {
    LLShoreLight light;
    LLShoreReed reed;
    int revision,holder,pair,contenders;
    float fraction,contactX,contactY,fromX,fromY,toX,toY;
} LLShoreEffect;

// Mouth positions are sampled after separation, just before the food loop,
// in contact order. A full animal can consume a light and absorb zero.
typedef struct { int id; float x,y,radius; } LLShoreMouth;
typedef struct {
    LLShoreLight light;
    int eater;
    float x,y,absorbed;
} LLShoreMeal;
typedef struct {
    LLShoreScope scope;
    int mouths,meals,hauls,effects,blocked,unresolved;
    LLShoreMouth mouth[256];
    LLShoreMeal meal[320];
    LLShoreHaul haul[192];
    LLShoreEffect effect[320];
} LLShoreTick;

// Advance a Working Shore copy by exactly one tick. Only entries below
// each count are defined. A consumer must check scope.complete as well.
int ll_shore_step(void *ctx,LLShoreTick *out);
int ll_shore_grip(void *ctx,int id,LLShoreGrip *out);

// Read one live single in its native one-based slot at the completed tick.
// Supply all three outputs. Failure clears them, including for a pearl,
// an empty slot or a different rule. Compare all key fields on every read.
int ll_shore_light(const void *ctx,int slot,LLShoreLight *key,float *x,float *y);

// Research only. Use a disposable copy immediately after the same run's
// recorded tick, never the live sea. Restore only this winning light's XY.
// The tick, light, destination and held reed must still match. Failure leaves
// the copy untouched. The caller is responsible for record provenance.
int ll_shore_undo(void *ctx,const LLShoreEffect *e,int tick);

#ifdef __cplusplus
}
#endif
