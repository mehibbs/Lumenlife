#pragma once
#include "LumeShore.h"

// One caller-owned observation after supply and expiry, before the sensing
// grid, feeding and held sweeps. Keep it with the caller's run identity.
#ifdef __cplusplus
extern "C" {
#endif
enum { LL_FLOW_ABI=103001, LL_FLOW_LIGHTS=320 };
enum { LL_FLOW_UNTOUCHED=1, LL_FLOW_LINKED, LL_FLOW_HANDLED, LL_FLOW_PLACED };
enum { LL_FLOW_CLEAR=0, LL_FLOW_JAM, LL_FLOW_BOUNDARY, LL_FLOW_ROUNDING };

typedef struct {
    LLShoreLight light;
    int expires; // first scheduled expiry tick
    float x0,y0,freeX,freeY,x1,y1; // incoming, current alone, resolved
    // A zero reed slot means clear passage. Record the frozen obstruction
    // here because the reed may be picked up or replaced later in this tick.
    LLShoreReed reed;
    int revision,grabTick,kind,contenders,limit;
    float fraction,contactX,contactY,radius;
    int maker,placed;
    LLShorePose pose;
    float half,width,wet,wear;
} LLFlowPath;
typedef struct {
    LLShoreScope scope;
    int count,singles,shallow,vetoed;
    int reeds,visits,pairs,contacts,stalled,jams;
    int masked; // the named pair was excluded, even if no collision followed
    LLFlowPath move[LL_FLOW_LIGHTS];
} LLFlowTick;
typedef struct {
    LLShoreScope scope; // first contact tick, retained throughout the comparison
    LLShoreLight light;
    LLShoreReed reed;
    int revision,grabTick;
} LLFlowOmit;

// Advance exactly one tick. Only move[0..count) is defined, in native slot
// order, including stalls. Check scope.complete. Optional shore captures the
// subsequent feeding, hauls and sweeps on this same tick. Zero means no step.
int ll_flow_step(void *ctx,LLFlowTick *out,LLShoreTick *shore);

// Disposable rule 103 copy only. Omit one light/reed interaction for up to
// 96 ticks including the first contact. No other collision, sweep or meal
// is disabled. If either identity ends, advance normally with masked=0 and
// use ll_flow_step thereafter. The caller must verify the common run.
int ll_flow_masked_step(void *copy,const LLFlowOmit *omit,LLFlowTick *out,LLShoreTick *shore);
#ifdef __cplusplus
}
#endif
