// A deterministic regression test for the documentary camera in Opal Deep.
// No controlled movement or scripted spawn is provided to the simulation.
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../LumenCore/LumenCore.c"

static Mote* actor(int id){
    for(int i=0;i<s.n;i++) if(s.life[i].id==id)return &s.life[i];
    return NULL;
}
static void check_mind(void *w,int id){
    const Mote *a=actor(id);
    LLMind m;
    unsigned int before=ll_hash(w),tide=ll_tide_hash(w);
    assert(!ll_mind(w,-1,&m));
    assert(a && ll_mind(w,id,&m));
    assert(m.tick<=ll_tick(w) && m.tick>ll_tick(w)-6);
    assert(!memcmp(m.inputs,a->input[0],sizeof m.inputs));
    assert(!memcmp(m.previous,a->input[0]+IN,sizeof m.previous));
    assert(!memcmp(m.hidden,a->hidden,sizeof m.hidden));
    for(int k=0;k<MOT;k++)
        assert(!memcmp(m.motorWeights[k],a->brain[k]+IN,sizeof m.motorWeights[k]));
    assert(m.error==a->probs[4] && m.change==a->neural[2] && m.change>0);
    assert(before==ll_hash(w) && tide==ll_tide_hash(w));
}
int main(void){
    void* w=calloc(1,ll_size());
    assert(w!=NULL);
    LLMind m;
    ll_init_wild(w,709);
    assert(!ll_mind(w,1,&m));
    ll_step(w,204);
    check_mind(w,1);
    int decision=actor(1)->think;
    float previous[HID];
    memcpy(previous,actor(1)->memory,sizeof previous);
    ll_step(w,decision-ll_tick(w));
    assert(ll_mind(w,1,&m) && m.tick==decision);
    assert(!memcmp(previous,m.previous,sizeof previous));
    check_mind(w,1);
    ll_init_shore(w,306);
    assert(s.n==30 && actor(6) && actor(6)->gen==1);
    ll_step(w,236);
    check_mind(w,6);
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
