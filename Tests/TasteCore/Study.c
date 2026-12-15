// A second translation unit and DLL isolate the research bridge's native
// globals and active lab counters. It always runs the parent rule.
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include <LumenCore/LumenCore.c>

__declspec(dllexport) int study_open(void *world,size_t bytes,unsigned seed,
                                      MealState *state,MealTick *events){
    configure("active");
    return bytes==sizeof(LLContext)&&meal_init(world,state,events,seed,MEAL_ACTIVE,3);
}
__declspec(dllexport) int study_tick(void *world,MealState *state,MealTick *events,LLShoreTick *shore){
    return meal_step(world,state,events,shore);
}
__declspec(dllexport) int study_legacy(void *world,size_t bytes,unsigned rules){
    configure("active");
    if(bytes!=sizeof(LLContext)||!ll_init_rules(world,71038,rules))return 0;
    ll_step(world,16);
    return ll_valid(world);
}
