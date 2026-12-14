#pragma once
#include "LumeShore.h"

// Caller-owned values from a single completed tick. The frozen sample is
// taken after material upkeep, before the first decision or movement.
#ifdef __cplusplus
extern "C" {
#endif
enum { LL_FOOTING_ABI=104001, LL_FOOTING_FEET=8, LL_FOOTING_TICKS=128 };

// One-based piece and touching peer in this tick's bearing array.
// Index 2*(pair key - 1) is the positive side (-sin heading, cos heading).
// Zero support means no sampled foot. A zero piece means no bearing.
typedef struct {
    float x,y,support,load;
    int piece,peer;
} LLFootingFoot;
typedef struct {
    int id,birth,pairs,heldPair;
    LLShoreReed held;
    float x0,y0,angle,radius,dry,weight,support,balanceSlip;
    float contact,slip; // slip defined only for positive contact
    float edge,relief; // native edge penalty and fraction of it recovered
    float baseSpeed,speed; // after ordinary drag, before and after relief
    float cost,shade,wear; // actual movement debit, shade saved, allocated use wear
    int shadeKnown;
    float x1,y1,energy0,energy1; // final XY, initial and final energy
    int died;
    LLFootingFoot foot[LL_FOOTING_FEET];
} LLFootingActor;
typedef struct {
    LLShoreReed reed;
    int revision,grabTick,maker,placed,joined,owner,links[3],peer;
    LLShorePose pose;
    float half,width,wet,wear0;
    float strength,demand,wearDemand,wear; // wear excludes passive decay and haul
} LLFootingBearing;
typedef struct {
    LLShoreScope scope;
    int count,pieces,level,masked;
    LLFootingActor actor[256]; // incoming live slots, including deaths, excluding new buds
    LLFootingBearing bearing[192]; // native slots after upkeep, before any new grip
} LLFootingTick;
typedef struct {
    LLShoreScope scope; // first tick of the comparison, same run throughout
    int id,birth;
} LLFootingOmit;

// A zero return rejects the request without advancing. Check scope.complete
// and read only the indicated counts. Optional shore covers this same tick.
int ll_footing_step(void *ctx,LLFootingTick *out,LLShoreTick *shore);
// Disposable copy only. Keep the focal load in shared pressure but omit its
// relief and wear demand. Shade and all other movements remain enabled.
// Advance normally with masked=0 after loss of identity or 128 ticks.
int ll_footing_masked_step(void *copy,const LLFootingOmit *omit,LLFootingTick *out,LLShoreTick *shore);
#ifdef __cplusplus
}
#endif
