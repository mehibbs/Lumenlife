// Count an entry on the first decision in range for this item, or when
// its generation differs. Consumption happens later and can involve an
// item other than the nearest solitary signal.
static void read_exposure(Record *r,const MealExposure *e,int now){
    Individual *a=live_actor(r,e->id,e->era,e->birth);
    REQUIRE(now==e->tick&&(!a->parent||now>a->entry));
    REQUIRE(e->vision>=132&&e->vision<=297&&e->mouth>7);
    int available[PROFILES]={0},outside[PROFILES]={0},entered[PROFILES]={0};
    float best=e->vision*e->vision;
    int order=0;
    Placed *nearest=NULL;
    for(int j=0;j<MEAL_SLOTS;j++){
        Placed *p=r->items+r->current[j];
        if(p->type!=1)continue;
        float x=e->x-p->x;
        float y=e->y-p->y;
        float d=x*x+y*y;
        if(d>=e->vision*e->vision){
            a->seen[j]=0;
            continue;
        }
        int k=p->kind;
        available[k]++;
        entered[k]+=a->seen[j]!=p->identity.generation;
        a->seen[j]=p->identity.generation;
        outside[k]+=d>=e->mouth*e->mouth;
        // Native equal-distance order is row major, descending slot.
        int rank=grid(p->x,p->y)*MEAL_SLOTS+(MEAL_SLOTS-1-j);
        if(d<best||(d==best&&rank<order)){
            nearest=p;
            best=d;
            order=rank;
        }
    }
    REQUIRE(e->nearest.slot==(nearest?nearest->identity.slot:0));
    if(nearest)REQUIRE(!memcmp(&nearest->identity,&e->nearest,sizeof e->nearest));
    if(activeContext==&r->world){
        int i=0;
        while(i<s.n&&s.life[i].id!=e->id)i++;
        REQUIRE(i<s.n&&e->vision==132+165*s.life[i].gene[1]);
        REQUIRE(e->x==s.life[i].x&&e->y==s.life[i].y&&e->mouth==rBody(s.life+i)+7);
        float reach=.24f+.76f*r->world.tide.bodies[i].genes[TIDE_ROT];
        int nearer=0;
        for(int j=0;j<r->world.tide.falls;j++){
            const LLRemains *fall=&r->world.tide.fall[j].body;
            float weight=reach*(.57f+.43f*fall->fresh);
            float distance=(sq(e->x-fall->x)+sq(e->y-fall->y))/(weight*weight);
            if(distance<best){
                best=distance;
                nearer=fall->id;
            }
        }
        REQUIRE(nearer==e->remains);
    }
    Totals *total=&r->totals;
    total->totalDecisions++;
    total->both+=available[0]&&available[1];
    total->outsideBoth+=outside[0]&&outside[1];
    total->absent+=!nearest;
    total->remains+=e->remains!=0;
    a->decisions++;
    a->any+=nearest!=NULL;
    a->both+=available[0]&&available[1];
    for(int i=0;i<PROFILES;i++){
        REQUIRE(e->available[i]==available[i]&&e->outside[i]==outside[i]&&e->entered[i]==entered[i]);
        Exposure *c=&r->contacts[i];
        c->available+=available[i];
        c->entered+=entered[i];
        c->outside+=outside[i];
        c->decisions+=available[i]!=0;
        if(nearest&&nearest->kind==i){
            c->nearest++;
            c->overridden+=e->remains!=0;
            c->sensed+=!e->remains;
            a->visible[i]+=!e->remains;
        }
    }
}

