// Included after the observed bridge. The two instruction histories share
// admissions and proposals. Neither can change the native genealogy.
typedef struct {
    int id,costTick;
    float movement,signal;
    LLFoodAllocation inherited,standing;
} Diet;
static Diet actors[MAX];
static FILE *births,*contacts,*constructed;

static void start_trials(void){
    births=table("Births.csv","seed,era,entry,actor,birth,parent,draw,inherited,step,units,reflected,standing,standingReflected");
    contacts=table("Meals.csv","seed,tick,ordinal,era,actor,birth,slot,born,generation,before,fang,rot,movement,signal,"
        "gross,base,ceiling,ordinary,debit,singleOffer,single,hiddenOffer,hidden,balancedOffer,balanced,markerOffer,marker,"
        "mixedOffer,mixed,strongOffer,strong,standingOffer,standing,patchOffer,patch,reverseOffer,reverse,"
        "thirdOffer,third,exchangeOffer,exchange,oppositeOffer,opposite,fullAOffer,fullA,fullBOffer,fullB");
    constructed=table("Caps.csv","seed,tick,actor,slot,born,generation,before,partA,units,ordinary,offered,absorbed,"
        "after,saturation,unconverted,debit");
}
static void end_trials(void){
    finish(births);finish(contacts);finish(constructed);
}

static void admit(int actor,int parent){
    const Mote *a=s.life+actor;
    const Diet *p=parent<0?NULL:actors+parent;
    Diet *d=actors+actor;
    assert(!d->id&&(p?p->id:0)==a->parent);
    d->id=a->id;
    assert(ll_food_birth(&d->inherited,LL_FOOD_YIELD_VERSION,world.seed,s.epoch,a->parent,a->id,
        p?p->inherited.units:0,0));
    assert(ll_food_birth(&d->standing,LL_FOOD_YIELD_VERSION,world.seed,s.epoch,a->parent,a->id,
        p?p->standing.units:0,1));
    const LLFoodAllocation *g=&d->inherited;
    assert(g->draw==d->standing.draw&&g->step==d->standing.step);
    fprintf(births,"%u,%d,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d\n",world.seed,s.epoch,s.tick,
        a->id,a->birth,a->parent,g->draw,g->inherited,g->step,g->units,g->reflected,
        d->standing.units,d->standing.reflected);
}
static void remove_actor(int actor,int last){
    assert(actors[actor].id==s.life[actor].id&&actors[last].id==s.life[last].id);
    actors[actor]=actors[last];
    actors[last]=(Diet){0};
}
static void charge(int actor,float cost){
    Diet *d=actors+actor;
    assert(d->id==s.life[actor].id&&d->costTick!=s.tick);
    d->movement=cost;
    d->signal=(.18f/HZ)*sq(s.life[actor].calls[3]);
    d->costTick=s.tick;
}

static LLContext scratch;
static LLShoreTick receipt;
static float expected[HAB_COUNT],before,debit;
static LLFoodEnergy neutral;
static int meals;
static float price(float base,float ordinary,unsigned partA,int units,float strength,float *offered){
    assert(ll_food_offer(offered,LL_FOOD_YIELD_VERSION,base,ordinary,partA,units,strength));
    return *offered;
}

// Restore every field touched by the native solitary block. All other
// actors, inputs, terrain, RNG and earlier contacts are common to the
// copies. The research counters ignore credit made here.
static LLFoodEnergy bite(int actor,int i,float gross,float base,float start,unsigned partA,int units,float strength){
    const Mote *prior=world.state.life+actor;
    const TideBody *body=world.tide.bodies+actor;
    Mote *a=s.life+actor;
    Light *p=s.lights+i;
    *a=*prior;a->energy=start;
    *p=world.state.lights[i];
    *tide_body(a)=*body;
    memcpy(s.fertility,world.state.fertility,sizeof s.fertility);
    scratch.tide.head=world.tide.head;scratch.tide.count=world.tide.count;
    receipt.meals=0;
    float offered=0;
    assert(copying&&activeContext==&scratch&&shoreRecord==&receipt&&p->type==1&&!watch6);
    // The runner extracts this exact block before adding observation hooks.
    // It declares nutrition and value, changing only the offer to gain().
#include "Bite.inc"
    LLFoodEnergy result;
    assert(ll_food_account(&result,gross,base,base*1.21f,nutrition,offered,value));
    assert(value==mx(0,mn(offered,122-start))&&a->energy==mn(122,start+value));
    assert(a->reward==prior->reward+value&&tide_body(a)->gathered==body->gathered+value);
    assert(tide_body(a)->stolen==body->stolen&&tide_body(a)->recycled==body->recycled);
    if(value>0){
        assert(a->demo==s.tick+2*HZ&&a->flash==1&&a->show==value);
        assert(!memcmp(a->shown,prior->motor,sizeof a->shown));
        if(s.materials.count)assert(a->palm.shown[0]==prior->grip);
    }else{
        assert(a->demo==prior->demo&&a->flash==prior->flash&&a->show==prior->show);
        assert(!memcmp(a->shown,prior->shown,sizeof a->shown)&&a->palm.shown[0]==prior->palm.shown[0]);
    }
    assert(s.rng==world.state.rng&&!p->type&&a->meals==prior->meals+1);
    assert(scratch.tide.head==(world.tide.head+1)%LL_BEATS);
    assert(!memcmp(expected,s.fertility,sizeof expected));
    const LLShoreMeal *record=receipt.meal;
    const LLBeat *beat=scratch.tide.beats+world.tide.head;
    assert(receipt.meals==1&&record->absorbed==value&&record->eater==a->id);
    assert(record->light.slot==i+1&&record->light.born==p->birth&&record->light.generation==world.shore.generation[i]);
    assert(record->x==p->x&&record->y==p->y&&beat->kind==LL_FEED&&beat->a==a->id&&beat->value==value);
    return result;
}

