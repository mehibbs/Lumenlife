// Untouched rule 110, its own simulation scratch space and lab counters.
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include "../../LumenCore/LumenCore.c"

__declspec(dllexport) int meal_reference_init(void *world,size_t bytes,unsigned seed){
    configure("active");
    return bytes==sizeof(LLContext) && ll_init_rules(world,seed,LL_RULE_BLUEPRINT);
}
__declspec(dllexport) int meal_reference_step(void *world,LLShoreTick *shore){
    return ll_shore_step(world,shore);
}
__declspec(dllexport) int meal_reference_lab(const void *data,size_t bytes){
    return bytes<=sizeof lab && !memcmp(&lab,data,bytes);
}
