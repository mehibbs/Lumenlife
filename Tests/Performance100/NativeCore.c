// Compile identically against the two unmodified source exports. DLLs keep
// the internal single-threaded simulation pointers and scratch grids apart.
#include <assert.h>
#if __has_include("LumenCore/LumenCore.c")
#include "LumenCore/LumenCore.c"
#else
#include "Bridge/LumenCore.c"
#endif
#include "NativeApi.h"

static void start(void *ctx,LLHistory *log,unsigned int seed,int mode){
    if(mode==ORDINARY)ll_init_wild(ctx,seed);
    else if(mode==SOCIAL)ll_init_social(ctx,seed);
#ifndef REFERENCE
    else if(mode==WORKING){
        int ok=ll_init_rules(ctx,seed,LL_RULE_WORKING_SHORE_V1);
        assert(ok);
    }
#endif
    else assert(0);
    ll_history_init(ctx,log);
}

#ifdef REFERENCE
#define ENTRY native97
#else
#define ENTRY native100
#endif
__declspec(dllexport) const NativeApi *ENTRY(void){
    static const NativeApi api={sizeof(LLContext),sizeof(World),sizeof(LLHistory),
        start,ll_step,ll_history_step,ll_valid,ll_hash,ll_tide_hash,ll_social_hash};
    return &api;
}
