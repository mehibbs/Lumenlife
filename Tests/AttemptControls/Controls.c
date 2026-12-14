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
    if(w->pushes)printf("  %d..%d pushes %d runs %d release %d free decision %d meal %d eater %d intake %.8f associated %.8f flags %d\n",
        w->first,w->last,w->pushes,w->runs,w->release,w->freeChoice,w->meal,w->eater,w->absorbed,associated(w),w->flags);
    else puts("  hands free at start, no displacement of the selected light");
    printf("  %d..%d energy %.8f to %.8f delta %+.8f grip %.9f carry %.9f all singles %.8f births %d death %d\n",
        w->first-1,w->through,w->initial,w->initial+w->delta,w->delta,w->grip,w->carry,w->singles,w->births,w->death);
    printf("  original grip only, %d charged ticks, pressure cost %.9f carry cost %.9f\n",
        w->heldTicks,w->heldGrip,w->heldCarry);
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
    assert(w->heldTicks==97&&w->singles==2.*w->absorbed&&w->grip>0&&w->carry>0);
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
    assert(b->births==1&&b->delta<0);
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
    assert(a->release==8407&&again->key.grabTick==8413&&again->eater==71&&again->meal==8422);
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

// An independent exhaustive check on completed geometry. A light's
// distance from the mouth and a free reed's distance from the hand are
// different observations. Neither implies a new motor decision.
static int available(Mote *a){
    assert(a&&!a->holding);
    float arm=rBody(a)*(1.06f+.52f*a->reach);
    float x=a->x+arm*cs(a->angle),y=a->y+arm*sn(a->angle);
    float limit2=sq(6.f+9.f*a->reach);
    int found=0;
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        if(p->owner)continue;
        float d=mat_separation(x,y,p);
        if(d<limit2){limit2=d;found=i+1;}
    }
    return found;
}

// Matched one-tick copies. The hand can reach a free reed and its far
// side passes near a single light. Pressing exactly at threshold costs
// energy but cannot pick it up. A stronger grip draws the shaft away.
static void physical(void){
    count=0;
    assert(ll_init_rules(&world,709,LL_RULE_WORKING_SHORE_V1));
    s.tick=8000;s.firstLand=3600;s.n=1;s.deaths=29;
    memset(topo,200,sizeof topo);
    memset(world.shore.pair+1,0,MAX-1);
    memset(s.lights,0,sizeof s.lights);
    Mote *a=s.life;
    a->x=480;a->y=360;a->angle=0;a->energy=64;
    a->birth=7400;a->think=s.tick+6;a->gene[2]=a->reach=a->power=.5f;
    a->grip=.15f;
    s.materials.controls=MAT_NO_COVER;
    s.materials.count=1;
    LLFrond *p=s.materials.pieces;
    p->x=504;p->y=360;p->angle=.5f*PI;p->width=8;p->half=20;p->born=s.tick;
    s.lights[0]=(Light){508.25f,360,1,s.tick};world.shore.generation[0]=1;
    assert(available(a)==1&&ll_valid(&world));
    reference=world;
    read_tick(&world);
    assert(!a->holding&&!recordTick.hauls&&!recordTick.effects&&!recordTick.meals);
    const Charge paid=payments[0];
    assert(paid.grip>0&&!paid.carry);
    float pressed=a->energy;
    world=reference;a->grip=0;
    read_tick(&world);
    assert(a->energy>pressed&&fabsf(a->energy-pressed-paid.grip)<.000004f);
    world=reference;a->grip=.8f;
    read_tick(&world);
    assert(a->holding==1&&recordTick.hauls==1&&!recordTick.effects&&p->x<504);
    assert(payments[0].grip>0&&payments[0].carry>0);
    // An impossible prior generation stays excluded, even if a later
    // sample could otherwise be mistaken for the start of the motion.
    LLShoreEffect bad={.holder=a->id,.reed={1,8000},.light={1,8000,2}};
    push(&bad);
    assert(count==1&&windows[0].flags==NO_PRIOR_LIGHT&&!windows[0].pushes);
    count=0;
    a->grip=-.5f;
    read_tick(&world);
    assert(!a->holding&&payments[0].carry>0&&!payments[0].grip);
    assert(recordTick.haul[0].release==LL_SHORE_RELEASE_GRIP&&!recordTick.effects);
    assert(existed((LLShoreLight){1,8000,1})&&!existed((LLShoreLight){1,8000,2}));
    world=reference;a->energy=.001f;
    AttemptWindow depleted={.key={709,100,s.epoch,a->id,a->birth,0,0,0,{1,8000,1}},
        .first=8001,.through=s.tick,.initial=a->energy};
    read_tick(&world);observe(&depleted);
    assert(depleted.death==8001&&depleted.delta==-depleted.initial&&depleted.grip>0);
    AttemptWindow incomplete=depleted;
    incomplete.through--;
    recordTick.scope.complete=0;
    observe(&incomplete);
    assert((incomplete.flags&GAP)&&!associated(&incomplete));
    recordTick.scope.complete=1;
    recordTick.unresolved=1;
    incomplete=depleted;
    incomplete.through--;
    observe(&incomplete);
    assert((incomplete.flags&UNRESOLVED)&&!associated(&incomplete));
    puts("PASS threshold debit once, held miss, release charge, generation mismatch and zero terminal energy");
}

