// Included at the end of the scratch bridge, with access to the native
// arithmetic and phase order. Keep all mutable study data out of LLContext.
#include <assert.h>
#ifdef NDEBUG
#error Meal research requires assertions
#endif
_Static_assert(MEAL_ACTORS==MAX && MEAL_SLOTS==FOOD && HZ==16,"Check meal pool sizes");
_Static_assert(MEAL_SUPPLIES>=2*FOOD+64,"Check single-tick record capacity");

static MealTick *mealFrame;
static MealSink mealSink;
static void *mealUser;
static void meal_listen(MealSink callback,void *user){
    assert(!mealState);
    mealSink=callback;
    mealUser=user;
}
static void meal_emit(int event,int index){
    mealFrame->era=s.epoch;
    assert(mealFrame->tick==s.tick);
    if(mealSink)mealSink(mealUser,mealFrame,event,index);
}

static void meal_supply(int kind,int type,int actor,const MealLight *light){
    int n=mealFrame->supplies++;
    assert(n<MEAL_SUPPLIES);
    MealSupply *row=mealFrame->supply+n;
    *row=(MealSupply){s.tick,s.epoch,kind,type,actor,{0}};
    if(light)row->light=*light;
    meal_emit(MEAL_SUPPLY_EVENT,n);
}

static void meal_arrive(int index){
    const Light *p=s.lights+index;
    MealLight *light=mealState->light+index;
    assert(!light->type && p->birth==s.tick && (p->type==1||p->type==2));
    unsigned generation=activeContext->shore.generation[index];
    light->type=p->type;
    light->x=p->x;
    light->y=p->y;
    light->expires=(p->birth/HZ+(p->type==1?87:113))*HZ;
    if(p->type==1){
        assert(ll_food_assign(&mealState->book,s.epoch,index+1,s.tick,generation,p->x,p->y,&light->item));
    }else{
        // Same native slot pool. A pearl has a creation key and no composition.
        light->item=(LLFoodItem){mealState->book.world,{s.epoch,0,0},index+1,s.tick,generation,p->x,p->y};
    }
    meal_supply(MEAL_ARRIVED,p->type,0,light);
}
static void meal_reject(int type){
    meal_supply(MEAL_REJECTED,type,0,NULL);
}
static void meal_depart(int index,int kind,int actor){
    MealLight *light=mealState->light+index;
    const Light *p=s.lights+index;
    assert(light->type && light->type==p->type && light->item.born==(unsigned)p->birth);
    assert(light->item.generation==activeContext->shore.generation[index]);
    assert(light->x==p->x && light->y==p->y);
    assert(kind==MEAL_EXPIRED?s.tick==light->expires:s.tick<light->expires);
    meal_supply(kind,p->type,actor,light);
    // A later allocation, even on this tick, starts a fresh encounter.
    if(p->type==1){
        uint32_t keep=~(1u<<(index%32));
        for(int j=0;j<s.n;j++)mealState->seen[j][index/32]&=keep;
    }
    memset(light,0,sizeof *light);
}
static void meal_push(int index){
    int n=mealFrame->pushes++;
    assert(n<FOOD && shoreRecord && shoreRecord->effects==n+1);
    const LLShoreEffect *move=shoreRecord->effect+n;
    MealLight *light=mealState->light+index;
    assert(move->light.slot==index+1 && light->type==1);
    assert(move->light.born==(int)light->item.born && move->light.generation==light->item.generation);
    assert(move->fromX==light->x && move->fromY==light->y);
    light->x=move->toX;
    light->y=move->toY;
    light->pushes++;
    mealFrame->push[n]=(MealPush){s.tick,s.epoch,light->item,*move};
    meal_emit(MEAL_PUSH_EVENT,n);
}

