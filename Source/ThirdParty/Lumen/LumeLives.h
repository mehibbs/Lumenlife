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

// Use only with freshly initialised worlds. The regular ll_history_step
// remains available for replay, previews and counterfactual branches.
// Zero reports an incomplete ledger. Start a fresh watch before collecting again.
int ll_lives_init(void *ctx,LLHistory *h,LLLifeWatch *watch,LLLifeSink sink,void *user);
int ll_lives_step(void *ctx,LLHistory *h,int ticks,LLLifeWatch *watch,LLLifeSink sink,void *user);

#ifdef __cplusplus
}
#endif
