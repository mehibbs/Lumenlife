// A deterministic regression test for the documentary camera in Opal Deep.
// No controlled movement or scripted spawn is provided to the simulation.
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../Bridge/LumenCore.c"

static Mote* actor(int id){
    for(int i=0;i<s.n;i++) if(s.life[i].id==id)return &s.life[i];
    return NULL;
}
int main(void){
    void* w=calloc(1,ll_size());
    assert(w!=NULL);
    ll_init_shore(w,306);
    assert(s.n==30 && actor(6) && actor(6)->gen==1);
    ll_step(w,236);
    assert(actor(6)->meals==0);
    ll_step(w,1);
    assert(actor(6)->meals==1 && actor(6)->flash>0 && ll_hash(w)==2910178298u);
    ll_step(w,6);
    assert(!actor(32));
    ll_step(w,1);
    assert(actor(6)->meals==2 && actor(32) && actor(32)->parent==6 && actor(32)->gen==2);
    ll_step(w,1);
    assert(actor(6)->gifts>0 && actor(32)->gifts>0);
    ll_step(w,32);
    assert(s.tick==277 && actor(32) && actor(6) && ll_hash(w)==3970162592u);
    assert(ll_valid(w));
    int last=0;
    for(int k=278;k<=3500;k++){
        ll_step(w,1);
        if(actor(32))last=k;
        if(k<3500)assert(s.firstLand==0);
    }
    assert(s.firstLand==3500 && ll_hash(w)==2260479629u);
    printf("PASS: Sorrel's first meal 237, Vali's birth 244, mutual exchange 245, handoff 277, first sustained landing 3500. Vali present through %d.\n",last);
    free(w);
    return 0;
}