static void meal_admit(int index,int parent){
    const Mote *a=s.life+index;
    const MealBirth *prior=parent<0?NULL:mealState->actor+parent;
    MealBirth *row=mealState->actor+index;
    assert(!row->id && a->parent==(prior?prior->id:0));
    row->id=a->id;
    row->era=s.epoch;
    row->entry=s.tick;
    row->birth=a->birth;
    row->parent=a->parent;
    row->parentOrigin=prior?prior->origin:0;
    row->gene.version=LL_FOOD_YIELD_VERSION;
    if(mealState->arm!=MEAL_BALANCED){
        int inherited=prior?prior->gene.units:0;
        int standing=mealState->arm==MEAL_STANDING;
        assert(ll_food_birth(&row->gene,LL_FOOD_YIELD_VERSION,activeContext->seed,
                             s.epoch,a->parent,a->id,inherited,standing));
    }
    row->applied=mealState->arm>=MEAL_ACTIVE?row->gene.units:0;
    row->origin=!prior||row->gene.step?a->id:prior->origin;
    int n=mealFrame->births++;
    assert(n<MAX);
    mealFrame->birth[n]=*row;
    meal_emit(MEAL_BIRTH_EVENT,n);
}
static void meal_remove(int index,int last){
    MealBirth *row=mealState->actor+index;
    assert(row->id==s.life[index].id && mealState->actor[last].id==s.life[last].id);
    int n=mealFrame->deaths++;
    assert(n<MAX);
    mealFrame->death[n]=(MealDeath){s.tick,s.epoch,row->id,row->birth,row->origin,row->gene.units,row->applied};
    meal_emit(MEAL_DEATH_EVENT,n);
    if(index!=last){
        *row=mealState->actor[last];
        memcpy(mealState->seen[index],mealState->seen[last],sizeof mealState->seen[index]);
    }
    memset(mealState->actor+last,0,sizeof *row);
    memset(mealState->seen[last],0,sizeof mealState->seen[last]);
}
static void meal_charge(int index,float movement){
    const Mote *a=s.life+index;
    int n=mealFrame->costs++;
    assert(n<MAX && mealState->actor[index].id==a->id);
    float signal=(.18f/HZ)*sq(a->calls[3]);
    mealFrame->cost[n]=(MealCost){s.tick,s.epoch,a->id,a->birth,movement,signal};
    meal_emit(MEAL_COST_EVENT,n);
}

// The native decision pass visits exactly these candidates, in this order.
// Track entry since the previous decision, not since an arbitrary frame.
static int mealViewer;
static uint32_t mealNext[MEAL_SLOTS/32];
static void meal_view(int index,float vision){
    Mote *a=s.life+index;
    assert(mealFrame->exposures<MAX && mealState->actor[index].id==a->id);
    MealExposure *row=mealFrame->exposure+mealFrame->exposures;
    memset(row,0,sizeof *row);
    row->tick=s.tick;
    row->era=s.epoch;
    row->id=a->id;
    row->birth=a->birth;
    row->x=a->x;
    row->y=a->y;
    row->angle=a->angle;
    row->vision=vision;
    row->mouth=rBody(a)+7;
    mealViewer=index;
    memset(mealNext,0,sizeof mealNext);
}
static void meal_visible(int index,float distance2){
    MealExposure *row=mealFrame->exposure+mealFrame->exposures;
    const MealLight *light=mealState->light+index;
    const LLFoodCatalogue *table=&mealState->book.table;
    const LLFoodProfile *profile=ll_food_profile(table,light->item.tag.profile);
    assert(profile && light->type==1 && distance2<sq(row->vision));
    int k=(int)(profile-table->profile);
    row->available[k]++;
    row->outside[k]+=distance2>=sq(row->mouth);
    uint32_t bit=1u<<(index%32);
    assert(!(mealNext[index/32]&bit));
    row->entered[k]+=!(mealState->seen[mealViewer][index/32]&bit);
    mealNext[index/32]|=bit;
}
static void meal_decision(int index,int nearest,int remains,float attenuation){
    int n=mealFrame->exposures++;
    MealExposure *row=mealFrame->exposure+n;
    row->remains=remains;
    row->attenuation=attenuation;
    if(nearest>=0)row->nearest=mealState->light[nearest].item;
    assert(index==mealViewer);
    memcpy(mealState->seen[index],mealNext,sizeof mealNext);
    meal_emit(MEAL_EXPOSURE_EVENT,n);
}

