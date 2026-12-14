#pragma once
#include "LumeShore.h"

// Values from one completed native tick. Keep the caller's run identity
// alongside scope. A release or repair alone establishes no service.
#ifdef __cplusplus
extern "C" {
#endif
enum { LL_RENEWAL_ABI=105001, LL_RENEWAL_TRAVEL=10 };
enum {
    LL_RELEASE_MOTOR=1, LL_RELEASE_STRAIN=2, LL_RELEASE_STARVED=4,
    LL_RELEASE_AGE=8, LL_RELEASE_CONTROLS=16, LL_RELEASE_REJOIN=32
};
enum { LL_RENEWAL_JOIN=1, LL_RENEWAL_BREAK=2 };
typedef struct {
    LLShoreReed reed;
    int mover,birth,heldSince,pair,priorMaker,oldRevision,newRevision;
    // All simultaneous release conditions, even on death. MOTOR means
    // pressure below the release threshold. Check decisionTick for timing.
    // REJOIN denotes a native repair at a previously broken endpoint.
    // Same-pair identity requires an earlier witnessed break of both keys.
    unsigned int flags;
    int decisionTick;
    LLShorePose initial,end; // at pickup and release, in native XY and radians
    float half,width,wet,wear,grip,energy;
    // Squared centre shift and fixed-centre tip chord (orientation modulo
    // pi), then squared hand displacement and its squared release limit.
    float center2,tip2,strain2,limit2;
    int firstLink,joins,breaks; // zero-based first join, initiated joins, incident breaks
    int tipEligible,tipBound; // additional eligible contacts and joins in the experiment
} LLRelease;
typedef struct {
    int kind;
    LLShoreReed reed,peer;
    int revision,peerRevision,mover,birth,repair; // no attributed mover on a break
    float wearBefore,peerWearBefore,wearAfter,peerWearAfter;
} LLRenewalLink;
typedef struct {
    LLShoreReed reed;
    int revision,maker,user,birth,guest,qualified;
    float x,y,raw,increment,accumulated;
} LLRenewalShade;
typedef struct {
    LLShoreScope scope;
    int releases,links,joins,breaks,shades;
    LLRelease release[192];
    LLRenewalLink link[576]; // actual changes in order, including a join then break
    // Positive native credits only, before haul. Raw is the entire discount.
    // Increment and accumulated are the native marginal saving and visit total.
    // Qualified marks the tick when the native payment threshold was crossed.
    LLRenewalShade shade[256];
} LLRenewalTick;

// Advance a wild or Working Shore copy by one tick. Zero rejects without
// advancing. Require scope.complete and read only the three counted prefixes.
int ll_renewal_step(void *ctx,LLRenewalTick *out);
// Research copy of rule 105 only. Preserve the original translation test
// and observe extra tip opportunities without applying their bindings.
int ll_renewal_bypass_step(void *copy,LLRenewalTick *out);
#ifdef __cplusplus
}
#endif
