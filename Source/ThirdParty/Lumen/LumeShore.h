#pragma once

// Native rule selection and value-only Working Shore records. Storage belongs
// to the caller. Never put an observation or an observer pointer in a checkpoint.
#ifdef __cplusplus
extern "C" {
#endif

// Rules are fixed at creation. An ABI revision never selects a new ecology.
enum {
    LL_RULE_UNKNOWN=0, LL_RULE_REFERENCE=1, LL_RULE_SHORE=2,
    LL_RULE_WILD=3, LL_RULE_SOCIAL=4, LL_RULE_WORKING_SHORE_V1=100,
    LL_RULE_WORKING_SHORE_V2=101, LL_RULE_FLOW=103, LL_RULE_FOOTING=104,
    // Native research controls only. Neither is a player-facing rule.
    LL_RULE_SHORE_FIXED=10101, LL_RULE_SHORE_MARKER=10102,
    LL_RULE_FLOW_CURRENT=10301, LL_RULE_FLOW_UNTOUCHED=10302, LL_RULE_FOOTING_FLOW=10401,
    LL_RULE_RENEWAL=105,
    // Native one-tip experiment and its controls, all based on rule 100.
    LL_RULE_BLUEPRINT=110, LL_RULE_BLUEPRINT_FIXED=11001, LL_RULE_BLUEPRINT_MARKER=11002,
    LL_RULE_TASTE=112
};
enum { LL_SHORE_ABI=102001, LL_SHORE_HZ=16, LL_SHORE_OUTCOME_TICKS=96 };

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
// Seed alone cannot distinguish restarted or diverging runs. Check version
// against the expected record ABI and rules against the chosen ecology,
// then verify seed, epoch and tick. Reject version zero.
// A successful step with complete=0 still consumes the tick. Discard the
// observation. Never bridge a gap or a change of era.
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
// pair and loaded point. An unbound v2 hand has zero key and target. A
// release clears it after the haul has recorded its incoming pair.
// Coordinates are native simulation XY, angles radians.
typedef struct {
    int id,birth,pairs,boundPair,activePair;
    LLShoreReed reed;
    float handX,handY,loadedX,loadedY,grabOffset,slipX,slipY;
} LLShoreGrip;

enum { LL_SHORE_BODY_ABI=101001, LL_SHORE_PAIRS=4 };
// Immutable traits. Version zero means missing. Earlier rules have real
// reach and power but no bias. Positive bias favours the front, range [-1,1].
// The key identifies the independent birth draw. Mutation is the signed
// increment before reflection at the bounds, or the initial founder draw.
typedef struct {
    unsigned int version;
    float reach,power,bias;
    int hasBias;
    unsigned int mutationKey;
    float mutation;
} LLShoreBirth;

enum { LL_SHORE_NO_CONTACT=0, LL_SHORE_FOOT=1, LL_SHORE_PADDLE=2, LL_SHORE_GRASP=3 };
typedef struct {
    float capacity,span,power; // pair share, span in world units, grip strength
    float targetX,targetY,pickupRadius;
    // Native XY. Side zero is left (-sin heading, cos heading).
    float x[2],y[2];
    float support[2],stroke[2]; // shares of whole-body capacity
    int contact[2]; // dominant share (foot on a tie), or actual grasp
} LLShorePair;
typedef struct {
    LLShoreScope scope;
    LLShoreBirth birth;
    LLShoreGrip grip;
    float radius,x,y,angle,growth; // growth from newborn 0 to adult 1
    // Only read the following mechanics and pair endpoints when poseValid.
    // Pair index = one-based key - 1. Tilt is in radians, positive nose up.
    int poseValid,supportCount; // number of pairs with positive support
    float appliedBias,support,slip,tilt,load,propulsion;
    LLShorePair pair[LL_SHORE_PAIRS];
} LLShoreBody;
// Read a living Working Shore actor without advancing either clock. Load
// and propulsion describe the completed pose, after motion and haul.
// Scope version is LL_SHORE_BODY_ABI. Failure clears the output.
int ll_shore_body(void *ctx,int id,LLShoreBody *out);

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
// Energy charged during movement, before feeding, haul and possible release.
// Both terms are already in the energy balance. A free hand can pay grip
// effort. A single haul can push several lights and pays only once.
typedef struct { int id,piece,pair; float grip,carry; } LLShoreEffort;
typedef struct {
    LLShoreScope scope;
    int mouths,meals,hauls,effects,blocked,unresolved;
    LLShoreMouth mouth[256];
    LLShoreMeal meal[320];
    LLShoreHaul haul[192];
    LLShoreEffect effect[320];
    int efforts;
    LLShoreEffort effort[256];
} LLShoreTick;

// Advance a Working Shore copy by exactly one tick. Only entries below
// each count are defined. A consumer must check scope.complete as well.
// When another step API takes an optional shore output, it records that
// same step. Calling both step functions would advance twice.
int ll_shore_step(void *ctx,LLShoreTick *out);
// Read the completed pose by living ID. This does not advance the copy.
// Failure clears the grip. A successful read can describe an empty hand.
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
