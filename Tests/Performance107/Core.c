// The clock links this once. Native timing links two separate DLLs so
// pointers, scratch buffers and RNG state stay with their own revision.
#include <assert.h>
// Replay tests compile the current checkout. The 10.7 timing harness supplies
// an older source export on the include path instead.
#if __has_include("LumenCore/LumenCore.c")
#include "LumenCore/LumenCore.c"
#else
#include "Bridge/LumenCore.c"
#endif

#ifdef ENTRY
#include "../Performance100/NativeApi.h"
static void start(void *ctx,LLHistory *log,unsigned seed,int mode){
    const unsigned rules[]={LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2};
    assert(mode>=0&&mode<4&&ll_init_rules(ctx,seed,rules[mode]));
    ll_history_init(ctx,log);
}
__declspec(dllexport) const NativeApi *ENTRY(void){
    static const NativeApi api={sizeof(LLContext),sizeof(World),sizeof(LLHistory),
        start,ll_step,ll_history_step,ll_valid,ll_hash,ll_tide_hash,ll_social_hash};
    return &api;
}
#else
unsigned review_rng(const void *ctx){return ((const LLContext *)ctx)->state.rng;}
unsigned review_hash(const void *data,unsigned bytes){return shore_hash(data,bytes);}
#endif
