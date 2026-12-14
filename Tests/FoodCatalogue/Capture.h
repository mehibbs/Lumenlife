#pragma once
// Included only in the temporary observer build. No writes to the engine,
// no RNG calls and no change to the amount passed to gain().
#include "Examples.h"
_Static_assert(LL_FOOD_SLOTS==FOOD&&sizeof(LLFoodTag)==8,"Food slot budget");
static uint shore_hash_add(uint h,const void *data,usize size);

enum { EATEN, EXPIRED, BLIGHTED, ENDS };
typedef struct {
    int arrivals,removed[ENDS];
    double gross,base,ceiling,offered,absorbed,saturation,unconverted,debit;
} Account;
typedef struct {
    LLFoodBook book;
    uint32_t run;
    int mark,mutations;
    int marker[MAX],actor[MAX];
    LLFoodTag tag[FOOD];
    // Test-only observations. Older rules have no native generation.
    unsigned generation[FOOD];
    LLFoodItem origin[FOOD];
    int attempts[3],allocated[3],removed[3][ENDS],last;
    uint32_t schedule,labels;
    // Thousandths of a light at arrival. No energy is credited here.
    int incomingA[LL_FOOD_CAP],totalA;
    Account bySource[LL_FOOD_CAP],all;
    LLFoodCue cue;
    int decisions,hidden,occluded;
    LLFoodMeal meal[FOOD];
    int count,zero;
    float before[HAB_COUNT],balance,reward,gathered;
} FoodWatch;
static FoodWatch audit;

static void start_watch(unsigned seed,unsigned rules,const LLFoodCatalogue *table,unsigned run,int mark){
    memset(&audit,0,sizeof audit);
    if(!table)return; // entire disabled block stays zero
    assert(run&&ll_food_open(&audit.book,seed,rules,table));
    audit.run=run;audit.mark=mark;
    audit.schedule=audit.labels=2166136261u;
}

static LLFoodEvent event_for(const Mote *a){
    assert(a->id==audit.actor[a-s.life]);
    return (LLFoodEvent){audit.book.world,audit.run,s.epoch,s.tick,a->id,a->birth};
}

// A neutral inherited marker. This domain and the assignment stream share
// no draws. Founders start at zero. Every bud steps once, reflected at +/-8.
static void watch_birth(Mote *a,Mote *parent){
    if(!audit.run)return;
    int i=slot(a);
    audit.actor[i]=a->id;
    audit.marker[i]=0;
    if(!audit.mark||!parent)return;
    assert(audit.actor[slot(parent)]==a->parent);
    uint key=hash(hash(activeContext->seed^LL_FOOD_VERSION^0x44494731u)^s.epoch);
    key=hash(hash(key^a->parent)^a->id);
    int v=audit.marker[slot(parent)]+((key&1)?1:-1);
    audit.marker[i]=v>8?16-v:v< -8?-16-v:v;
    audit.mutations++;
}
static void watch_remove(int i,int last){
    if(!audit.run)return;
    audit.marker[i]=audit.marker[last];audit.marker[last]=0;
    audit.actor[i]=audit.actor[last];audit.actor[last]=0;
}

static Account *source_account(uint16_t id){
    for(int j=0;j<audit.book.table.sources;j++)
        if(audit.book.table.source[j].id==id)return audit.bySource+j;
    assert(0);
    return NULL;
}
static void watch_added(int i){
    if(!audit.run)return;
    const Light *p=s.lights+i;
    assert(p->type==1||p->type==2);
    assert(!audit.tag[i].era&&p->birth==s.tick);
    audit.allocated[p->type]++;
    audit.last=i;
    unsigned generation=++audit.generation[i];
    if(activeContext->shore.rules)assert(activeContext->shore.generation[i]==generation);
    const uint32_t key[]={s.epoch,i+1,generation};
    audit.schedule=shore_hash_add(audit.schedule,key,sizeof key);
    audit.schedule=shore_hash_add(audit.schedule,p,sizeof *p);
    if(p->type!=1)return;
    LLFoodItem *item=audit.origin+i;
    assert(ll_food_assign(&audit.book,s.epoch,i+1,s.tick,generation,p->x,p->y,item));
    audit.tag[i]=item->tag;
    audit.labels=shore_hash_add(audit.labels,&item->tag,sizeof item->tag);
    Account *source=source_account(item->tag.source);
    const LLFoodProfile *profile=ll_food_profile(&audit.book.table,item->tag.profile);
    assert(profile);
    audit.incomingA[source-audit.bySource]+=profile->partA;
    audit.totalA+=profile->partA;
    source->arrivals++;
    audit.all.arrivals++;
}

