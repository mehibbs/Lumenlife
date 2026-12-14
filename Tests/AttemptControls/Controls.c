// Compile via Run.ps1. Only the private copy of materials_cost is tapped.
#include <assert.h>
#include <stdio.h>
#include "LumenCore.c"
#include "Attempts.h"
#ifdef NDEBUG
#error Enable assertions for the attempt controls
#endif

static LLContext world,reference;
static const AttemptWindow *at(int first,int holder,int piece,int light){
    const AttemptWindow *found=NULL;
    for(int i=0;i<count;i++){
        const AttemptWindow *w=windows+i;
        if(w->first!=first||w->key.holder!=holder||w->key.piece!=piece||w->key.light.slot!=light)continue;
        assert(!found);
        found=w;
    }
    assert(found&&complete(found));
    return found;
}

static void report(const AttemptWindow *w){
    const AttemptKey *k=&w->key;
    printf("%u/%d #%d born %d reed %d born %d grab %d light %d/%d/%u gap %.6f band %d\n",
        k->seed,k->epoch,k->holder,k->holderBirth,k->piece,k->born,k->grabTick,
        k->light.slot,k->light.born,k->light.generation,w->startGap,w->habitat);
    printf("  %d..%d pushes %d runs %d release %d free decision %d meal %d eater %d intake %.8f flags %d\n",
        w->first,w->last,w->pushes,w->runs,w->release,w->freeChoice,w->meal,w->eater,w->absorbed,w->flags);
    printf("  %d..%d energy %.8f to %.8f delta %+.8f grip %.9f carry %.9f all singles %.8f births %d death %d\n",
        w->first-1,w->through,w->initial,w->initial+w->delta,w->delta,w->grip,w->carry,w->singles,w->births,w->death);
}

static void controls(void){
    assert(ll_init_rules(&world,71003,LL_RULE_WILD));
    ll_step(&world,11520);
    assert(ll_hash(&world)==2065408050u&&ll_tide_hash(&world)==1392446620u&&s.rng==3941445288u);
    assert(ll_valid(&world)&&!ll_social_hash(&world)&&!ll_shore_step(&world,&recordTick));
    assert(ll_init_rules(&world,71003,LL_RULE_WORKING_SHORE_V1));
    ll_step(&world,4000);
    assert(!s.materials.count);
    reference=world;
    count=0;
    while(s.tick<12532){
        read_tick(&world);
        if(s.tick==11520){
            LLShoreHashes h;
            assert(ll_shore_hashes(&world,&h)&&h.rules==89986737u&&h.body==1477722688u&&h.lights==2891057832u);
            assert(ll_hash(&world)==892157655u&&ll_tide_hash(&world)==623247048u&&s.rng==3089029094u);
        }
    }
    assert(ll_valid(&world));
    ll_step(&reference,12532-4000);
    assert(!memcmp(&world,&reference,sizeof world));
    ll_step(&world,0);
    puts("PASS 71003 ordinary wild and Working Shore tick 11520, observer-free replay through 12532");
}

static void continuous(void){
    const AttemptWindow *w=at(12378,140,99,26);
    report(w);
    assert(w->key.holderBirth==11559&&w->key.born==4058&&w->key.grabTick==11868);
    assert(w->key.light.born==12153&&w->key.light.generation==6);
    assert(!w->flags&&w->pushes==59&&w->last==12436&&w->runs==1&&w->decisions==10);
    assert(w->release==12492&&w->meal==12437&&w->eater==140&&associated(w)>0);
    assert(fabsf(w->startGap-11.749556f)<.00001f);
    assert(w->through==12474&&fabs(w->delta-22.89838791)<.00001);
    assert(fabs(w->grip-.030961144)<1e-8&&fabs(w->carry-.176317192)<1e-8);
    assert(w->singles>w->absorbed&&w->grip>0&&w->carry>0);
    int matches=0;
    for(int i=0;i<count;i++)matches+=same_event(&w->key,&windows[i].key);
    assert(matches==1);
    puts("PASS 59 pushes, ten decisions on push ticks, one encounter, one target meal");
}

static void repeats(void){
    const AttemptWindow *a=at(7760,67,32,28),*b=at(8013,67,19,67);
    report(a);report(b);
    assert(distinct(a,b)&&a->release==7763&&b->key.grabTick==7937);
    assert(a->pushes==3&&b->pushes==11&&a->startGap>0&&b->startGap>0);
    assert(a->eater==67&&a->meal==7766&&b->eater==67&&b->meal==8026);
    AttemptWindow other=*b;
    other.key.epoch++;
    assert(!distinct(a,&other));
    other=*b;other.key.holderBirth++;
    assert(!distinct(a,&other));
    other=*b;other.key.rules=LL_RULE_WILD;
    assert(!distinct(a,&other));
    other=*b;other.flags=GAP;
    assert(!distinct(a,&other)&&!associated(&other));
    other=*b;other.through--;
    assert(!complete(&other)&&!associated(&other));
    // Two lights during one grip and a later regrip of the first light.
    a=at(8400,71,31,201);
    b=at(8405,71,31,102);
    const AttemptWindow *again=at(8413,71,31,201);
    assert(same_grip(&a->key,&b->key)&&!distinct(a,b));
    assert(!same_grip(&a->key,&again->key)&&same_light(a->key.light,again->key.light));
    assert(!distinct(a,again)&&a->meal==again->meal&&a->eater==again->eater);
    assert((a->flags&REDIRECTED)&&!associated(a)&&associated(again)>0);
    report(a);report(again);
    const AttemptWindow *miss=at(10942,120,120,262),*later=at(11449,120,27,288);
    report(miss);report(later);
    assert(distinct(miss,later)&&!miss->meal&&!associated(miss)&&later->eater==120);
    assert(miss->habitat==2&&later->habitat==2&&miss->startGap>0&&later->startGap>0);
    assert(miss->runs==2&&miss->pushes==41&&miss->delta<0&&later->delta>0);
    const AttemptWindow *guest=at(9788,104,44,282);
    assert(guest->eater==105&&guest->meal==9793&&associated(guest)>0);
    puts("PASS distinct grips, no meal, other eater, interrupted attribution, partial history and life identity");
}

int main(void){
    controls();
    continuous();
    repeats();
    return 0;
}
