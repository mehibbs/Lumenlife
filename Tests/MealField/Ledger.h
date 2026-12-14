// This ledger owns no live pointers. Serial numbers continue across eras.
// Its light keys belong to the creating era, even after a replacement.
enum { LIFE_LIMIT=4096, ITEM_LIMIT=16384, PROFILES=2, PEARL=2, KINDS=3 };
typedef struct {
    int era,entry,birth,parent,root,origin,units,links,death;
    int turn,held,decisions,any,both,visible[PROFILES],contacts[PROFILES],paid[PROFILES];
    int gained,lost,paidPursuits,pursued,followed;
    double income[PROFILES],stolen;
    unsigned seen[MEAL_SLOTS];
} Individual;

typedef struct {
    LLFoodItem identity;
    int type,kind,expires,exitTick,fate,pushes,actor;
    float x,y;
} Placed;
typedef struct {
    int arrivals,eaten,expired,pushes,moved,ateMoved,expiredMoved;
    int earlierEra,positive,negative,same,zero,capped,masked;
    double gross,base,ceiling,ordinary,offered,absorbed,saturation,unused,debit,neutral;
} Budget;
typedef struct {
    int available,outside,entered,decisions,nearest,overridden,sensed;
} Exposure;
typedef struct {
    int serial,arrivals,rejected[3],deaths,costs,bodyTicks,firstEmpty,emptyTicks,quiet,longest;
    int turnTicks,held,maxHeld,carrier,totalDecisions,both,outsideBoth,absent,remains;
    int changed,reflected,nonzero,chains,contacts,zero;
    double movement,signal,allGrip,allLoad,solitary,scavenged;
} Totals;
typedef struct {
    LLContext world;
    MealState state;
    MealTick tick;
    LLShoreTick shore;
    unsigned char counters[sizeof lab];
    Individual lives[LIFE_LIMIT];
    Placed items[ITEM_LIMIT];
    int current[MEAL_SLOTS],latest[MEAL_SLOTS],generations[MEAL_SLOTS];
    int observed[MEAL_PUSH_EVENT+1];
    Budget budgets[KINDS];
    Exposure contacts[PROFILES];
    Totals totals;
    int arm;
    unsigned seed;
    FILE *meals;
} Record;

