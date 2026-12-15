// Locate a real 5.0 imitation event for the *next* experiment. This is
// observation only. There is no counterfactual or teaching intervention.
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../LumenCore/LumenCore.c"
static const Mote* observed(int id){
    for(int j=0;j<s.n;j++)if(s.life[j].id==id)return s.life+j;
    return NULL;
}
int main(void){
    LLContext *ctx=calloc(1,ll_size());
    LLHistory *h=calloc(1,sizeof(LLHistory));
    assert(ctx&&h);
    ll_init_shore(ctx,306);ll_history_init(ctx,h);
    int before=0,contact=0,last=0,loss=0;
    puts("tick,epoch,id,parent,founder,generation,age_ticks,teacher,lessons,meals,energy,held_frond,grip_decisions,events,world_hash");
    for(int tick=1;tick<=11520;tick++){
        int old=h->total;
        ll_history_step(ctx,h,1);
        const Mote *pupil=observed(61);
        if(pupil)last=tick;
        if(tick==6069){assert(pupil);before=pupil->lessons;}
        if(tick==6070){
            for(int j=old;j<h->total;j++){
                LLMemory e=h->events[j%LL_HISTORY_CAP];
                if(e.a==61&&e.b==48&&e.type==LL_TAUGHT)contact++;
            }
            assert(pupil&&contact==1&&pupil->lessons==before+1&&pupil->mentor==48);
            assert(pupil->parent==52&&observed(48));
        }
        if(tick==6178)assert(pupil&&!observed(48));
        if(tick>8751&&tick<=8941&&!loss&&!observed(65))loss=tick;
        if(tick==8929){
            LLMemory e=h->events[(h->total-1)%LL_HISTORY_CAP];
            assert(e.type==LL_DIED&&e.a==65&&e.tick==tick&&loss==tick);
        }
        if(tick==8941)assert(observed(73)&&observed(73)->parent==65&&loss==8929);
        if(tick==6069||tick==6070||tick==6076||tick==6178||tick==8115||tick==8751||tick==8769||tick==loss||tick==8941||tick==11520){
            const unsigned digest=ll_hash(ctx);
            for(int j=0;j<h->count;j++){
                const LLPerson *p=h->people+j;
                int who=p->id;
                if(tick<8115?(who!=61&&who!=48&&who!=52):(who!=51&&who!=65&&who!=73&&who!=61))continue;
                const Mote *a=observed(who);
                assert(a);
                printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.8g,%d,%d,%d,%u\n",
                   tick,s.epoch,who,p->parent,p->root,p->gen,tick-a->birth,a->mentor,a->lessons,a->meals,
                   a->energy,a->holding,a->palm.decisions,h->total,digest);
            }
        }
    }
    assert(contact==1&&last==8847&&ll_hash(ctx)==1634034152u);
    free(h);free(ctx);
    return 0;
}