static const LLFoodItem *live_item(int i){
    const Light *p=s.lights+i;
    assert(p->type==1);
    unsigned generation=activeContext->shore.rules?activeContext->shore.generation[i]:audit.generation[i];
    const LLFoodItem *item=audit.origin+i;
    assert(ll_food_resolve(&audit.book,item,i+1,p->birth,generation,audit.tag[i]));
    return item;
}
static void watch_end(int i,int cause){
    int type=s.lights[i].type;
    if(!audit.run||!type)return;
    audit.removed[type][cause]++;
    if(type==1){
        const LLFoodItem *item=live_item(i);
        source_account(item->tag.source)->removed[cause]++;
        audit.all.removed[cause]++;
        audit.tag[i]=(LLFoodTag){0};
        audit.origin[i]=(LLFoodItem){0};
    }else assert(!audit.tag[i].era);
}

// Sample the native nearest index at the moment of the decision. Reading
// a->light would give the paired light. Remains can displace the single.
static void watch_cue(Mote *a,int i,int remains,float attenuation){
    if(!audit.run)return;
    LLFoodCue *cue=&audit.cue;
    *cue=(LLFoodCue){0};
    cue->decision=event_for(a);
    if(i>=0)cue->nearest=*live_item(i);
    cue->state=remains?LL_FOOD_REMAINS:i<0?LL_FOOD_ABSENT:LL_FOOD_MASKED;
    if(cue->state==LL_FOOD_MASKED){cue->attenuation=attenuation;audit.hidden++;}
    audit.decisions++;audit.occluded+=remains;
}

static void watch_before(Mote *a){
    if(!audit.run)return;
    memcpy(audit.before,s.fertility,sizeof audit.before);
    audit.balance=a->energy;audit.reward=a->reward;audit.gathered=tide_body(a)->gathered;
}
static void add_energy(Account *b,const LLFoodMeal *m){
    const LLFoodEnergy *e=&m->energy;
    b->gross+=e->gross;b->base+=e->base;b->ceiling+=e->ceiling;b->offered+=e->offered;
    b->absorbed+=e->absorbed;b->saturation+=e->saturation;b->unconverted+=e->unconverted;
    b->debit+=m->habitatDebit;
}
static void watch_paid(Mote *a,int i,float ordinary,float value){
    if(!audit.run)return;
    assert(audit.count<FOOD);
    LLFoodMeal *m=audit.meal+audit.count++;
    const Light *p=s.lights+i;
    m->contact=event_for(a);m->item=*live_item(i);
    m->x=p->x;m->y=p->y;m->before=audit.balance;m->after=a->energy;
    assert(d2(a->x,a->y,p->x,p->y)<sq(rBody(a)+7));
    float gross=land(p->x,p->y)?(frontier()?15.f:13.f):10.f;
    float base=gross,ceiling=gross;
    if(wild_sea()){
        float h=elevation(p->x,p->y)-coast();
        base*=h< -24?1+.24f*night:h<=8?1.16f:h<=32?1.09f:.94f;
        ceiling=base*1.21f;
        const float *genes=tide_body(a)->genes;
        assert(ordinary==base*(1.21f-.31f*genes[TIDE_FANG]-.083f*genes[TIDE_ROT]));
    }else assert(ordinary==gross);
    assert(ll_food_account(&m->energy,gross,base,ceiling,ordinary,ordinary,value));
    assert(value==mx(0,mn(ordinary,122-m->before))&&m->after==mn(122,m->before+value));
    assert(a->reward==audit.reward+value&&tide_body(a)->gathered==audit.gathered+value);
    if(value)assert(a->show==value&&a->demo==s.tick+2*HZ);
    else audit.zero++;
    float debit=0;
    for(int j=0;j<HAB_COUNT;j++){
        assert(audit.before[j]>=s.fertility[j]);
        debit+=audit.before[j]-s.fertility[j];
    }
    assert(debit<=.120001f);m->habitatDebit=debit;
    add_energy(&audit.all,m);add_energy(source_account(m->item.tag.source),m);
    watch_end(i,EATEN);
}
