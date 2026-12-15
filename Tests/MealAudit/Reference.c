// Build this untouched interpreter in its own module with its own globals.
#include "../../LumenCore/LumenCore.c"

__declspec(dllexport) int reference_open(void *ctx,unsigned bytes,unsigned seed,LLHistory *history){
    if(bytes!=ll_size()||!ll_init_rules(ctx,seed,LL_RULE_BLUEPRINT))return 0;
    ll_history_init(ctx,history);
    return 1;
}

__declspec(dllexport) void reference_step(void *ctx,LLHistory *history){
    ll_history_step(ctx,history,1);
}