static void amounts(const AttemptWindow *w,double gap,double delta,double grip,double carry){
    assert(fabs(w->startGap-gap)<.000001&&fabs(w->delta-delta)<.000001);
    assert(fabs(w->grip-grip)<1e-8&&fabs(w->carry-carry)<1e-8);
}

static void selected(void){
    assert(ll_init_rules(&world,709,LL_RULE_WORKING_SHORE_V1));
    ll_step(&world,3889);
    assert(!s.materials.count);
    count=0;
    reference=world;
    while(s.tick<9403)read_tick(&world);
    assert(available(living(104))==176);
    read_tick(&world);
    Mote *a=living(104);
    assert(s.tick==9404&&a&&a->birth==8735&&!available(a)&&a->think==9406);
    assert(charge(104)&&!charge(104)->grip&&!charge(104)->carry);
    assert(ll_hash(&world)==2406786339u&&ll_tide_hash(&world)==2605097947u);
    LLShoreLight target;
    float x,y;
    assert(ll_shore_light(&world,169,&target,&x,&y)&&target.born==8986&&target.generation==6);
    AttemptWindow freeHand={.key={709,100,s.epoch,104,a->birth,0,0,0,target},
        .first=s.tick+1,.through=s.tick,.initial=a->energy,
        .startGap=root(d2(a->x,a->y,x,y))-(rBody(a)+7),.habitat=reed_band(elevation(x,y)-coast())};
    while(s.tick<10160){
        read_tick(&world);
        if(s.tick==9405){
            assert(!available(living(104))&&!charge(104)->grip&&!charge(104)->carry);
            assert(ll_hash(&world)==909101686u&&ll_tide_hash(&world)==3255064248u);
        }
        if(s.tick==9621)assert(ll_hash(&world)==89274771u&&ll_tide_hash(&world)==1696693231u);
        if(s.tick==10064)assert(ll_hash(&world)==3729036376u&&ll_tide_hash(&world)==3234209776u);
        if(!complete(&freeHand)){
            for(int i=0;i<recordTick.effects;i++)assert(!same_light(recordTick.effect[i].light,target));
            observe(&freeHand);
        }
        if(s.tick==9600){
            assert(ll_hash(&world)==2052352365u&&ll_tide_hash(&world)==1098438677u&&s.rng==1686716323u);
        }
        if(s.tick==9622||s.tick==10090){
            const Charge *q=charge(104);
            assert(q&&q->piece==(s.tick==9622?139:136)&&q->carry>0&&!living(104)->holding);
        }
    }
    report(&freeHand);
    assert(complete(&freeHand)&&!freeHand.flags&&!freeHand.meal&&!freeHand.expired&&!freeHand.pushes);
    assert(freeHand.singles>0&&freeHand.delta>0&&freeHand.carry>0);
    amounts(&freeHand,6.854332,22.59643555,.001848348,.010647420);
    const AttemptWindow *one=at(9621,104,139,304),*two=at(10064,104,136,199);
    report(one);report(two);
    assert(distinct(one,two)&&!distinct(&freeHand,one)&&one->key.holderBirth==8735);
    assert(one->freeChoice==9628&&one->through==9717&&two->through==10160&&freeHand.through==9501);
    assert(one->habitat==5&&two->habitat==5&&freeHand.habitat==5);
    assert(one->key.born==3890&&one->key.grabTick==9620&&one->release==9622);
    assert(one->key.light.born==9350&&one->key.light.generation==4);
    assert(one->pushes==1&&!one->meal&&!one->expired&&!associated(one));
    assert(one->heldTicks==2&&one->carry>one->heldCarry&&one->singles>0);
    amounts(one,18.171949,13.28077698,.007401981,.076179753);
    assert(two->key.born==3890&&two->key.grabTick==10062&&two->release==10090);
    assert(two->key.light.born==8834&&two->key.light.generation==5);
    assert(two->pushes==26&&two->last==10089&&two->heldTicks==27);
    assert(two->eater==104&&two->meal==10095&&associated(two)>0&&two->carry>two->heldCarry);
    assert(fabs(two->absorbed-13.56392097)<.000001&&two->singles==two->absorbed);
    amounts(two,16.767759,11.63919067,.006295814,.168457388);
    assert(ll_valid(&world));
    ll_step(&reference,10160-3889);
    assert(!memcmp(&world,&reference,sizeof world));
    puts("PASS 709 #104 hands free, distinct grip and light keys, failed push, 26 pushes and one meal after release");
}

