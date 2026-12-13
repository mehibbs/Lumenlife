// Serial disposable copies. Only a single decision can use the extra turn
// columns. Nobody else in the copy learns from or acts on a prediction.
enum { NATURAL, CROSSING, HIDDEN, SHARED, SWITCHED, TASKS, WINDOW=6*HZ, PERIOD=12*HZ };
static LLContext copySea,twin;
static byte savedLab[sizeof lab];
static int verifyAt,sampled,verified,slots,partnerId;
static FILE *choices;
typedef struct {
    float turn,energy,energy24;
    double food,food24;
    int alive,alive24,births,received,hidden,joined;
    unsigned random24,random;
} Outcome;
static int locate(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return i;
    return -1;
}
static int choose_body(void){
    int at=-1;
    unsigned best=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(a->think>s.tick+1||!mature(a,owner(a->id),s.tick+1))continue;
        uint rank=hash(activeContext->seed^hash((uint)s.tick)^hash((uint)a->id*0x485bca7u));
        if(at<0||rank>best){at=i;best=rank;}
    }
    return at;
}
static void place_body(int to,int from){
    Mote *a=s.life+to;
    *a=sea.state.life[from];
    copySea.tide.bodies[to]=sea.tide.bodies[from];
    copySea.social.bodies[to]=sea.social.bodies[from];
    a->x=W/2;a->y=H/2;a->angle=a->vx=a->vy=0;
    a->light=-1;a->holding=0;a->run=0;
}
// Brief artificial courses keep the adult and its memory, but replace the
// surroundings. One or two participants, no old lights, materials or remains.
static void course(int task,int side,int actor,int peer){
    s.n=(task==HIDDEN||task==SHARED)?2:1;
    s.firstLand=0;
    memset(s.lights,0,sizeof s.lights);
    memset(&s.materials,0,sizeof s.materials);
    copySea.tide.falls=0;
    place_body(0,actor);
    Mote *a=s.life;
    partnerId=0;
    if(s.n==2){
        place_body(1,peer);
        Mote *b=s.life+1;
        partnerId=b->id;
        b->think=s.tick+100;b->cool=b->guard=0;
        memset(b->calls,0,sizeof b->calls);
        b->motor[0]=b->motor[3]=0;b->motor[1]=-1;
        b->angle=PI;b->motor[2]=task==SHARED?.9f:0;
        b->y+=side*16;
        if(task==HIDDEN){
            b->x+=.79f*(132+165*a->gene[1]);
            tide_body(b)->genes[TIDE_VEIL]=1;
            b->flash=1;
        }else b->x+=54;
    }
    float gap=task==HIDDEN?.37f*(132+165*a->gene[1]):42;
    s.lights[0]=(Light){a->x+gap,a->y+side*18,s.n==2?2:1,s.tick};
    if(task==SWITCHED)for(int i=1;i<=2;i++)s.lights[i]=(Light){a->x+gap+8*i,a->y+side*(18+4*i),1,s.tick};
}
static void shift_course(int task,int side,int n){
    if(task==CROSSING&&s.lights[0].type)s.lights[0].y=H/2+side*(24-2*n);
    if(task==SWITCHED&&n==6)for(int i=0;i<3;i++)if(s.lights[i].type)s.lights[i].y=H-s.lights[i].y;
    if(task==HIDDEN&&(n==6||n==12)){
        int index=locate(partnerId);
        if(index<0)return;
        Mote *b=s.life+index;
        b->flash=n==12;b->motor[1]=n==12?1:-1;
    }
}
static Outcome probe(int actor,int peer,int task,int side,int arm){
    copySea=sea;
    activeContext=&copySea;
    memcpy(&lab,savedLab,sizeof lab);
    candidate=0;probeArm=arm;
    scratch=records[branchId];
    if(task)course(task,side,actor,peer);
    double start=lab.byId[branchId];
    Outcome out={0};
    for(int n=0;n<(task?24:WINDOW);n++){
        if(task)shift_course(task,side,n);
        int head=copySea.tide.head;
        ll_step(&copySea,1);
        assert(candidate);
        for(int i=head;i!=copySea.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=copySea.tide.beats[i];
            assert(e.tick==s.tick);
            out.births+=e.kind==LL_BUD&&e.b==branchId;
            out.received+=(e.kind==LL_TAKE||e.kind==LL_PURSUIT)&&e.b==branchId;
            out.joined+=e.kind==LL_SHARE&&(e.a==branchId||e.b==branchId);
        }
        if(task==HIDDEN&&n==6){
            int i=locate(branchId);
            out.hidden=i>=0&&locate(partnerId)>=0&&s.life[i].input[0][8]==0&&stimulus.input[8]>0;
        }
        if(n==23||n==WINDOW-1){
            int i=locate(branchId);
            out.alive=i>=0;out.energy=i>=0?s.life[i].energy:0;
            out.food=lab.byId[branchId]-start;
            out.random=s.rng;
            if(n==23){
                out.food24=out.food;out.energy24=out.energy;
                out.alive24=out.alive;out.random24=out.random;
            }
        }
    }
    out.turn=emitted;
    if(task==NATURAL&&arm==BASE)twin=copySea;
    activeContext=&sea;
    return out;
}
static void trial(int actor,int peer,int task,int side){
    Stimulus reference;
    Outcome original;
    for(int arm=0;arm<ARMS;arm++){
        Outcome q=probe(actor,peer,task,side,arm);
        if(!arm){reference=stimulus;original=q;}
        else assert(!memcmp(&reference,&stimulus,sizeof reference));
        if(task==HIDDEN)assert(reference.input[8]>0);
        fprintf(choices,"steer-%u-%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.12g,%.9g,%d,%.12g,%.9g,%d,%d,%d,%d,%d,%d,%d\n",
            sea.seed,sea.social.enabled,sea.seed,sea.social.enabled,s.epoch,s.tick+1,branchId,
            task,side,task?partnerId:0,arm,q.turn,q.food24,q.energy24,q.alive24,
            q.food,q.energy,q.alive,q.births,q.received,q.joined,q.hidden,
            q.random24!=original.random24,q.random!=original.random);
    }
}
#define EXTRA_FIELDS "variant,eligible,driven,slots,sampled,verified"
static void study_begin(unsigned seed,int social){
    assert(!testing&&!verifyAt);
    memset(records,0,sizeof records);
    eligible=driven=sampled=verified=slots=0;
}
static void study_before(void){
    if(variant||s.tick<MINUTE||s.tick%PERIOD||s.tick+WINDOW>DURATION)return;
    slots++;
    int actor=choose_body();
    if(actor<0)return;
    int peer=-1;
    for(int i=0;i<s.n;i++)if(i!=actor&&s.tick-s.life[i].birth>=maturity(s.life+i)){peer=i;break;}
    branchId=s.life[actor].id;
    memcpy(savedLab,&lab,sizeof lab);
    float originalNight=night;
    testing=1;
    trial(actor,peer,NATURAL,0);
    if(!(s.tick%MINUTE)&&peer>=0)for(int task=CROSSING;task<TASKS;task++)
        for(int side=-1;side<=1;side+=2)trial(actor,peer,task,side);
    testing=candidate=branchId=0;
    memcpy(&lab,savedLab,sizeof lab);
    night=originalNight;
    sampled++;verifyAt=s.tick+WINDOW;
}
static void study_after(void){
    if(verifyAt==s.tick){
        assert(!memcmp(&sea,&twin,sizeof sea));
        verified++;verifyAt=0;
    }
}
static void study_row(void){
    assert(driven<=eligible);
    if(s.tick==DURATION)assert(verified==sampled&&!verifyAt);
    fprintf(worlds,",%d,%d,%d,%d,%d,%d\n",variant,eligible,driven,slots,sampled,verified);
}
static void prediction_study(int smoke){
    choices=output("Choices.csv");
    fprintf(choices,"run,seed,social,epoch,tick,id,task,side,peer,arm,turn,food24,energy24,alive24,food,energy,alive,births,received,joined,hidden,rng24,rng\n");
    for(int seed=71025;seed<=(smoke?71025:71048);seed++){
        for(int social=0;social<2;social++)for(variant=BASE;variant<ARMS;variant++){
            survey(seed,social);
            printf("Checked steering %d social %d arm %d\n",seed,social,variant);
            fflush(stdout);
        }
    }
    assert(!fclose(choices));
}
