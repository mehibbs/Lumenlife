#include "../../LumenCore/Core/tip_line.h"
#include "../../LumenCore/LumenCore.c"

_Static_assert(sizeof(LLTipLife)==32,"Tip life storage");

unsigned tip_rng(const void *world){
    return ((const LLContext *)world)->state.rng;
}

// Reconstruct either draw with the existing native hash, outside the helper.
unsigned tip_draw(unsigned seed,int epoch,int parent,int child,unsigned ordinal){
    unsigned words[]={seed^0x54495001u,(unsigned)epoch,(unsigned)parent,(unsigned)child,ordinal};
    unsigned result=0;
    for(unsigned i=0;i<5;i++)result=hash(result^words[i]);
    return result;
}

// Drive the same callback across the C / C++ boundary.
int tip_sink(void *user,int tick,int id,const LLEntry *entry){
    return ll_tip_line_sink(user,tick,id,entry);
}
