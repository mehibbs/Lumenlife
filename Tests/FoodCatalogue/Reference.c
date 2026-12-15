// Compile the unmodified core separately. Its globals and scratch arrays must
// not be shared with the observer, even when we interleave single ticks.
#include "../../LumenCore/LumenCore.c"

__declspec(dllexport) int reference_begin(void *ctx,unsigned bytes,unsigned seed,unsigned rules){
    return bytes==ll_size()&&ll_init_rules(ctx,seed,rules);
}

__declspec(dllexport) void reference_step(void *ctx){
    ll_step(ctx,1);
}
