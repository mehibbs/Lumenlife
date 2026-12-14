// Pilot-only ledger. Rebuild the pool from events and compare it to both
// the sidecar and the native slots. Track encounters by serial and generation
// instead of the sidecar's compacted slots and bitsets.
enum { PILOT_LIVES=512 };
typedef struct {
    int arrived,expired,eaten,stock;
} Budget;
typedef struct {
    Budget lights[3];
    MealBirth life[PILOT_LIVES];
    unsigned previous[PILOT_LIVES][FOOD];
    MealLight pool[FOOD];
    unsigned generation[FOOD];
    int entries,changes,nonzero,decisions,occluded,both,pushes,moved,oldMeals;
    int gain,loss,capped,zero,first;
    double paid,movement,signal,grip,carry;
} Audit;
static Audit checks[3];
static FILE *report,*history;

static void survey_view(Audit *audit,const MealExposure *row){
    int counts[2]={0},outside[2]={0},entered[2]={0};
    float best=sq(row->vision);
    const MealLight *nearest=NULL;
    for(int i=0;i<FOOD;i++){
        const MealLight *p=audit->pool+i;
        unsigned *prior=&audit->previous[row->id][i];
        float distance=p->type==1?d2(row->x,row->y,p->x,p->y):sq(row->vision);
        if(distance>=sq(row->vision)){
            *prior=0;
            continue;
        }
        if(distance<best || (distance==best && row->nearest.slot==(unsigned)i+1)){
            best=distance;
            nearest=p;
        }
        int kind=p->item.tag.profile==GRAIN;
        counts[kind]++;
        outside[kind]+=distance>=sq(row->mouth);
        entered[kind]+=*prior!=p->item.generation;
        *prior=p->item.generation;
    }
    assert(!memcmp(counts,row->available,sizeof counts));
    assert(!memcmp(outside,row->outside,sizeof outside));
    assert(!memcmp(entered,row->entered,sizeof entered));
    assert(!nearest?!row->nearest.slot:!memcmp(&nearest->item,&row->nearest,sizeof row->nearest));
    int slotNumber=0;
    while(slotNumber<s.n && s.life[slotNumber].id!=row->id)slotNumber++;
    assert(slotNumber<s.n);
    Mote *a=s.life+slotNumber;
    assert(a->x==row->x && a->y==row->y && a->angle==row->angle);
    assert(a->birth==row->birth && a->think<=s.tick && row->mouth==rBody(a)+7);
    assert(row->vision==132+165*a->gene[1]);
    float rot=activeContext->tide.bodies[slotNumber].genes[TIDE_ROT];
    float distance=best;
    int remains=0;
    for(int i=0;i<activeContext->tide.falls;i++){
        const LLRemains *r=&activeContext->tide.fall[i].body;
        float range=(.24f+.76f*rot)*(.57f+.43f*r->fresh);
        float actual=d2(a->x,a->y,r->x,r->y);
        float adjusted=actual/(range*range);
        if(adjusted<best){
            best=adjusted;
            distance=actual;
            remains=r->id;
        }
    }
    assert(row->remains==remains);
    float receptorValue=mx(0,1-(sqrtf(distance)+.001f)/row->vision);
    assert(receptorValue==row->attenuation);
    audit->both+=counts[0] && counts[1];
    audit->occluded+=!!row->nearest.slot && !!remains;
    audit->decisions++;
}
static void survey_birth(Audit *audit,const MealBirth *row,int arm){
    assert(row->id==++audit->entries && row->id<PILOT_LIVES);
    const MealBirth *parent=audit->life+row->parent;
    assert(parent->id==row->parent && (!row->parent||parent->era==row->era));
    assert(row->parentOrigin==parent->origin && row->gene.inherited==parent->gene.units);
    int step=0;
    if(arm!=MEAL_BALANCED){
        uint key=hash(activeContext->seed^0x44494701u);
        key=hash(key^(uint)row->era);
        key=hash(key^(uint)row->parent);
        key=hash(hash(key^(uint)row->id));
        assert(row->gene.draw==key);
        if(row->parent)step=(key%16==0)?-1:(key%16==1)?1:0;
    }
    int proposed=parent->gene.units+step;
    int reflect=abs(proposed)>8;
    int units=reflect?parent->gene.units-step:proposed;
    assert(row->gene.step==step && row->gene.reflected==reflect && row->gene.units==units);
    assert(row->origin==(!row->parent||step?row->id:parent->origin));
    assert(row->applied==(arm==MEAL_ACTIVE?units:0));
    audit->life[row->id]=*row;
    audit->changes+=!!step;
    audit->nonzero+=!!units;
}
static void survey_supply(Audit *audit,const MealSupply *row){
    assert(row->kind!=MEAL_REJECTED && row->kind!=MEAL_BLIGHT);
    int i=(int)row->light.item.slot-1;
    assert(i>=0 && i<FOOD && row->type==row->light.type);
    Budget *count=audit->lights+row->type;
    MealLight *p=audit->pool+i;
    const LLFoodItem *item=&row->light.item;
    if(row->kind==MEAL_ARRIVED){
        assert(!p->type && item->generation==++audit->generation[i]);
        assert(item->born==(unsigned)row->tick && item->tag.era==(unsigned)row->era);
        assert(item->originX==row->light.x && item->originY==row->light.y);
        assert(row->light.expires==(row->tick/16+(row->type==1?87:113))*16);
        if(row->type==1){
            assert((item->tag.source==WEST && item->tag.profile==FLECK) ||
                   (item->tag.source==EAST && item->tag.profile==GRAIN));
        }else assert(!item->tag.source && !item->tag.profile);
        *p=row->light;
        count->arrived++;
        count->stock++;
    }else{
        assert(!memcmp(p,&row->light,sizeof *p));
        if(row->kind==MEAL_EATEN){
            assert(row->actor>0 && row->tick<p->expires);
            count->eaten++;
        }else{
            assert(row->kind==MEAL_EXPIRED && row->tick==p->expires);
            count->expired++;
        }
        count->stock--;
        memset(p,0,sizeof *p);
    }
}
static void survey_meal(Audit *audit,const MealBite *bite){
    const LLFoodMeal *m=&bite->meal;
    const LLFoodEnergy *e=&m->energy;
    const MealBirth *life=audit->life+m->contact.actor;
    const MealLight *p=audit->pool+m->item.slot-1;
    assert(life->birth==m->contact.birth && life->era==(int)m->contact.era);
    assert(bite->applied==life->applied && bite->units==life->gene.units && bite->origin==life->origin);
    assert(p->type==1 && p->pushes==bite->pushes && !memcmp(&p->item,&m->item,sizeof m->item));
    assert(m->x==p->x && m->y==p->y && m->contact.tick==(unsigned)s.tick);
    float contrast=m->item.tag.profile==FLECK?.8f:-.8f;
    double room=fmin(e->ordinary,e->ceiling-e->ordinary);
    double expected=e->ordinary+.5*room*bite->applied/8*contrast;
    assert(fabs(e->offered-expected)<.00001);
    assert(e->absorbed==mx(0,mn(e->offered,122.f-m->before)));
    assert(bite->ordinaryAbsorbed==mx(0,mn(e->ordinary,122.f-m->before)));
    assert(e->saturation==e->offered-e->absorbed && e->unconverted==e->ceiling-e->offered);
    assert(m->habitatDebit>=0 && m->habitatDebit<=.120001f);
    audit->oldMeals+=m->item.tag.era<m->contact.era;
    audit->paid+=e->absorbed;
    audit->zero+=e->absorbed==0;
    audit->capped+=e->saturation>0;
    audit->gain+=e->absorbed>bite->ordinaryAbsorbed;
    audit->loss+=e->absorbed<bite->ordinaryAbsorbed;
    if(!audit->first && e->absorbed!=bite->ordinaryAbsorbed){
        audit->first=s.tick;
        printf("First altered credit %u tick %d #%u light %u born %u gen %u units %d ordinary %.9g paid %.9g\n",
               m->contact.world.seed,s.tick,m->contact.actor,m->item.slot,m->item.born,m->item.generation,
               bite->applied,bite->ordinaryAbsorbed,e->absorbed);
    }
}
static void survey_event(const MealTick *frame,int event,int index){
    Audit *audit=checks+frame->arm;
    switch(event){
    case MEAL_BIRTH_EVENT:survey_birth(audit,frame->birth+index,frame->arm);break;
    case MEAL_DEATH_EVENT:{
        const MealDeath *death=frame->death+index;
        const MealBirth *life=audit->life+death->id;
        assert(life->birth==death->birth && life->era==death->era && life->origin==death->origin);
        break;
    }
    case MEAL_SUPPLY_EVENT:survey_supply(audit,frame->supply+index);break;
    case MEAL_EXPOSURE_EVENT:survey_view(audit,frame->exposure+index);break;
    case MEAL_COST_EVENT:
        audit->movement+=frame->cost[index].movement;
        audit->signal+=frame->cost[index].signal;
        break;
    case MEAL_BITE_EVENT:survey_meal(audit,frame->meal+index);break;
    case MEAL_PUSH_EVENT:{
        const MealPush *push=frame->push+index;
        MealLight *p=audit->pool+push->item.slot-1;
        assert(!memcmp(&push->item,&p->item,sizeof p->item));
        assert(p->x==push->effect.fromX && p->y==push->effect.fromY && p->expires>s.tick);
        p->x=push->effect.toX;
        p->y=push->effect.toY;
        audit->moved+=!p->pushes++;
        audit->pushes++;
        break;
    }
    default:assert(0);
    }
}
static void audit_step(Sample *sample){
    const MealTick *frame=&sample->events;
    Audit *audit=checks+frame->arm;
    assert(!memcmp(audit->pool,sample->state.light,sizeof audit->pool));
    assert(!memcmp(audit->generation,sample->world.shore.generation,sizeof audit->generation));
    assert(audit->decisions==lab.decisions && audit->movement==lab.cost && audit->signal==lab.light);
    for(int i=0;i<sample->world.state.n;i++){
        const MealBirth *life=sample->state.actor+i;
        assert(!memcmp(life,audit->life+sample->world.state.life[i].id,sizeof *life));
    }
    for(int i=0;i<frame->meals;i++){
        const LLShoreMeal *h=sample->shore.meal+i;
        const LLFoodMeal *m=&frame->meal[i].meal;
        assert(m->item.slot==(unsigned)h->light.slot && m->item.born==(unsigned)h->light.born);
        assert(m->item.generation==h->light.generation && m->energy.absorbed==h->absorbed);
        assert(m->contact.actor==(unsigned)h->eater && h->x==m->x && h->y==m->y);
    }
    for(int i=0;i<sample->shore.efforts;i++){
        audit->grip+=sample->shore.effort[i].grip;
        audit->carry+=sample->shore.effort[i].carry;
    }
}
