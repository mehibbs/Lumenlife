#include "../../Bridge/Core/tip_line.h"
#include "../../Bridge/LumenCore.c"

_Static_assert(sizeof(LLTipLife)==32,"Tip life storage");

unsigned tip_rng(const void *world){
    return ((const LLContext *)world)->state.rng;
}

// Drive the same callback across the C / C++ boundary.
int tip_sink(void *user,int tick,int id,const LLEntry *entry){
    return ll_tip_line_sink(user,tick,id,entry);
}