// The engine performs the habitat debit and gain. Read the ordinary
// multiplication from its original site, price once, and record the actual
// gain return, including zero credit at the cap.
static float mealFertility[HAB_COUNT];
static void meal_before(int actor,int light){
    const MealBirth *life=mealState->actor+actor;
    const MealLight *source=mealState->light+light;
    const Mote *a=s.life+actor;
    assert(mealFrame->meals<FOOD && source->type==1 && life->id==a->id);
    assert(source->x==s.lights[light].x && source->y==s.lights[light].y);
    MealBite *row=mealFrame->meal+mealFrame->meals;
    memset(row,0,sizeof *row);
    row->units=life->gene.units;
    row->applied=life->applied;
    row->origin=life->origin;
    row->pushes=source->pushes;
    row->fang=tide_body(s.life+actor)->genes[TIDE_FANG];
    row->rot=tide_body(s.life+actor)->genes[TIDE_ROT];
    LLFoodMeal *m=&row->meal;
    m->contact=(LLFoodEvent){mealState->book.world,mealState->run,s.epoch,s.tick,a->id,a->birth};
    m->item=source->item;
    m->x=source->x;
    m->y=source->y;
    m->before=a->energy;
    memcpy(mealFertility,s.fertility,sizeof mealFertility);
}
static void meal_base(float gross,float base){
    LLFoodEnergy *energy=&mealFrame->meal[mealFrame->meals].meal.energy;
    energy->gross=gross;
    energy->base=base;
}
static float meal_offer(int actor,int light,float ordinary){
    MealBite *row=mealFrame->meal+mealFrame->meals;
    LLFoodMeal *m=&row->meal;
    const LLFoodProfile *profile=ll_food_resolve(&mealState->book,&m->item,light+1,
        s.lights[light].birth,activeContext->shore.generation[light],mealState->light[light].item.tag);
    assert(profile && m->contact.actor==(unsigned)s.life[actor].id);
    assert(ordinary==m->energy.base*(1.21f-.31f*row->fang-.083f*row->rot));
    m->energy.ordinary=ordinary;
    row->ordinaryAbsorbed=mx(0,mn(ordinary,122-m->before));
    assert(ll_food_offer(&m->energy.offered,LL_FOOD_YIELD_VERSION,m->energy.base,
                         ordinary,profile->partA,row->applied,.5f));
    return m->energy.offered;
}
static void meal_paid(int actor,int light,float value){
    int n=mealFrame->meals++;
    LLFoodMeal *m=&mealFrame->meal[n].meal;
    LLFoodEnergy *e=&m->energy;
    assert(ll_food_account(e,e->gross,e->base,e->base*1.21f,e->ordinary,e->offered,value));
    assert(value==mx(0,mn(e->offered,122-m->before)));
    m->after=s.life[actor].energy;
    assert(m->after==mn(122,m->before+value));
    for(int j=0;j<HAB_COUNT;j++){
        assert(mealFertility[j]>=s.fertility[j]);
        m->habitatDebit+=mealFertility[j]-s.fertility[j];
    }
    assert(m->habitatDebit<=.120001f);
    meal_emit(MEAL_BITE_EVENT,n);
    meal_depart(light,MEAL_EATEN,s.life[actor].id);
}

