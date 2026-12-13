// The unit is a bud, including those with no accepted demonstration.
// Record the first uninterrupted bout. Do not fill later slots with repeats.
enum { FULL, OMIT, SINGLE, SHUFFLE, REVERSE, UPSTREAM_OFF, UPSTREAM_SHUFFLE, BLOCKED, ARMS };
typedef struct {float motor[MOT],grip;} Action;
typedef struct {int tick,gain,decision,kind;Action action;} Lesson;
typedef struct {
    int epoch,birth,parent,root,death,copies,teacher,n,other,stop;
    int donor,chain,until,checked,scored;
    Lesson offer,bout[LENGTH];
    Action without,shuffled;
    Policy *copy;
} Life;
static Life life[BODIES];
static int accepted,pending[MAX],pendingCount;
static uint expectedRng;

static void teaching_tables(void){
    pupils=table("Pupils","epoch,id,birth,parent,root,death,copies,teacher,teacherRoot,teacherDeath,n,first,last,other,donor,chain,checked,scored");
    examples=table("Displays","epoch,id,teacher,ordinal,tick,gain,decision,kind,turn,pace,exchange,pulse,grip");
    courses=table("Courses","epoch,id,tick,arm,turn,first,now,delayFirst,delay,rotateFirst,rotate");
}
static int last(const Life *p){return p->n?p->bout[p->n-1].tick:0;}
static void admit(Mote *a){
    if(phase!=CENSUS)return;
    assert(a->id>0&&a->id<BODIES);
    Life *p=&life[a->id];
    assert(!p->epoch);
    p->epoch=s.epoch;p->birth=a->birth;p->parent=a->parent;
    p->root=a->parent?life[a->parent].root:a->id;
    assert(p->root&&(!a->parent||life[a->parent].epoch==p->epoch));
}
static Action shown(const Mote *a){
    Action v;
    memcpy(v.motor,a->shown,sizeof v.motor);v.grip=a->palm.shown[0];return v;
}
static void replace_action(Mote *a,Action v){
    memcpy(a->shown,v.motor,sizeof a->shown);a->palm.shown[0]=v.grip;
}
static Action from_copy(const Policy *q){
    Action v;
    memcpy(v.motor,q->m.motor,sizeof v.motor);v.grip=q->m.grip;return v;
}
static void display(Mote *a,int kind){
    if(phase==CENSUS){
        life[a->id].offer=(Lesson){0,s.tick,a->think-6,kind,shown(a)};
    }else if(phase==REPLAY){
        Life *p=&life[a->id];
        if(!p->copy||s.tick>p->until)return;
        assert(!memcmp(a->shown,p->copy[FULL].m.motor,sizeof a->shown));
        p->without=from_copy(p->copy+OMIT);
        if(p->donor)p->shuffled=from_copy(p->copy+SHUFFLE);
    }
}
static void learned(Mote *a,Mote *teacher){
    if(phase!=CENSUS)return;
    accepted++;
    Life *p=&life[a->id],*t=&life[teacher->id];
    assert(p->epoch==t->epoch&&s.epoch==p->epoch&&a->lessons==++p->copies);
    if(!p->parent)return;
    if(!p->n)p->teacher=teacher->id;
    if(p->teacher!=teacher->id){
        if(!p->other)p->other=s.tick;
        p->stop=1;
    }
    if(p->stop||p->n==LENGTH||(p->n&&s.tick-p->bout[0].tick>SEQUENCE))return;
    Lesson e=t->offer;
    assert(e.gain==teacher->demo-2*HZ&&e.gain<s.tick&&e.decision>0&&e.decision<=e.gain);
    assert(!memcmp(teacher->shown,e.action.motor,sizeof e.action.motor));
    if(p->n&&e.decision<=p->bout[p->n-1].decision){p->stop=1;return;}
    e.tick=s.tick;p->bout[p->n++]=e;
}
static void link_pupils(void){
    for(int i=1;i<=s.serial;i++){
        Life *p=&life[i];
        if(!p->n)continue;
        if(p->until<last(p))p->until=last(p);
        // Shuffle a whole observed sequence, without inventing a demonstration
        // or borrowing a future one. Donor identifies its recipient, not a slot.
        uint best=0;
        for(int j=1;j<=s.serial;j++){
            Life *d=&life[j];
            if(d->epoch!=p->epoch||d->teacher==p->teacher||d->teacher==i||d->n<p->n||
                d->bout[p->n-1].tick>=p->bout[0].tick)continue;
            uint k=hash(seed^hash(i)^hash((uint)j*0x9e3779b9u));
            if(!p->donor||k<best){best=k;p->donor=j;}
        }
        // A -> B -> C. C has never copied anyone else. B's actual movement
        // must postdate or include B's final update before C can observe it.
        Life *b=&life[p->teacher];
        if(!b->n||b->teacher==i||p->bout[0].decision<last(b)||p->bout[0].tick>last(b)+NEXT)continue;
        assert(b->epoch==p->epoch&&last(b)<p->bout[0].tick);
        p->chain=1;
        int gain=p->bout[p->n-1].gain;
        if(b->until<gain)b->until=gain;
    }
}
static int enabled(const Life *p,int k){
    if(k==SINGLE||k==REVERSE)return p->n>=2;
    if(k==SHUFFLE)return !!p->donor;
    if(k>=UPSTREAM_OFF)return p->chain&&(k!=UPSTREAM_SHUFFLE||life[p->teacher].donor);
    return 1;
}
// Retain the earlier changes to this policy only. The physical history,
// rewards, prior motor sensations, social records and offers stay factual.
static void restore_learning(Mote *a,const Policy *prior){
    SocialBody *b=social_body(a);
#define RESTORE(x) memcpy(&a->x,&prior->m.x,sizeof a->x)
    RESTORE(hidden);RESTORE(brain);RESTORE(elig);RESTORE(trace);RESTORE(value);
    RESTORE(memory);RESTORE(input);RESTORE(slope);RESTORE(neural);
    RESTORE(credit);RESTORE(baseline);RESTORE(palm.policy);RESTORE(palm.elig);
#undef RESTORE
    memcpy(b->brain,prior->social.brain,sizeof b->brain);
    memcpy(b->elig,prior->social.elig,sizeof b->elig);
    memcpy(b->value,prior->social.value,sizeof b->value);
    memcpy(b->trace,prior->social.trace,sizeof b->trace);
}
static int active_bout(const Life *p){
    return p->n&&s.tick>=p->bout[0].tick&&s.tick<=p->until;
}
static void learn_on_copies(Mote *a,Mote *teacher,float *input){
    Life *p=&life[a->id];
    if(!active_bout(p))return;
    int first=s.tick==p->bout[0].tick;
    if(first){
        assert(!p->copy&&a->lessons==0);
        p->copy=calloc(ARMS,sizeof(Policy));assert(p->copy);
    }
    int index=-1;
    for(int i=0;i<p->n;i++)if(p->bout[i].tick==s.tick)index=i;
    if(index>=0){
        assert(teacher&&teacher->id==p->teacher&&p->bout[index].gain==teacher->demo-2*HZ);
        assert(!memcmp(teacher->shown,p->bout[index].action.motor,sizeof teacher->shown));
        p->checked++;
    }
    // Respond and the hand use the live slot. Restore every write before the
    // actual response, including the event ring cell and the imitation draw.
    Policy initial={*a,*social_body(a)};
    Action actual={0};
    if(teacher)actual=shown(teacher);
    uint rng=s.rng;
    int log=s.logN,total=s.lessons;
    Event saved=s.events[log%LOG];
    assert(!watch6&&!lab.noCopy&&!lab.freeze);
    for(int k=0;k<ARMS;k++)if(enabled(p,k)){
        Policy *v=p->copy+k;
        if(!first)restore_learning(a,v);
        if(index>=0){
            lab.noCopy=k==OMIT||k==BLOCKED||(k==SINGLE&&index>0);
            if(k==REVERSE)replace_action(teacher,p->bout[p->n-1-index].action);
            if(k==SHUFFLE)replace_action(teacher,life[p->donor].bout[index].action);
            if(k==UPSTREAM_OFF||k==BLOCKED)replace_action(teacher,life[p->teacher].without);
            if(k==UPSTREAM_SHUFFLE)replace_action(teacher,life[p->teacher].shuffled);
        }
        int seen=a->lessons;
        respond(a,input,teacher);
        if(index>=0)assert(a->lessons==seen+1);
        if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);
        lab.noCopy=0;
        v->m=*a;v->social=*social_body(a);
        if(k==FULL)expectedRng=s.rng;else assert(expectedRng==s.rng);
        if(k==BLOCKED)assert(!memcmp(v,p->copy+OMIT,sizeof *v));
        assert(s.logN-log==a->lessons-seen);
        *a=initial.m;*social_body(a)=initial.social;
        if(teacher)replace_action(teacher,actual);
        s.rng=rng;s.logN=log;s.lessons=total;s.events[log%LOG]=saved;
    }
}
static void check_lesson(Mote *a){
    Life *p=&life[a->id];
    if(!active_bout(p))return;
    Policy *q=p->copy;
    assert(s.rng==expectedRng&&!memcmp(a,&q->m,sizeof *a));
    assert(!memcmp(social_body(a),&q->social,sizeof q->social));
    if(s.tick==last(p)){
        assert(pendingCount<MAX&&p->checked==p->n&&a->lessons==p->n);
        pending[pendingCount++]=a->id;
    }
}
// Do not switch contexts or rebuild scratch grids during a world step.
static void run_courses(void){
    phase=IDLE;
    arena.tide.wild=1;arena.social.enabled=mode;arena.seed=seed;
    for(int i=0;i<pendingCount;i++){
        int id=pending[i];
        Life *p=&life[id];
        Mote *a=person(&field,id);
        if(!a){assert(p->death==last(p));continue;}
        TideBody *body=&field.tide.bodies[a-field.state.life];
        assert(!p->scored&&field.state.tick==last(p));
        activeContext=&arena;
        for(int k=0;k<BLOCKED;k++)if(enabled(p,k))
            test_policy(p->epoch,id,last(p),k,p->copy+k,body->genes);
        p->scored=1;
    }
    pendingCount=0;activeContext=&field;night=darkness();phase=REPLAY;
}
static void report_lessons(void){
    int buds=0;
    for(int id=1;id<=s.serial;id++){
        Life *p=&life[id],*t=&life[p->teacher];
        if(!p->parent)continue;
        buds++;
        assert(p->checked==p->n&&p->scored==(p->n&&p->death!=last(p)));
        fprintf(pupils,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            seed,mode,p->epoch,id,p->birth,p->parent,p->root,p->death,p->copies,p->teacher,t->root,t->death,
            p->n,p->bout[0].tick,last(p),p->other,p->donor,p->chain,p->checked,p->scored);
        for(int i=0;i<p->n;i++){
            Lesson e=p->bout[i];float *v=e.action.motor;
            fprintf(examples,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                seed,mode,p->epoch,id,p->teacher,i+1,e.tick,e.gain,e.decision,e.kind,v[0],v[1],v[2],v[3],e.action.grip);
        }
        free(p->copy);
    }
    assert(buds==s.births);
}
