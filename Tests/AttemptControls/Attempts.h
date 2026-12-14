#pragma once
// A bounded reference reader for short, contiguous replays of a single run.
// Repeated contacts, a new light during one grip and a new grip on the same
// light answer three different questions. Keep the full physical identities.
typedef struct {
    unsigned seed,rules;
    int epoch,holder,holderBirth,piece,born,grabTick;
    LLShoreLight light;
} AttemptKey;
enum { GAP=1, REDIRECTED=2, UNRESOLVED=4, LOST=8, NO_PRIOR_LIGHT=16 };
typedef struct {
    AttemptKey key;
    int first,last,pushes,runs,decisions,release,freeChoice;
    int through,habitat,eater,meal,expired,death,births,flags;
    float startGap,initial,absorbed;
    double grip,carry,delta,singles;
    double heldGrip,heldCarry;
    int heldTicks;
} AttemptWindow;

static int same_light(LLShoreLight a,LLShoreLight b){
    return a.slot==b.slot&&a.born==b.born&&a.generation==b.generation;
}
static int same_life(const AttemptKey *a,const AttemptKey *b){
    return a->seed==b->seed&&a->rules==b->rules&&a->epoch==b->epoch&&
           a->holder==b->holder&&a->holderBirth==b->holderBirth;
}
static int same_grip(const AttemptKey *a,const AttemptKey *b){
    return same_life(a,b)&&a->piece==b->piece&&a->born==b->born&&a->grabTick==b->grabTick;
}
static int same_event(const AttemptKey *a,const AttemptKey *b){
    return same_grip(a,b)&&same_light(a->light,b->light);
}
static int complete(const AttemptWindow *w){
    return !(w->flags&(GAP|NO_PRIOR_LIGHT))&&w->through==w->first+LL_SHORE_OUTCOME_TICKS;
}
static int distinct(const AttemptWindow *a,const AttemptWindow *b){
    return a->pushes&&b->pushes&&complete(a)&&complete(b)&&!a->flags&&!b->flags&&same_life(&a->key,&b->key)&&
           !same_light(a->key.light,b->key.light)&&a->through<b->first&&
           a->release>a->first&&a->freeChoice>a->release&&a->freeChoice<=b->key.grabTick;
}
// The only intake eligible for a descriptive association is the exact
// instance on a fully observed path. Never count one meal per push.
static float associated(const AttemptWindow *w){
    return complete(w)&&!w->flags&&w->pushes&&w->meal?w->absorbed:0;
}

typedef struct {int id,birth,holding,think,kids;float x,y,radius,energy;} PriorLife;
typedef struct {int id,piece,born,grabTick;float grip,carry;} Charge;
typedef struct {
    int tick,epoch,level,n;
    PriorLife life[MAX];
    Light lights[FOOD];
    uint generation[FOOD];
} Prior;
static Prior prior;
static Charge payments[MAX];
static int charges,observing,verified;
static AttemptWindow windows[256];
static int count;
static LLShoreTick recordTick;
static Mote *living(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
static const PriorLife *previous(int id){
    for(int i=0;i<prior.n;i++)if(prior.life[i].id==id)return prior.life+i;
    return NULL;
}

// The scratch bridge calls this at the debit itself. Recompute the two
// components separately while the charged links and owner still exist.
static void observe_charge(const Mote *a,float effort){
    if(!observing)return;
    assert(charges<MAX);
    Charge q={a->id,a->holding};
    if(!(s.materials.controls&MAT_NO_GRIP)){
        float pressure=a->grip>0?a->grip:0;
        q.grip=.011f*(pressure*pressure)/16.f;
        if(a->holding){
            const LLFrond *p=s.materials.pieces+a->holding-1;
            int links=0;
            for(int i=0;i<3;i++)links+=p->links[i]!=0;
            q.born=p->born;q.grabTick=p->grabTick;
            q.carry=(.028f+.022f*links)/(16.f*(.66f+.58f*a->power));
        }
    }
    assert(q.grip+q.carry==effort);
    payments[charges++]=q;
}
static const Charge *charge(int id){
    for(int i=0;i<charges;i++)if(payments[i].id==id)return payments+i;
    return NULL;
}
static void check_charges(void){
    assert(recordTick.efforts==charges);
    for(int i=0;i<charges;i++){
        const LLShoreEffort *reported=recordTick.effort+i;
        const Charge *q=payments+i;
        assert(reported->id==q->id&&reported->piece==q->piece&&reported->pair==!!q->piece);
        assert(reported->grip==q->grip&&reported->carry==q->carry);
        verified++;
    }
}
static void snapshot(void){
    prior.tick=s.tick;prior.epoch=s.epoch;prior.n=s.n;prior.level=coast();
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        prior.life[i]=(PriorLife){a->id,a->birth,a->holding,a->think,a->kids,a->x,a->y,rBody(a)+7,a->energy};
    }
    memcpy(prior.lights,s.lights,sizeof prior.lights);
    memcpy(prior.generation,activeContext->shore.generation,sizeof prior.generation);
    charges=0;
}

static int existed(LLShoreLight light){
    int i=light.slot-1;
    return i>=0&&i<FOOD&&prior.lights[i].type==1&&prior.lights[i].birth==light.born&&
           prior.generation[i]==light.generation;
}

