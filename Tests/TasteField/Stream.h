// Frames describe completed ticks. A solitary item that disappears
// before the frame is still identified by its individual meal receipt.
enum { MAX_LIVES=4096, MAX_ITEMS=16384, MAX_MEALS=16384 };
typedef struct {
    int lives,items,meals,moves,zero,bodyTicks;
    int flecks,grains,pearls,ateFleck,ateGrain,instant;
    int previous[MAX],previousCount,lastSeen[MAX_LIVES];
    int slotIndex[FOOD],pushCount[FOOD];
    float lastX[FOOD],lastY[FOOD];
    double credit,allGrip,allLoad;
    LLTasteActor balances[MAX_LIVES];
    Admission admission[MAX_LIVES];
    Allocation supply[MAX_ITEMS];
    Receipt paid[MAX_MEALS];
} Stream;
static Stream trace;

static void meal_order(void){
    CHECK(tick.scope.version==LL_TASTE_ABI&&tick.scope.complete&&shore.scope.complete);
    CHECK(tick.scope.rules==112&&shore.scope.rules==112);
    CHECK(tick.scope.seed==world.seed&&tick.scope.epoch==s.epoch&&tick.scope.tick==s.tick);
    CHECK(shore.scope.seed==world.seed&&shore.scope.epoch==s.epoch&&shore.scope.tick==s.tick);
    CHECK(tick.meals==shore.meals&&tick.meals>=0&&tick.meals<=FOOD);
    for(int i=0;i<tick.meals;i++){
        const LLTasteMeal *m=tick.meal+i;
        const LLTasteFood *food=&m->food;
        const LLShoreMeal *old=shore.meal+i;
        CHECK(food->slot==old->light.slot&&food->born==old->light.born&&
              food->generation==old->light.generation&&food->slot>=1&&food->slot<=FOOD);
        CHECK(m->x==old->x&&m->y==old->y&&m->id==old->eater&&m->absorbed==old->absorbed);
        CHECK(m->id>0&&m->id<MAX_LIVES&&trace.meals<MAX_MEALS);
        CHECK(m->absorbed>=0&&m->absorbed<=m->offered&&m->after==m->before+m->absorbed);
        trace.paid[trace.meals++]=(Receipt){
            s.tick,i+1,s.epoch,food->slot,food->born,(int)food->generation,food->era,
            food->profile,food->source,food->partA,m->id,m->birth,m->units,
            m->x,m->y,m->before,m->ordinary,m->offered,m->absorbed,m->after};
        trace.credit+=m->absorbed;
        trace.zero+=m->absorbed==0;
        LLTasteActor *balance=trace.balances+m->id;
        if(food->source==17){
            balance->flecks++;
            balance->fleckEnergy+=m->absorbed;
            trace.ateFleck++;
        }else{
            CHECK(food->source==439);
            balance->grains++;
            balance->grainEnergy+=m->absorbed;
            trace.ateGrain++;
        }
    }
    for(int j=0;j<shore.efforts;j++){
        trace.allGrip+=shore.effort[j].grip;
        trace.allLoad+=shore.effort[j].carry;
    }
}
static void read_actors(void){
    CHECK(frame.count==s.n&&picture.count==frame.count&&s.serial<MAX_LIVES);
    int previousSerial=trace.lives;
    for(int j=0;j<s.n;j++){
        const LLTasteActor *a=frame.actors+j;
        const LLActor *visible=picture.actors+j;
        CHECK(a->id==visible->id&&a->birth==visible->birthTick&&a->id==s.life[j].id);
        CHECK(a->id>=1&&a->id<=s.serial&&visible->parent>=0&&visible->parent<a->id);
        LLTasteActor *balances=trace.balances+a->id;
        CHECK(a->flecks==balances->flecks&&a->grains==balances->grains);
        CHECK(a->fleckEnergy==balances->fleckEnergy&&a->grainEnergy==balances->grainEnergy);
        CHECK(visible->meals==a->flecks+a->grains);
        if(a->id>previousSerial){
            CHECK(!balances->id);
            int inherited=visible->parent?trace.balances[visible->parent].units:0;
            CHECK(inherited==a->parentUnits&&abs(a->units)<=8);
            CHECK(visible->parent?a->birth==s.tick:a->units==0);
            trace.admission[a->id-1]=(Admission){
                a->id,s.epoch,s.tick,a->birth,visible->parent,a->units,a->parentUnits,0};
            balances->id=a->id;
            balances->birth=a->birth;
            balances->units=a->units;
            balances->parentUnits=a->parentUnits;
            trace.lives++;
        }
        CHECK(!memcmp(balances,a,sizeof *a)&&!trace.admission[a->id-1].death);
        trace.lastSeen[a->id]=s.tick;
    }
    CHECK(trace.lives==s.serial);
    for(int j=0;j<trace.previousCount;j++){
        int id=trace.previous[j];
        if(trace.lastSeen[id]!=s.tick){
            CHECK(trace.lastSeen[id]==s.tick-1&&!trace.admission[id-1].death);
            trace.admission[id-1].death=s.tick;
        }
    }
    for(int j=0;j<tick.meals;j++){
        const LLTasteMeal *meal=tick.meal+j;
        const Admission *a=trace.admission+meal->id-1;
        CHECK(a->id==meal->id&&a->era==s.epoch&&a->birth==meal->birth&&a->units==meal->units);
        CHECK(!a->death||a->death==s.tick);
        CHECK(a->entry<s.tick||!a->parent);
    }
    trace.previousCount=s.n;
    for(int j=0;j<s.n;j++)trace.previous[j]=s.life[j].id;
}

