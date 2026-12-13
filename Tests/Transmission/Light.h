// Each opportunity belongs to a receiver, independently of any lesson.
enum { INTACT, MASK, PARTNER, LAG, LIGHT_ARMS };
typedef struct {int id;float x,y,pulse;} Source;
typedef struct {int tick,n;Source body[MAX];Light food[FOOD];} Scene;
typedef struct {
    int epoch,tick,receiver,sender,donor,history,previous,current;
    float distance,solitary,paired,crowd,pulse[LIGHT_ARMS];
} Exposure;
typedef struct {
    int teacher,read,acted;
    uint draws;
    float input[IN],turn;
} Reading;
static Exposure sample[LIMIT/WINDOW],*target;
static int condition,checkTick;
static Scene scenes[HZ+1];
static LLContext branch,atDecision,firstTick,sixSeconds;
static Reading reading[LIGHT_ARMS];

static void light_tables(void){
    receptions=table("Light","window,epoch,tick,receiver,sender,donor,history,previous,current,distance,solitary,paired,crowd,"
        "pulse,cost,arm,substitute,positive,negative,signed,teacher,turn,food,energy,alive,senderAlive");
}
// The entire emission pass and the deposit have finished. No body has yet moved.
static void emission(void){
    if(phase!=CENSUS)return;
    int w=(s.tick-1)/WINDOW;
    if(sample[w].tick||s.tick-w*WINDOW>WINDOW-FOLLOW)return;
    Scene *p=&scenes[s.tick%(HZ+1)];
    p->tick=s.tick;p->n=s.n;
    memcpy(p->food,s.lights,sizeof s.lights);
    for(int i=0;i<s.n;i++){
        Mote *b=s.life+i;
        p->body[i]=(Source){b->id,b->x,b->y,b->calls[3]};
    }
}
static int food_near(const Scene *p,const Source *b){
    int count=0;
    for(int i=0;i<FOOD;i++){
        const Light *v=&p->food[i];
        count+=v->type&&d2(b->x,b->y,v->x,v->y)<sq(86);
    }
    return count;
}
static void select_light(Mote *a,Mote *b,float *f){
    int w=(s.tick-1)/WINDOW,at=s.tick-w*WINDOW;
    Exposure *x=sample+w;
    if(x->tick||!b||at<=HZ||at>WINDOW-FOLLOW||a->energy<=0)return;
    float distance=d2(a->x,a->y,b->x,b->y);
    float range=(120+66*a->gene[1])*(1+.24f*night);
    if(1-distance*(1/sq(range))<=0)return;
    assert(tide_visible(b,distance,132+165*a->gene[1]));
    x->epoch=s.epoch;x->tick=s.tick;x->receiver=a->id;x->sender=b->id;
    x->distance=root(distance);x->solitary=f[2];x->paired=f[5];x->crowd=f[11];
    x->pulse[INTACT]=b->calls[3];
    const Scene *now=scenes+s.tick%(HZ+1),*past=scenes+(s.tick-HZ)%(HZ+1);
    assert(now->tick==s.tick&&past->tick==s.tick-HZ&&now->body[slot(b)].id==b->id);
    x->current=food_near(now,now->body+slot(b));
    for(int i=0;i<past->n;i++)if(past->body[i].id==b->id){
        x->history=1;x->pulse[LAG]=past->body[i].pulse;
        x->previous=food_near(past,past->body+i);
    }
    // Shuffle the other live senders by a separate random key. Substitute only
    // the first one's pulse at b's original gain, never its body or its location.
    uint best=0;
    for(int i=0;i<s.n;i++){
        Mote *d=s.life+i;
        if(d==a||d==b||d->energy<=0)continue;
        uint k=hash(seed^hash(s.tick)^hash((uint)d->id*0x9e3779b9u));
        if(!x->donor||k<best){x->donor=d->id;x->pulse[PARTNER]=d->calls[3];best=k;}
    }
}
// Called only at the two direct reads. The band integrator still sums every
// contributor in native order and saturates the two totals separately.
static int selected(Mote *a){
    return phase==FORK&&s.tick==target->tick&&a->id==target->receiver;
}
static float received(Mote *a,Mote *b){
    if(selected(a)&&b->id==target->sender)return target->pulse[condition];
    return b->calls[3];
}
static void check_light(Mote *a,Mote *b,Mote *teacher,float *f){
    if(!selected(a))return;
    assert(b&&b->id==target->sender&&b->calls[3]==target->pulse[INTACT]&&s.epoch==target->epoch);
    Reading *r=reading+condition;
    r->read++;r->teacher=teacher?teacher->id:0;
    memcpy(r->input,f,sizeof r->input);
    assert(f[27]==target->pulse[condition]*f[10]);
    if(condition==INTACT)atDecision=branch;
    else {
        // Includes sender activation and metabolic debit, every other actor,
        // world RNG, trail grids, pursuit tracking and the full social state.
        assert(!memcmp(&branch,&atDecision,sizeof branch)&&reading->teacher==r->teacher);
        for(int i=0;i<IN;i++)if(i!=12&&i!=13&&i!=27)assert(!memcmp(f+i,reading->input+i,sizeof(float)));
        if(condition==MASK){
            assert(f[12]<=reading->input[12]&&f[13]<=reading->input[13]);
            assert(f[target->pulse[INTACT]<0?12:13]==reading->input[target->pulse[INTACT]<0?12:13]);
        }
    }
}
static void measure_light(Mote *a){
    if(!selected(a))return;
    Reading *r=reading+condition;
    r->acted++;r->turn=a->motor[0];r->draws=s.rng;
    assert(r->draws==reading->draws);
}
static void light_forks(Exposure *x){
    assert(phase==REPLAY&&s.tick+1==x->tick&&checkTick<x->tick);
    target=x;phase=FORK;
    memset(reading,0,sizeof reading);
    for(condition=0;condition<LIGHT_ARMS;condition++){
        if((condition==PARTNER&&!x->donor)||(condition==LAG&&!x->history))continue;
        branch=field;
        lab.byId[x->receiver]=0;
        ll_step(&branch,1);
        const Reading *r=reading+condition;
        assert(r->read==1&&r->acted==1);
        if(condition==INTACT)firstTick=branch;
        if(!memcmp(r->input,reading->input,sizeof r->input))assert(!memcmp(&branch,&firstTick,sizeof branch));
        ll_step(&branch,FOLLOW-1);
        if(condition==INTACT){sixSeconds=branch;checkTick=s.tick;}
        if(!memcmp(r->input,reading->input,sizeof r->input))assert(!memcmp(&branch,&sixSeconds,sizeof branch));
        const Mote *p=person(&branch,x->receiver);
        fprintf(receptions,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%d,%d\n",
            seed,mode,(x->tick-1)/WINDOW,x->epoch,x->tick,x->receiver,x->sender,x->donor,x->history,x->previous,
            x->current,x->distance,x->solitary,x->paired,x->crowd,x->pulse[INTACT],(.18f/HZ)*sq(x->pulse[INTACT]),
            condition,x->pulse[condition],r->input[12],r->input[13],r->input[27],r->teacher,r->turn,
            lab.byId[x->receiver],p?p->energy:0,!!p,!!person(&branch,x->sender));
    }
    activeContext=&field;phase=REPLAY;night=darkness();
}