// Isolate the last move of one series. All prior movements, including
// those of other lights, remain in both copies. Compare the next feeding
// opportunity only, before another movement can intervene.
static float recipient(const LLShoreTick *tick,LLShoreLight key,int id){
    assert(tick->scope.complete&&tick->scope.tick==6244&&tick->scope.epoch==1);
    int n=0;
    float intake=0;
    for(int i=0;i<tick->meals;i++)if(same_light(tick->meal[i].light,key)){
        assert(tick->meal[i].eater==id);
        n++;
        intake=tick->meal[i].absorbed;
    }
    for(int i=0;i<tick->effects;i++)assert(!same_light(tick->effect[i].light,key));
    assert(n==1&&intake>0);
    return intake;
}

static void changed_eater(void){
    static LLContext off;
    static LLShoreTick next;
    assert(ll_init_rules(&world,71002,LL_RULE_WORKING_SHORE_V1));
    ll_step(&world,4000);
    assert(!s.materials.count);
    count=0;
    while(s.tick<6243)read_tick(&world);
    LLShoreLight key={159,4877,4};
    const LLShoreEffect *e=NULL;
    for(int i=0;i<recordTick.effects;i++)if(same_light(recordTick.effect[i].light,key)){
        assert(!e);
        e=recordTick.effect+i;
    }
    assert(e&&e->holder==61&&e->reed.slot==93&&e->reed.born==4007&&e->contenders==1);
    assert(existed(key)&&e->fromX==prior.lights[158].x&&e->fromY==prior.lights[158].y);
    off=reference=world;
    assert(ll_shore_undo(&off,e,6243));
    reference.state.lights[158]=prior.lights[158];
    assert(!memcmp(&reference,&off,sizeof off));
    assert(ll_shore_step(&off,&next));
    int mouths=0;
    for(int i=0;i<next.mouths;i++)if(next.mouth[i].id==61){
        const LLShoreMouth *m=next.mouth+i;
        assert(d2(m->x,m->y,e->fromX,e->fromY)<sq(m->radius));
        assert(d2(m->x,m->y,e->toX,e->toY)>=sq(m->radius));
        mouths++;
    }
    assert(mouths==1&&ll_valid(&off));
    float suppressed=recipient(&next,key,61);
    ll_step(&world,0);
    read_tick(&world);
    float moved=recipient(&recordTick,key,56);
    while(s.tick<6335)read_tick(&world);
    const AttemptWindow *w=at(6239,61,93,159);
    report(w);
    assert(w->last==6243&&w->pushes==5&&w->runs==1&&!w->flags);
    assert(associated(w)==moved&&w->eater==56&&w->meal==6244&&same_light(w->key.light,key));
    assert(w->key.grabTick==6064&&w->key.holderBirth==6049&&w->habitat==2);
    amounts(w,4.754072,19.84730911,.046952743,.202052471);
    assert(moved==11.6662359f&&suppressed==11.4998503f);
    printf("PASS 71002 #61 fifth push at 6243, light 159 at 6244 with move #56 %.8f, without #61 %.8f\n",
           moved,suppressed);
}

int main(void){
    controls();
    continuous();
    repeats();
    printf("PASS %d individual energy records match in 71003\n",verified);
    physical();
    verified=0;
    selected();
    printf("PASS %d individual energy records match in 709\n",verified);
    verified=0;
    changed_eater();
    printf("PASS %d individual energy records match in 71002\n",verified);
    return 0;
}