static void verify_food(const Allocation *a,const LLTasteFood *item){
    CHECK(a->slot==item->slot&&a->generation==(int)item->generation&&a->born==item->born);
    CHECK(a->era==item->era&&a->profile==item->profile&&a->source==item->source&&a->partA==item->partA);
}
static void new_supply(int i,const LLTasteFood *food,const LLShoreEffect *effect){
    const Light *p=s.lights+i;
    CHECK(trace.items<MAX_ITEMS&&p->birth==s.tick);
    int previous=trace.slotIndex[i];
    CHECK(!previous||trace.supply[previous-1].exitTick);
    int generation=previous?trace.supply[previous-1].generation+1:1;
    CHECK(generation==(int)world.shore.generation[i]);
    // Only pearls can disappear without a solitary receipt in unnudged
    // play. Their type is checked against the frozen allocation stream.
    int profile=food?food->profile:0;
    int source=food?food->source:0;
    int partA=food?food->partA:0;
    if(profile==37){
        CHECK(source==17&&partA==900);
        trace.flecks++;
    }else if(profile==811){
        CHECK(source==439&&partA==100);
        trace.grains++;
    }else{
        CHECK(!profile&&!source&&!partA);
        trace.pearls++;
    }
    int type=profile?1:2;
    CHECK(!p->type||type==p->type);
    float x=effect?effect->fromX:p->x;
    float y=effect?effect->fromY:p->y;
    trace.supply[trace.items]=(Allocation){p->birth,i+1,generation,s.epoch,type,source,profile,partA,
        0,0,0,x,y,0,0};
    trace.slotIndex[i]=++trace.items;
    trace.pushCount[i]=0;
    trace.lastX[i]=x;
    trace.lastY[i]=y;
    trace.instant+=!p->type;
}

static void read_items(void){
    const LLTasteFood *eaten[FOOD]={0};
    const LLShoreEffect *moved[FOOD]={0};
    for(int j=0;j<tick.meals;j++){
        const LLTasteFood *item=&tick.meal[j].food;
        CHECK(!eaten[item->slot-1]);
        eaten[item->slot-1]=item;
    }
    for(int j=0;j<shore.effects;j++){
        const LLShoreEffect *e=shore.effect+j;
        int i=e->light.slot-1;
        CHECK(i>=0&&i<FOOD&&!eaten[i]&&!moved[i]);
        moved[i]=e;
    }
    int row=0;
    for(int i=0;i<FOOD;i++){
        const Light *p=s.lights+i;
        const LLTasteFood *tag=eaten[i];
        if(p->type){
            CHECK(!tag&&row<frame.numFood&&row<picture.numFood);
            const LLMote *v=picture.food+row;
            CHECK(v->kind==p->type&&v->x==p->x&&v->y==p->y);
            tag=frame.food+row++;
        }
        int previous=trace.slotIndex[i];
        int generation=previous?trace.supply[previous-1].generation:0;
        if((int)world.shore.generation[i]!=generation)new_supply(i,tag,moved[i]);
        if(!trace.slotIndex[i]){
            CHECK(!p->type&&!tag&&!moved[i]);
            continue;
        }
        Allocation *a=trace.supply+trace.slotIndex[i]-1;
        if(a->exitTick){
            CHECK(!p->type&&!tag&&!moved[i]);
            continue;
        }
        if(tag)verify_food(a,tag);
        if(moved[i]){
            const LLShoreEffect *e=moved[i];
            CHECK(a->type==1&&p->type==1&&a->born==e->light.born&&a->generation==(int)e->light.generation);
            CHECK(trace.lastX[i]==e->fromX&&trace.lastY[i]==e->fromY);
            trace.lastX[i]=e->toX;
            trace.lastY[i]=e->toY;
            trace.pushCount[i]++;
            trace.moves++;
        }
        CHECK(p->x==trace.lastX[i]&&p->y==trace.lastY[i]);
        int expiry=16*(a->born/16+(a->type==1?87:113));
        if(p->type){
            CHECK(p->type==a->type&&s.tick<expiry);
        }else{
            CHECK(s.tick<=expiry);
            a->exitTick=s.tick;
            a->fate=s.tick==expiry?3:4;
            CHECK(!!eaten[i]==(a->type==1&&a->fate==4));
            a->pushes=trace.pushCount[i];
            a->x=p->x;
            a->y=p->y;
        }
    }
    CHECK(row==picture.numFood&&row==frame.numFood);
}
