#pragma once
#include "LumeShore.h"

// Value-only observations on the game thread. Keep the caller's run identity
// alongside scope, especially when replaying a restarted sea with the same seed.
#ifdef __cplusplus
extern "C" {
#endif

enum { LL_BLUEPRINT_ABI=110001, LL_BLUEPRINT_DENOMINATOR=32, LL_BLUEPRINT_LIMIT=4 };
enum { LL_BLUEPRINT_FOUNDER=1, LL_BLUEPRINT_COPY=2, LL_BLUEPRINT_CHANGE=3 };

// One instruction at pair 1, tip 1. Its origin is (epoch, origin, ordinal 0).
// A copy retains that origin. A change has the child's own serial as origin.
// Units are signed multiples of 1/32. Delta is the proposed step before
// reflection. Applied is zero in the marker arm. Only a mutable bud has a key.
typedef struct {
    unsigned int version,rules,seed;
    int epoch,id,birth,parent,origin,parentOrigin,operation;
    unsigned int mutationKey;
    int inherited,delta,units,applied;
} LLBlueprintBirth;

// Query an admitted living actor, including from its life sink callback.
// The blueprint rules and Two Lights carry instructions. Failure clears *out.
int ll_blueprint_birth(const void *ctx,int id,LLBlueprintBirth *out);
// Additional to the world, tide, social and shore hashes. Zero when disabled.
// A false return means invalid state, even if the output is zero.
int ll_blueprint_hash(const void *ctx,unsigned int *out);

// Native XY. The shoulder is the midpoint of the two front attachments.
// Stage uses age / maturity (ticks), clamped at one. d is the expressed
// coefficient, not a count of units. The loaded contact stays in LLShoreGrip.
typedef struct {
    LLShoreScope scope;
    int id,birth,maturity,pairs,pair,tip;
    float x,y,angle,fx,fy,radius,stage,hipForward,shoulderX,shoulderY;
    float reach,power,d,scale,extension,pickupRadius,targetX,targetY;
} LLBlueprintBody;

// Read a completed pose on Working Shore v1, the three blueprint rules
// or Two Lights. A v1 body has d=0 and no blueprint birth record.
// The caller owns the result. A failed read clears it.
int ll_blueprint_body(void *ctx,int id,LLBlueprintBody *out);

enum { LL_BLUEPRINT_REACH=1, LL_BLUEPRINT_GROWTH=2 };
// Change exactly one value on the measured pose. Reach in [.03,.97],
// or d in [-.125,.125]. No change to the sensor, motor, world or learner.
typedef struct { int kind; float value; } LLBlueprintSwap;
typedef struct {
    LLShoreReed reed;
    int revision,owner,grabTick;
    float x,y,angle,fx,fy,half,width;
} LLBlueprintShaft;
typedef struct {
    LLBlueprintBody body;
    // Winner is the slot that would be newly grabbed in native search order.
    // The other fields refer only to the requested shaft when reed.slot>0.
    // Gap = distance to axis segment minus pickup radius. Reachable uses a
    // strict squared comparison. CentreEligible tests the separate inclusive
    // centre-distance bound. Eligible requires both, a free shaft, a free
    // hand, enabled pickup and sufficient pressure. It can lose a tie.
    int winner,reachable,centreEligible,eligible;
    float offset,nearestX,nearestY,distance,gap;
} LLBlueprintTest;
typedef struct {
    LLShoreScope scope;
    int id,observed,sensedThisTick,sensed,holding,disabled,picked,compared;
    float grip;
    LLBlueprintShaft shaft;
    LLBlueprintTest actual,comparison;
} LLBlueprintPickup;

// Advance a disposable copy by one normal step. Record the actor just after
// turning and wall reflection, before pickup, translation and haul. Reed is a
// one-based slot, or zero to use the actual winner. Swap and shore may be null.
// Return zero for invalid inputs without advancing. On success check complete
// and observed. A missing actor (including a bud after movement) or no reeds
// leaves observed zero. A replacement founder can act on its admission tick.
// Picked records a new grab even if it is released in this same tick. Use
// shore for actual effort and haul, and ll_shore_grip for the completed hold.
int ll_blueprint_step(void *copy,int id,int reed,const LLBlueprintSwap *swap,
                      LLBlueprintPickup *out,LLShoreTick *shore);

#ifdef __cplusplus
}
#endif