static void before_meal(int actor,int i){
    const LLFoodItem *item=current(i);
    const Mote *a=s.life+actor;
    const Light *light=s.lights+i;
    const TideBody *body=world.tide.bodies+actor;
    const Diet *d=actors+actor;
    assert(d->id==a->id&&d->costTick==s.tick&&activeContext==&world&&shoreRecord==&frame);
    assert(d2(a->x,a->y,light->x,light->y)<sq(rBody(s.life+actor)+7));
    float gross=land(light->x,light->y)?(frontier()?15.f:13.f):10.f;
    float h=elevation(light->x,light->y)-coast();
    float base=gross*(h< -24?1+.24f*night:h<=8?1.16f:h<=32?1.09f:.94f);
    float fang=body->genes[TIDE_FANG],rot=body->genes[TIDE_ROT];
    before=a->energy;
    unsigned part=fraction(i,MIX);
    int units=d->inherited.units,varied=d->standing.units;
    const struct { unsigned partA;int g;float strength; } trials[]={
        {fraction(i,ONE),8,.5f},{fraction(i,TWIN),varied,.5f},{part,0,.5f},{part,units,0},
        {part,units,.5f},{part,units,1},{part,varied,.5f},{fraction(i,PATCH),units,.5f},
        {fraction(i,REVERSE),units,.5f},{fraction(i,EXTRA),units,.5f},
        {1000-part,units,.5f},{part,-units,.5f},{900,8,.5f},{100,8,.5f}
    };
    scratch=world;
    activeContext=&scratch;shoreRecord=&receipt;copying=1;
    habitat_used(light->x,light->y,1);
    memcpy(expected,s.fertility,sizeof expected);
    debit=0;
    for(int k=0;k<HAB_COUNT;k++){
        assert(expected[k]<=world.state.fertility[k]);
        debit+=world.state.fertility[k]-expected[k];
    }
    assert(debit<=.120001f);
    fprintf(contacts,"%u,%d,%d,%d,%d,%d,%u,%u,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
        world.seed,s.tick,meals+1,s.epoch,a->id,a->birth,item->slot,item->born,item->generation,before,
        fang,rot,d->movement,d->signal,gross,base,base*1.21f,base*(1.21f-.31f*fang-.083f*rot),debit);
    for(unsigned k=0;k<sizeof trials/sizeof trials[0];k++){
        LLFoodEnergy result=bite(actor,i,gross,base,before,trials[k].partA,trials[k].g,trials[k].strength);
        assert(result.ordinary==base*(1.21f-.31f*fang-.083f*rot));
        if(k<4){
            assert(result.offered==result.ordinary);
            if(k)assert(!memcmp(&neutral,&result,sizeof result));
            neutral=result; // single, hidden, balanced, finally the inherited marker
        }
        fprintf(contacts,",%.9g,%.9g",result.offered,result.absorbed);
    }
    fputc('\n',contacts);
    // Force partial and zero credit at the first observed contact only.
    // These rows never enter the historical counts.
    if(!logbook.count[1].eaten)for(int start=120;start<=122;start+=2)for(int p=100;p<=900;p+=800){
        LLFoodEnergy e=bite(actor,i,gross,base,(float)start,p,8,.5f);
        assert(e.absorbed==122-start&&s.life[actor].energy==122);
        fprintf(constructed,"%u,%d,%d,%u,%u,%u,%d,%d,8,%.9g,%.9g,%.9g,122,%.9g,%.9g,%.9g\n",
            world.seed,s.tick,a->id,item->slot,item->born,item->generation,start,p,
            e.ordinary,e.offered,e.absorbed,e.saturation,e.unconverted,debit);
    }
    copying=0;activeContext=&world;shoreRecord=&frame;
}

// The observed world takes the inert path every time. The separate
// reference DLL includes no food code, observer or research counters.
static float marker(float ordinary){
    assert(!memcmp(&ordinary,&neutral.ordinary,sizeof ordinary));
    return neutral.offered;
}
static void paid(int actor,int i,float ordinary,float value){
    const Mote *a=s.life+actor;
    assert(!memcmp(expected,s.fertility,sizeof expected));
    assert(value==neutral.absorbed&&value==mx(0,mn(ordinary,122-before))&&a->energy==mn(122,before+value));
    logbook.absorbed+=value;
    logbook.zero+=value==0;
    assert(shoreRecord==&frame&&frame.meals==meals++);
    depart(i,0);
}