static int meal_arm(int arm){
    return arm>=MEAL_BALANCED && arm<=MEAL_STANDING;
}
static int meal_compatible(const LLContext *world,const MealState *state){
    if(!world||!state||state->version!=MEAL_ABI||!state->run||!meal_arm(state->arm))return 0;
    const LLFoodWorld *key=&state->book.world;
    if(key->rules!=LL_RULE_BLUEPRINT||key->seed!=world->seed||key->version!=LL_FOOD_VERSION)return 0;
    if(ll_rules(world)!=LL_RULE_BLUEPRINT||state->tick!=world->state.tick||
       state->era!=world->state.epoch||state->serial!=world->state.serial||
       state->rng!=world->state.rng)return 0;
    if(key->catalogue!=shore_hash(&state->book.table,sizeof state->book.table))return 0;
    for(int i=0;i<world->state.n;i++){
        const Mote *a=world->state.life+i;
        const MealBirth *life=state->actor+i;
        if(life->id!=a->id||life->birth!=a->birth||life->parent!=a->parent||
           life->era!=state->era||life->gene.version!=LL_FOOD_YIELD_VERSION||
           life->applied!=(state->arm>=MEAL_ACTIVE?life->gene.units:0))return 0;
    }
    for(int i=0;i<FOOD;i++){
        const Light *p=world->state.lights+i;
        const MealLight *light=state->light+i;
        if(p->type!=light->type)return 0;
        if(!p->type)continue;
        const LLFoodItem *item=&light->item;
        if(item->slot!=(unsigned)i+1||item->born!=(unsigned)p->birth||
           item->generation!=world->shore.generation[i]||light->x!=p->x||light->y!=p->y||
           light->expires!=(p->birth/HZ+(p->type==1?87:113))*HZ||
           !item->tag.era||item->tag.era>(unsigned)state->era||
           memcmp(&item->world,key,sizeof *key))return 0;
        if(p->type==1&&!ll_food_resolve(&state->book,item,i+1,p->birth,
                                         world->shore.generation[i],item->tag))return 0;
    }
    return 1;
}

static void meal_bind(MealState *state,MealTick *events,int tick){
    mealState=state;
    mealFrame=events;
    memset(events,0,offsetof(MealTick,birth));
    events->version=MEAL_ABI;
    events->seed=state->book.world.seed;
    events->run=state->run;
    events->arm=state->arm;
    events->tick=tick;
    events->era=state->era;
}
static int meal_finish(LLContext *world,int success){
    MealState *state=mealState;
    MealTick *events=mealFrame;
    mealState=NULL;
    mealFrame=NULL;
    if(!success||events->tick!=world->state.tick||events->era!=world->state.epoch)return 0;
    state->tick=world->state.tick;
    state->era=world->state.epoch;
    state->serial=world->state.serial;
    state->rng=world->state.rng;
    events->complete=1;
    return 1;
}

static int meal_init_catalogue(LLContext *world,MealState *state,MealTick *events,
                               unsigned seed,int arm,unsigned run,const LLFoodCatalogue *catalogue){
    LLFoodBook book;
    if(mealState||!world||!state||!events||!run||!meal_arm(arm)||
       !ll_food_open(&book,seed,LL_RULE_BLUEPRINT,catalogue))return 0;
    memset(state,0,sizeof *state);
    state->version=MEAL_ABI;
    state->book=book;
    state->arm=arm;
    state->run=run;
    meal_bind(state,events,0);
    return meal_finish(world,ll_init_rules(world,seed,LL_RULE_BLUEPRINT));
}
static int meal_init(LLContext *world,MealState *state,MealTick *events,unsigned seed,int arm,unsigned run){
    return meal_init_catalogue(world,state,events,seed,arm,run,&mixed);
}
static int meal_step(LLContext *world,MealState *state,MealTick *events,LLShoreTick *shore){
    if(mealState||!events||!shore)return 0;
    events->complete=shore->scope.complete=0;
    if(!meal_compatible(world,state)||state->tick>=2000000000)return 0;
    meal_bind(state,events,state->tick+1);
    int ok=ll_shore_step(world,shore);
    return meal_finish(world,ok && shore->scope.complete && shore->meals==events->meals &&
                       shore->effects==events->pushes);
}
static int meal_nudge(LLContext *world,MealState *state,MealTick *events,int kind,float x,float y){
    if(mealState||!events)return 0;
    events->complete=0;
    if(!meal_compatible(world,state))return 0;
    meal_bind(state,events,state->tick);
    return meal_finish(world,ll_nudge(world,kind,x,y));
}
static unsigned meal_hash(const MealState *state){
    return shore_hash(state,sizeof *state);
}