static void push(const LLShoreEffect *e){
    const PriorLife *a=previous(e->holder);
    const Charge *q=charge(e->holder);
    const LLShoreScope *scope=&recordTick.scope;
    assert(a&&q&&q->piece==e->reed.slot&&q->born==e->reed.born&&q->grabTick>0);
    AttemptKey key={scope->seed,scope->rules,scope->epoch,a->id,a->birth,q->piece,q->born,q->grabTick,e->light};
    AttemptWindow *w=NULL;
    for(int i=0;i<count;i++){
        AttemptWindow *old=windows+i;
        if(!same_light(old->key.light,e->light))continue;
        if(same_event(&old->key,&key))w=old;
        else if(!old->meal&&s.tick<=old->first+LL_SHORE_OUTCOME_TICKS)old->flags|=REDIRECTED;
    }
    if(!w){
        assert(count<sizeof windows/sizeof windows[0]);
        w=windows+count++;
        *w=(AttemptWindow){.key=key,.first=s.tick,.through=prior.tick,.initial=a->energy};
        // Retain an excluded key so its second push cannot become an onset.
        if(!existed(e->light)){w->flags|=NO_PRIOR_LIGHT;return;}
        const Light *p=prior.lights+e->light.slot-1;
        assert(p->x==e->fromX&&p->y==e->fromY);
        w->startGap=root(d2(a->x,a->y,p->x,p->y))-a->radius;
        w->habitat=reed_band(elevation(p->x,p->y)-prior.level);
    }
    if((w->flags&(GAP|NO_PRIOR_LIGHT))||s.tick>w->first+LL_SHORE_OUTCOME_TICKS)return;
    assert(w->last<s.tick&&!w->release&&!w->meal&&!w->expired);
    if(!w->last||s.tick!=w->last+1)w->runs++;
    w->last=s.tick;w->pushes++;
}

// Follow the actor for the whole interval, even after the target has gone.
// Costs include the release tick, later grasps and pressure with no reed.
static void observe(AttemptWindow *w){
    const AttemptKey *k=&w->key;
    int t=recordTick.scope.tick;
    if(w->flags&(GAP|NO_PRIOR_LIGHT))return;
    if(recordTick.scope.epoch!=k->epoch||!recordTick.scope.complete){
        if(!complete(w))w->flags|=GAP;
        return;
    }
    const PriorLife *a=previous(k->holder);
    if(!w->release){
        for(int j=0;j<recordTick.hauls;j++){
            const LLShoreHaul *h=recordTick.haul+j;
            if(h->holder==k->holder&&h->reed.slot==k->piece&&h->reed.born==k->born&&
               h->release>LL_SHORE_HELD)w->release=t;
        }
    }else if(!w->freeChoice&&a&&a->birth==k->holderBirth&&!a->holding&&a->think<=t)w->freeChoice=t;
    if(complete(w))return;
    if(w->through+1!=t){w->flags|=GAP;return;}
    w->through=t;
    if(!w->death){
        const Charge *q=charge(k->holder);
        if(!a||a->birth!=k->holderBirth||!q){w->flags|=GAP;return;}
        w->grip+=q->grip;w->carry+=q->carry;
        if(k->piece&&q->piece==k->piece&&q->born==k->born&&q->grabTick==k->grabTick){
            w->heldGrip+=q->grip;w->heldCarry+=q->carry;w->heldTicks++;
        }
        if(t<=w->last)w->decisions+=a->think<=t;
        const Mote *now=living(k->holder);
        if(!now)w->death=t;
        else w->births+=now->kids-a->kids;
        w->delta=(now?(double)now->energy:0.)-w->initial;
    }
    for(int j=0;j<recordTick.meals;j++){
        const LLShoreMeal *m=recordTick.meal+j;
        if(m->eater==k->holder)w->singles+=m->absorbed;
        if(!same_light(k->light,m->light))continue;
        assert(!w->meal&&!w->expired&&t>w->last);
        w->eater=m->eater;w->meal=t;w->absorbed=m->absorbed;
    }
    if(w->meal||w->expired)return;
    if(recordTick.unresolved)w->flags|=UNRESOLVED;
    int i=k->light.slot-1;
    if(s.lights[i].type!=1||activeContext->shore.generation[i]!=k->light.generation||
       s.lights[i].birth!=k->light.born){
        if(t==(k->light.born/HZ+87)*HZ)w->expired=t;
        else w->flags|=LOST;
    }
}

static void read_tick(LLContext *world){
    assert(activeContext==world);
    snapshot();
    observing=1;
    assert(ll_shore_step(world,&recordTick));
    observing=0;
    const LLShoreScope *scope=&recordTick.scope;
    assert(scope->version==LL_SHORE_ABI&&scope->rules==LL_RULE_WORKING_SHORE_V1&&scope->seed==world->seed);
    assert(scope->complete&&scope->tick==prior.tick+1&&scope->tick==s.tick);
    check_charges();
    if(scope->epoch==prior.epoch)
        for(int i=0;i<recordTick.effects;i++)push(recordTick.effect+i);
    for(int i=0;i<count;i++)observe(windows+i);
}
