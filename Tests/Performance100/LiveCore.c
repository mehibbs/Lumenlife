// The two counter calls in the scratch engine run on the game thread.
#include "LiveTrace.h"
static const void *live100_world;
static Live100Counts live100_totals;
#if __has_include("LumenCore/LumenCore.c")
#include "LumenCore/LumenCore.c"
#else
#include "Bridge/LumenCore.c"
#endif

void live100_begin(const void *world){
    live100_world=world;
    live100_totals=(Live100Counts){0,0,2166136261u};
}
Live100Counts live100_counts(void){return live100_totals;}
unsigned int live100_rng(const void *world){return ((const LLContext*)world)->state.rng;}
unsigned int live100_history(const void *record){return shore_hash(record,sizeof(LLHistory));}