static void read_event(void *user,const MealTick *events,int event,int index){
    Record *r=user;
    int now=events->tick;
    REQUIRE(event>=MEAL_BIRTH_EVENT&&event<=MEAL_PUSH_EVENT);
    REQUIRE(index==r->observed[event]++);
    switch(event){
        case MEAL_BIRTH_EVENT:
            read_admission(r,events->birth+index,now);
            break;
        case MEAL_DEATH_EVENT:{
            const MealDeath *d=events->death+index;
            Individual *a=live_actor(r,d->id,d->era,d->birth);
            REQUIRE(d->tick==now&&a->entry<now);
            if(r->arm!=MEAL_BALANCED)REQUIRE(d->origin==a->origin&&d->units==a->units);
            a->death=now;
            r->totals.deaths++;
            break;
        }
        case MEAL_SUPPLY_EVENT:
            read_supply(r,events->supply+index,now);
            break;
        case MEAL_EXPOSURE_EVENT:
            read_exposure(r,events->exposure+index,now);
            break;
        case MEAL_COST_EVENT:{
            const MealCost *cost=events->cost+index;
            live_actor(r,cost->id,cost->era,cost->birth);
            REQUIRE(cost->tick==now&&cost->movement>=0&&cost->signal>=0);
            r->totals.movement+=cost->movement;
            r->totals.signal+=cost->signal;
            r->totals.costs++;
            break;
        }
        case MEAL_BITE_EVENT:
            read_bite(r,events->meal+index,now,index+1);
            break;
        case MEAL_PUSH_EVENT:
            read_push(r,events->push+index,now);
            break;
    }
}

static void verify_records(const Record *r,int now){
    const MealTick *v=&r->tick;
    const int *seen=r->observed;
    REQUIRE(v->complete&&v->version==112001&&v->seed==r->seed&&v->tick==now&&v->arm==r->arm);
    REQUIRE(v->births==seen[MEAL_BIRTH_EVENT]&&v->deaths==seen[MEAL_DEATH_EVENT]);
    REQUIRE(v->supplies==seen[MEAL_SUPPLY_EVENT]&&v->exposures==seen[MEAL_EXPOSURE_EVENT]);
    REQUIRE(v->costs==seen[MEAL_COST_EVENT]&&v->meals==seen[MEAL_BITE_EVENT]);
    REQUIRE(v->pushes==seen[MEAL_PUSH_EVENT]);
    REQUIRE(r->totals.serial==s.serial&&r->totals.deaths==s.deaths);
    if(!now)return;
    REQUIRE(r->shore.scope.complete&&r->shore.scope.rules==110&&r->shore.scope.tick==now);
    REQUIRE(v->meals==r->shore.meals&&v->pushes==r->shore.effects);
    for(int j=0;j<v->meals;j++){
        const LLShoreMeal *receipt=r->shore.meal+j;
        const LLFoodMeal *meal=&v->meal[j].meal;
        REQUIRE(receipt->eater==(int)meal->contact.actor&&receipt->absorbed==meal->energy.absorbed);
        REQUIRE(receipt->light.slot==(int)meal->item.slot&&receipt->light.born==(int)meal->item.born);
        REQUIRE(receipt->light.generation==meal->item.generation&&receipt->x==meal->x&&receipt->y==meal->y);
    }
    for(int j=0;j<v->pushes;j++){
        REQUIRE(!memcmp(r->shore.effect+j,&v->push[j].effect,sizeof(LLShoreEffect)));
    }
    if(s.materials.count)REQUIRE(v->costs==r->shore.efforts);
    for(int j=0;j<r->shore.efforts;j++)REQUIRE(v->cost[j].id==r->shore.effort[j].id);
}

static void check_stock(const Record *r){
    int stock[KINDS]={0};
    int moved[KINDS]={0};
    for(int j=0;j<MEAL_SLOTS;j++){
        const Placed *p=&r->items[r->current[j]];
        REQUIRE(s.lights[j].type==p->type);
        REQUIRE(r->world.shore.generation[j]==(unsigned)r->generations[j]);
        if(!p->type)continue;
        REQUIRE(p->expires>s.tick&&p->x==s.lights[j].x&&p->y==s.lights[j].y);
        REQUIRE((unsigned)s.lights[j].birth==p->identity.born);
        stock[p->kind]++;
        moved[p->kind]+=p->pushes!=0;
    }
    for(int k=0;k<KINDS;k++){
        const Budget *b=r->budgets+k;
        REQUIRE(b->arrivals==b->expired+b->eaten+stock[k]);
        REQUIRE(b->moved==b->ateMoved+b->expiredMoved+moved[k]);
        if(k!=PEARL)REQUIRE(b->positive+b->negative+b->same==b->eaten);
    }
}
