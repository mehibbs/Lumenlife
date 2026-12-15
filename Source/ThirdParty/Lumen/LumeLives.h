#pragma once
#include "LumeHistory.h"
#include "LumeShore.h"

// A separate observer for a single forward run. No pointers or ledger pages
// are retained in the world, rewind stamps or LLHistory.
#ifdef __cplusplus
extern "C" {
#endif

enum { LL_LIVES_ABI=101001, LL_LIVES_SLOTS=256 };
typedef struct {
    int parent,epoch,gen,birth,clan,pairs;
    float hue,gene[6],wild[5];
    LLShoreBirth shore; // Native birth values, independent of the current pose.
} LLEntry;

// A null entry closes the life at tick (exclusive). New entries arrive in
// serial order, including every founder. Copy the value before returning.
// Return zero to stop collection. Advancing the simulation always continues.
typedef int (*LLLifeSink)(void *user,int tick,int id,const LLEntry *entry);
typedef struct {
    int count,serial,ids[LL_LIVES_SLOTS];
} LLLifeWatch;

// ll_lives_init initialises the history and watch at tick zero and emits
// founder entries synchronously. Keep both buffers with this forward run.
// The sink runs during collection, before history reconciliation on a step.
// Do not advance or reset a world inside it. ll_blueprint_birth can read
// the admitted actor during the callback. No entry pointer survives it.
// A zero result means the ledger is incomplete, even if the requested
// ticks and history advanced. Rebuild from genesis or use ll_history_step
// without the ledger. Rewind on copies must not append to the live ledger.
int ll_lives_init(void *ctx,LLHistory *h,LLLifeWatch *watch,LLLifeSink sink,void *user);
int ll_lives_step(void *ctx,LLHistory *h,int ticks,LLLifeWatch *watch,LLLifeSink sink,void *user);

#ifdef __cplusplus
}
#endif
