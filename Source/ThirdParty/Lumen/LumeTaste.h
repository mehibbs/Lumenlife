#pragma once
#include "LumeShore.h"

// Rule 112 observations. Keep the caller's run identity with the frame.
// IDs are stable catalogue keys. Component A is in thousandths.
#ifdef __cplusplus
extern "C" {
#endif

enum {
    LL_TASTE_ABI=112001, LL_TASTE_FLECK=37, LL_TASTE_GRAIN=811,
    LL_TASTE_WEST=17, LL_TASTE_EAST=439, LL_TASTE_UNITS=8
};
typedef struct {
    int slot,born;
    unsigned int generation;
    int era,profile,source,partA;
} LLTasteFood;

// Cumulative solitary contacts, including zero gains. Energies sum the
// return from gain, excluding pearls, remains and transfers. A founder
// has zero parentUnits. Both allocations are signed eighths.
typedef struct {
    int id,birth,units,parentUnits,flecks,grains;
    float fleckEnergy,grainEnergy;
} LLTasteActor;

typedef struct {
    unsigned int version,seed,rules;
    int tick,epoch,count,numFood;
    LLTasteFood food[320];
    LLTasteActor actors[256];
} LLTasteFrame;

// Additional checksum for saves. A valid non-taste rule succeeds with
// checksum zero. Invalid state or an absent destination returns zero.
int ll_taste_hash(const void *ctx,unsigned int *out);

// Completed tick in LLPicture order, including pearls with zero profile,
// source and partA. Slot is one based. Food era refers to the allocation,
// which can predate the current population. Failure clears the frame.
int ll_taste_frame(const void *ctx,LLTasteFrame *out);

typedef struct {
    LLTasteFood food;
    int id,birth,units;
    float x,y,before,ordinary,offered,absorbed,after;
} LLTasteMeal;
typedef struct {
    LLShoreScope scope;
    int meals;
    LLTasteMeal meal[320];
} LLTasteTick;

// Step a disposable rule 112 copy once. Output is in LLShoreTick meal
// order, before any deaths or slot swaps. The shore destination may be
// null. Ordinary and offered are pre-cap, absorbed is the actual credit.
// Check the return and scope.complete. Only the counted rows are defined.
int ll_taste_step(void *copy,LLTasteTick *out,LLShoreTick *shore);

#ifdef __cplusplus
}
#endif
