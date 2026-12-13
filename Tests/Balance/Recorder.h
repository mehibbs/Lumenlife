// Included in the scratch engine after the inheritance functions.
// No pointers or counters are added to a world. IDs are stable across slot moves.
enum { DURATION=60*60*HZ, DELAY=6*HZ, MAX_LIVES=4096, MAX_EVENTS=32768 };
enum { TOUCH=1, WIDEN, BREAK_OFF, LOST, TIMEOUT, CENSORED };
typedef struct {
    double cost,signal,food,taken,lost,given,received;
    int buds,dead;
    float energy;
} Ledger;
typedef struct {float x,y,dx,dy,speed,fatigue;int habitat;} Position;
typedef struct {int to,pursuit;float removed,converted,gain;} Transfer;
typedef struct {
    int a,b,start,qual,end,reason;
    float prior;
    Ledger initial[2],atEnd[2];
    Position pose[2];
    Transfer forward,back;
} Course;
typedef struct {
    int id,parent,root,epoch,gen,entry,death,slot,paid,hits,pursuits;
    int residence[4];
    float fang,plate;
    double pursued;
    Ledger now,prev;
    Position pos;
    Course course;
    Transfer drain;
} LifeRecord;
static LifeRecord book[MAX_LIVES];
static int recording,blockTick,blockA,blockB,blocked,birthMinute,sampleId;
static Mote alternative;
static int birthControl,focalId,children;
static Course finished[MAX_EVENTS];
static int endings,flushed,scored,nActors,actors[MAX],contacts,exchangeCount;
static double maxResidual;
static int habitat_at(float x,float y){
    float h=elevation(x,y)-coast();
    return h< -24?0:h<=8?1:h<=32?2:3;
}
static void admit(Mote *a,Mote *p){
    assert(a->id>0&&a->id<MAX_LIVES);
    LifeRecord *r=book+a->id;
    assert(!r->id);
    r->id=a->id;r->parent=a->parent;r->gen=a->gen;r->epoch=s.epoch;
    r->root=p?book[p->id].root:a->id;r->entry=s.tick;
    r->now.energy=r->prev.energy=a->energy;
    r->fang=tide_body(a)->genes[TIDE_FANG];r->plate=tide_body(a)->genes[TIDE_PLATE];
    if(p){
        assert(book[p->id].epoch==r->epoch&&book[p->id].gen+1==a->gen);
        book[p->id].now.buds++;
    }
}
// Rewind only the inheritance draws. The real child is constructed normally.
// No output from a previous trial is visible to the parent trajectory.
static void alternate_birth(Mote *a,Mote *p){
    if(focalId&&p->id==focalId)children++;
    if((!recording&&!birthControl)||s.tick>DURATION||(s.tick-1)/(60*HZ)==birthMinute)return;
    birthMinute=(s.tick-1)/(60*HZ);
    sampleId=a->id;
    uint rng=s.rng;
    Mote donor=*p;
    memcpy(donor.hidden,p->bornHidden,sizeof p->hidden);
    memcpy(donor.brain,p->base,sizeof p->brain);
    memcpy(donor.palm.policy,p->palm.origin,sizeof p->palm.policy);
    alternative=*a;
    inherit(&alternative,&donor);
    palm_inherit(&alternative,&donor);
    s.rng=rng;
}
static void observe_cost(Mote *a,float cost){
    Ledger *m=&book[a->id].now;
    m->signal+=(.18f/HZ)*sq(a->calls[3]);
    m->cost+=cost;
}
static int suppressed(Mote *a,Mote *b){
    if(blockTick!=s.tick)return 0;
    if((a->id==blockA&&b->id==blockB)||(a->id==blockB&&b->id==blockA)){
        blocked++;
        return 1;
    }
    return 0;
}
static void exchange(Mote *a,Mote *b,float q,float conversion,float gain){
    LifeRecord *r=book+a->id,*t=book+b->id;
    Tide *tide=&activeContext->tide;
    LLBeat event=tide->beats[(tide->head+LL_BEATS-1)%LL_BEATS];
    assert(event.a==a->id&&event.b==b->id&&event.value==gain&&event.tick==s.tick);
    assert(!r->drain.to&&gain>=0&&gain<=q*conversion&&q*conversion<=q);
    r->drain=(Transfer){b->id,event.kind==LL_PURSUIT,q,q*conversion,gain};
    r->now.taken+=gain;t->now.lost+=q;exchangeCount++;
    if(r->drain.pursuit){
        r->pursuits++;r->paid+=gain>0;t->hits++;r->pursued+=gain;
    }
}
static void gift(Mote *a,Mote *b,float q){
    book[a->id].now.given+=q;book[b->id].now.received+=q;
}
static void check_ledger(Mote *a){
    LifeRecord *r=&book[a->id];
    Ledger *v=&r->now,*p=&r->prev;
    double expected=p->energy-(v->cost-p->cost)-(v->signal-p->signal)+(v->food-p->food)
        +(v->taken-p->taken)-(v->lost-p->lost)-(v->given-p->given)+(v->received-p->received)-48*(v->buds-p->buds);
    double residual=fabs(expected-a->energy);
    if(maxResidual<residual)maxResidual=residual;
    assert(residual<.0001&&r->id==a->id);
    v->energy=a->energy;
    r->prev=*v;
}
static void finish_life(Mote *a){
    check_ledger(a);
    LifeRecord *r=&book[a->id];
    r->death=s.tick;r->now.dead=1;r->slot=-1;
}
static float facing(Position a,Position b){
    float x=b.x-a.x,y=b.y-a.y,d=root(x*x+y*y);
    return d>.0001f?limit((x*a.dx+y*a.dy)/d,-1,1):0;
}
static void close_course(Course *c,int reason){
    if(!c->qual||c->end)return;
    assert(endings<MAX_EVENTS);
    c->end=s.tick;c->reason=reason;
    finished[endings++]=*c;
}
static void observe_courses(void){
    nActors=s.n;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        LifeRecord *r=&book[a->id];
        actors[i]=a->id;r->slot=i;
        r->drain=(Transfer){0};
        r->pos=(Position){a->x,a->y,cs(a->angle),sn(a->angle),root(sq(a->vx)+sq(a->vy)),
                          tide_body(a)->fatigue,habitat_at(a->x,a->y)};
        r->residence[r->pos.habitat]++;
    }
    if(s.tick>DURATION)return;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        TideBody *v=tide_body(a);
        LifeRecord *r=&book[a->id];
        Course *c=&r->course;
        if(c->b&&(v->track!=c->b||v->start!=c->start||book[c->b].death)){
            LifeRecord *b=&book[c->b];
            float dist=root(d2(a->x,a->y,b->pos.x,b->pos.y));
            close_course(c,b->death?LOST:dist>c->prior+1?WIDEN:BREAK_OFF);
            *c=(Course){0};
        }
        if(!v->track||book[v->track].death)continue;
        LifeRecord *b=&book[v->track];
        assert(b->epoch==r->epoch&&b->id==v->track);
        float dist=root(d2(a->x,a->y,b->pos.x,b->pos.y));
        if(!c->b){
            assert(s.tick==v->start);
            c->a=a->id;c->b=v->track;c->start=v->start;
            c->initial[0]=r->prev;c->initial[1]=b->prev;
        }
        c->prior=dist;
        if(!c->qual&&s.tick-v->start>=18&&v->initialRange-dist>20&&v->along>=2){
            c->qual=s.tick;c->pose[0]=r->pos;c->pose[1]=b->pos;
        }
    }
}
static void touch(Mote *a,Mote *b){
    if(s.tick>DURATION)return;
    contacts++;
    Course *first=&book[a->id].course,*second=&book[b->id].course;
    if(first->b==b->id)close_course(first,TOUCH);
    if(second->b==a->id)close_course(second,TOUCH);
}
static Transfer to(int a,int b){
    Transfer t=book[a].drain;
    return t.to==b?t:(Transfer){0};
}
