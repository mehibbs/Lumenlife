// Compile twice against independent Git exports. Only the caller supplies
// rule numbers. Keep both revisions on identical compiler flags and ABI.
#include <assert.h>
#include "Bridge/LumenCore.c"
#include "../Performance100/NativeApi.h"

static void begin(void *world,LLHistory *history,unsigned seed,int rule){
    assert(ll_init_rules(world,seed,rule)&&ll_rules(world)==(unsigned)rule);
    ll_history_init(world,history);
}
__declspec(dllexport) const NativeApi *ENTRY(void){
    static const NativeApi api={sizeof(LLContext),sizeof(World),sizeof(LLHistory),
        begin,ll_step,ll_history_step,ll_valid,ll_hash,ll_tide_hash,ll_social_hash};
    return &api;
}