static uint32_t scramble(uint32_t x){
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
static uint32_t inherited_draw(unsigned seed,int era,int parent,int child){
    uint32_t state=scramble(seed^0x44494701u);
    state=scramble(state^era);
    state=scramble(state^parent);
    return scramble(scramble(state^child));
}
static int source_index(unsigned seed,const LLFoodItem *item){
    uint32_t state=scramble(seed^110001u^0x464f4f44u);
    state=scramble(state^item->tag.era);
    state=scramble(state^item->slot);
    state=scramble(state^item->born);
    state=scramble(state^item->generation);
    // Exactly half the unsigned interval belongs to the first source.
    int grain=scramble(state^0x53524331u)>=0x80000000u;
    REQUIRE(item->tag.source==(grain?439:17));
    REQUIRE(item->tag.profile==(grain?811:37));
    return grain;
}

static Individual *live_actor(Record *r,int id,int era,int birth){
    REQUIRE(id>0&&id<=r->totals.serial);
    Individual *a=&r->lives[id];
    REQUIRE(a->era==era&&a->birth==birth&&!a->death);
    return a;
}

static void read_admission(Record *r,const MealBirth *b,int now){
    Totals *sum=&r->totals;
    REQUIRE(b->id==sum->serial+1&&b->id<LIFE_LIMIT&&b->entry==now);
    REQUIRE(b->parent>=0&&b->parent<b->id&&b->birth<=now&&b->era>0);
    Individual *p=&r->lives[b->parent];
    if(b->parent)REQUIRE(p->era==b->era&&!p->death&&p->entry<now&&b->birth==now);
    Individual *a=&r->lives[b->id];
    a->era=b->era;
    a->entry=now;
    a->birth=b->birth;
    a->parent=b->parent;
    a->root=b->parent?p->root:b->id;
    uint32_t draw=inherited_draw(r->seed,b->era,b->parent,b->id);
    int step=b->parent&&r->arm!=MEAL_BALANCED?((draw%16==1)-(draw%16==0)):0;
    int reflected=abs(p->units+step)>8;
    a->units=p->units+(reflected?-step:step);
    a->origin=(!b->parent||step)?b->id:p->origin;
    a->links=a->units&&!step?p->links+1:0;
    REQUIRE(b->gene.draw==(r->arm==MEAL_BALANCED?0:draw));
    REQUIRE(b->gene.inherited==p->units&&b->gene.step==step);
    REQUIRE(b->gene.reflected==reflected&&b->gene.units==a->units);
    REQUIRE(b->origin==a->origin&&b->parentOrigin==p->origin);
    REQUIRE(b->applied==(r->arm==MEAL_ACTIVE?a->units:0));
    sum->serial++;
    sum->nonzero+=a->units!=0;
    sum->changed+=step!=0;
    sum->reflected+=reflected;
    sum->chains+=a->links>=2;
}

static void read_supply(Record *r,const MealSupply *event,int now){
    REQUIRE(event->tick==now&&(event->type==1||event->type==2));
    const MealLight *light=&event->light;
    const LLFoodItem *item=&light->item;
    if(event->kind==MEAL_REJECTED){
        REQUIRE(!item->slot&&!item->tag.source&&!item->tag.profile);
        r->totals.rejected[event->type]++;
        return;
    }
    REQUIRE(item->slot>=1&&item->slot<=MEAL_SLOTS);
    int slotIndex=item->slot-1;
    if(event->kind==MEAL_ARRIVED){
        REQUIRE(!r->current[slotIndex]&&r->totals.arrivals+1<ITEM_LIMIT);
        REQUIRE(item->generation==(unsigned)r->generations[slotIndex]+1&&item->born==(unsigned)now);
        REQUIRE(item->tag.era==(unsigned)event->era&&light->type==event->type);
        REQUIRE(item->originX==light->x&&item->originY==light->y);
        r->generations[slotIndex]++;
        r->current[slotIndex]=++r->totals.arrivals;
        r->latest[slotIndex]=r->current[slotIndex];
        Placed *p=&r->items[r->totals.arrivals];
        p->identity=*item;
        p->x=light->x;
        p->y=light->y;
        p->type=event->type;
        p->kind=p->type==2?PEARL:source_index(r->seed,item);
        p->expires=(now/16+(p->type==2?113:87))*16;
        REQUIRE(p->expires==light->expires&&!light->pushes);
        if(p->kind==PEARL)REQUIRE(!item->tag.source&&!item->tag.profile);
        r->budgets[p->kind].arrivals++;
        return;
    }
    REQUIRE(r->current[slotIndex]);
    Placed *p=&r->items[r->current[slotIndex]];
    REQUIRE(!memcmp(item,&p->identity,sizeof *item)&&p->type==event->type);
    REQUIRE(p->x==light->x&&p->y==light->y&&p->pushes==light->pushes);
    Budget *budget=&r->budgets[p->kind];
    if(event->kind==MEAL_EXPIRED){
        REQUIRE(now==p->expires);
        budget->expired++;
        budget->expiredMoved+=p->pushes>0;
    }else{
        REQUIRE(event->kind==MEAL_EATEN&&now<p->expires);
        budget->eaten++;
        budget->ateMoved+=p->pushes>0;
        budget->earlierEra+=item->tag.era<(unsigned)event->era;
    }
    p->actor=event->actor;
    p->exitTick=now;
    p->fate=event->kind;
    r->current[slotIndex]=0;
}
static void read_push(Record *r,const MealPush *push,int now){
    const LLShoreEffect *e=&push->effect;
    REQUIRE(push->tick==now&&e->light.slot>=1&&e->light.slot<=MEAL_SLOTS);
    Placed *p=&r->items[r->current[e->light.slot-1]];
    REQUIRE(p->type==1&&!p->exitTick&&now<p->expires);
    REQUIRE(!memcmp(&push->item,&p->identity,sizeof push->item));
    REQUIRE(e->light.generation==p->identity.generation&&e->light.born==(int)p->identity.born);
    REQUIRE(p->x==e->fromX&&p->y==e->fromY);
    Budget *budget=&r->budgets[p->kind];
    budget->pushes++;
    budget->moved+=p->pushes==0;
    p->pushes++;
    p->x=e->toX;
    p->y=e->toY;
}
