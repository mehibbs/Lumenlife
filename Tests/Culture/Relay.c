// Two linked observations, with a freely diverging test and a separate replay of a fixed history.
#define SECOND_PASS
#define main first_pass_main
enum {TRANSFER=8};
static float changedTurn;
#include "Culture.c"
#undef main
typedef struct {int tick,pupil,teacher,epoch,second,last,teacherDeath;} Link;
static Link trace;
static Mote shadow[3],last;
static float shown[3];
static int replay,steps,displayTick,firstCopied;
static uint expectedDraw;

static void trace_decision(Mote *a,Mote *teacher,float *input){
    if(!replay||a->id!=trace.pupil)return;
    int first=s.tick==trace.tick;
    if(first)assert(teacher&&teacher->id==trace.teacher);
    uint rng=s.rng;
    int cut=s.logN,lessonCountBefore=s.lessons;
    Event event=s.events[cut%LOG];
    // Counterfactual motor and hand updates. Environmental feedback is held fixed,
    // including the two previous-motor inputs. Use the actual exploration draws.
    assert(!lab.noCopy&&!lab.freeze&&!watch6);
    for(int k=0;k<3;k++){
        Mote *v=shadow+k;
        if(first)*v=*a;
        v->x=a->x;v->y=a->y;v->angle=a->angle;v->holding=a->holding;
        v->energy=a->energy;v->reward=a->reward;
        int previous=v->lessons;
        float original=teacher?teacher->shown[0]:0;
        lab.noCopy=first&&k==1;
        if(first&&k==2)teacher->shown[0]=-original;
        respond(v,input,teacher);
        if(first&&k==2)teacher->shown[0]=original;
        if(first)assert(v->lessons==previous+1);
        if(s.materials.count)palm_decide(v,v->lessons!=previous?v->mentor:0);
        lab.noCopy=0;
        if(!k)expectedDraw=s.rng;else assert(expectedDraw==s.rng);
        s.rng=rng;s.logN=cut;s.events[cut%LOG]=event;s.lessons=lessonCountBefore;
    }
    steps++;firstCopied+=first;
}
static void trace_check(Mote *a){
    if(!replay||a->id!=trace.pupil)return;
    assert(!memcmp(shadow[0].motor,a->motor,sizeof a->motor)&&a->grip==shadow[0].grip);
    assert(!memcmp(shadow[0].brain,a->brain,sizeof a->brain));
    assert(!memcmp(shadow[0].hidden,a->hidden,sizeof a->hidden));
    assert(s.rng==expectedDraw);
}
static void trace_gain(Mote *a){
    if(!replay||a->id!=trace.pupil)return;
    for(int k=0;k<3;k++)shown[k]=shadow[k].motor[0];
    assert(a->shown[0]==shown[0]);
    displayTick=s.tick;
}
static int identity(Mote *a,Mote *b){
    return b&&a->birth==b->birth&&a->parent==b->parent&&a->id==b->id&&
        !memcmp(a->gene,b->gene,sizeof a->gene)&&!memcmp(a->base,b->base,sizeof a->base)&&
        !memcmp(a->bornHidden,b->bornHidden,sizeof a->bornHidden)&&
        !memcmp(a->palm.origin,b->palm.origin,sizeof a->palm.origin)&&
        a->power==b->power&&a->reach==b->reach&&!memcmp(a->calls,b->calls,3*sizeof(float));
}
static void test_link(uint seed,Link e,FILE *out){
    // The earlier enrolment is selected by the first pass, before reading any replay outcome.
    trace=e;steps=displayTick=firstCopied=0;
    Mote *initial=find_actor(&natural,e.pupil);
    assert(initial&&natural.state.tick+1==e.tick);
    for(int k=0;k<3;k++)shown[k]=initial->shown[0];
    displayTick=initial->demo-2*HZ;
    branch=natural;replay=1;
    ll_step(&branch,e.second-e.tick);
    replay=0;
    assert(firstCopied==1&&ll_valid(&branch));
    Mote *middle=find_actor(&branch,e.pupil),*receiver=find_actor(&branch,e.last);
    assert(middle&&receiver&&middle->shown[0]==shown[0]&&middle->demo==displayTick+2*HZ&&middle->demo>e.second);
    last=*receiver;
    prior=branch; // factual state before the second lesson

    // Free continuation from the first omission. No contact or availability is forced.
    branch=natural;
    LL6Trial early={0};
    early.key=(LL6Key){seed,1,e.epoch,e.tick,e.pupil,e.teacher,0};early.omit=LL6_BOTH;
    watch6=&early;ll_step(&branch,1);watch6=NULL;
    assert(early.matched==1&&(early.skipped&LL6_MOVEMENT));
    ll_step(&branch,e.second-e.tick-1);
    int middlePresent=!!find_actor(&branch,e.pupil);
    Mote *candidate=find_actor(&branch,e.last);
    int present=!!candidate,same=identity(&last,candidate);
    if(same){
        TideBody *x=&prior.tide.bodies[receiver-branch.state.life],*y=&branch.tide.bodies[candidate-branch.state.life];
        same=!memcmp(x->genes,y->genes,sizeof x->genes);
    }
    int cut=branch.state.logN,repeat=0;
    ll_step(&branch,1);
    assert(branch.state.logN-cut<=LOG);
    for(int i=cut;i<branch.state.logN;i++){
        Event x=branch.state.events[i%LOG];
        repeat+=x.type==TAUGHT&&x.a==e.last&&x.b==e.pupil;
    }
    fprintf(out,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g",
        seed,e.epoch,e.tick,e.teacher,e.pupil,e.second,e.last,e.teacherDeath,steps,displayTick,
        middlePresent,present,same,repeat,same&&repeat,shown[0],shown[1],shown[2]);
    uint key=hash(seed^hash((uint)e.second)^hash((uint)e.last*0x9e3779b9u));
    static LLContext suppressed;
    LL6Decision reference={0};
    // 0 intact, 1 displayed turn from omission shadow, 2 from mirrored shadow,
    // 3 second lesson omitted, 4 second lesson omitted plus changed turn.
    for(int k=0;k<5;k++){
        LL6Trial trial={0};
        trial.key=(LL6Key){seed,1,e.epoch,e.second,e.last,e.pupil,0};
        trial.omit=k>=3?LL6_BOTH:LL6_KEEP;
        changedTurn=shown[k==2?2:k==1||k==4?1:0];
        treatment=k==1||k==2||k==4?TRANSFER:USUAL;
        branch=prior;watch6=&trial;ll_step(&branch,1);watch6=NULL;treatment=USUAL;
        assert(trial.matched==1);
        if(k>=3)assert(trial.skipped&LL6_MOVEMENT);
        LL6Decision *d=&trial.decision;
        if(!k){
            reference=*d;
            if(checked[e.second])assert(expected[e.second]==ll_hash(&branch)&&expectedTide[e.second]==ll_tide_hash(&branch));
            checked[e.second]=1;expected[e.second]=ll_hash(&branch);expectedTide[e.second]=ll_tide_hash(&branch);
        }
        assert(!memcmp(d->input,reference.input,sizeof d->input));
        assert(!memcmp(d->exploration,reference.exploration,sizeof d->exploration));
        if(k==3)suppressed=branch;
        if(k==4){assert(!memcmp(&suppressed,&branch,sizeof branch));break;}
        Solo alone=solo(e.last,shown[0],key);
        watch6=&trial;ll_step(&branch,DELAY);watch6=NULL;
        fprintf(out,",%.9g,%.9g,%d,%d,%d,%.9g,%d",d->preference[0],d->actual[0],alone.alive,alone.hits,alone.bits,
            trial.moment.food,!!find_actor(&branch,e.last));
    }
    fputc('\n',out);activeContext=&natural;
}
int main(int argc,char **argv){
    assert(argc==2);
    uint seed=(uint)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71024);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    unsigned int saved=ll_fp_begin();
    configure("active");
    ll_init_wild(&natural,seed);arena.tide.wild=1;arena.seed=seed;
    Link links[60]={0};int count=0;
    char name[96],buffer[256];FILE *f=NULL;
    sprintf_s(name,sizeof name,"relays-%u.csv",seed);
    assert(!fopen_s(&f,name,"r")&&f&&fgets(buffer,sizeof buffer,f));
    while(fgets(buffer,sizeof buffer,f)){
        Link e;int deathTick,observed;uint actual;
        assert(sscanf_s(buffer,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d",&actual,&e.epoch,&e.tick,&e.pupil,&e.teacher,
            &deathTick,&e.teacherDeath,&observed,&e.second,&e.last)==10&&actual==seed);
        if(!e.second)continue;
        assert(observed&&e.second>e.tick&&e.second-e.tick<=LATER);
        int present=0;
        for(int j=0;j<count;j++)if(links[j].second==e.second&&links[j].pupil==e.pupil&&links[j].last==e.last)present=1;
        if(!present){assert(count<60);links[count++]=e;}
    }
    assert(!fclose(f));
#define MEASURES(k) "," k "Preference," k "Turn," k "Available," k "Hits," k "Bits," k "Food," k "Alive"
    FILE *out=csv(seed,"chains","seed,epoch,tick,teacher,pupil,second,last,teacherDeath,decisions,gainTick,middlePresent,lastPresent,same,lastRepeated,repeated,shown,omitted,mirrored"
        MEASURES("usual") MEASURES("skip") MEASURES("mirror") MEASURES("off"));
    int read=0;
    for(int t=1;t<=LIMIT;t++){
        while(read<count&&links[read].tick==t){float priorNight=night;test_link(seed,links[read++],out);night=priorNight;}
        ll_step(&natural,1);
        if(checked[t])assert(expected[t]==ll_hash(&natural)&&expectedTide[t]==ll_tide_hash(&natural));
    }
    assert(read==count&&ll_valid(&natural)&&!fclose(out));
    FILE *verify=csv(seed,"verify","seed,hash,tideHash,chains");
    fprintf(verify,"%u,%u,%u,%d\n",seed,ll_hash(&natural),ll_tide_hash(&natural),count);
    assert(!fclose(verify));
    ll_fp_end(saved);
    return 0;
}
