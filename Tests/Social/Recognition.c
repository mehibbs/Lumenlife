// Laboratory matching and short observations of free-living social Lumes.
// Recognition.ps1 compiles this file against a scratch copy of the native core.
#ifdef NDEBUG
#error Recognition requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#endif
#define LL_LAB 1
#include "LumenCore/LumenCore.c"

static LLContext field,twin,copy;
static FILE *table(const char *name,const char *columns){
    FILE *f=NULL;
    assert(!fopen_s(&f,name,"w")&&f);
    fprintf(f,"%s\n",columns);
    return f;
}

// Two different histories which the older affinity score cannot distinguish.
// Meet and contact supply real traces. Replay their fixed sensor snapshots in
// a controlled choice task, with arbitrary reward mappings in both directions.
enum { GIFT_CUE, MEAL_CUE, STRANGER, N_CUES, ACTIVE=0, FROZEN, LEGACY, UNRELATED };
typedef struct {float old[IN],extra[LL_SOCIAL_INPUTS];} Cue;
static void make_cues(uint seed,int mirror,Cue cues[N_CUES]){
    configure("active");
    ll_init_social(&field,seed);
    s.tick=800;s.n=4;
    memset(s.lights,0,sizeof s.lights);
    Mote *a=s.life,*donor=a+1,*sharer=a+2;
    for(int i=0;i<s.n;i++){
        Mote *p=s.life+i;
        p->x=900;p->y=585;p->birth=0;
        p->vx=p->vy=p->angle=0;p->energy=61;
        activeContext->tide.bodies[i]=activeContext->tide.bodies[1];
    }
    donor->motor[2]=-.85f;
    donor->x=a->x-20;
    sharer->x=a->x+46;
    s.life[3].x=200;
    for(int k=0;k<3;k++){
        s.tick+=6*HZ;
        a->energy=donor->energy=sharer->energy=61;
        meet(donor,a);
        s.lights[0]=(Light){a->x+23,a->y,2,s.tick};
        senseGrid();contact(a);
        assert(!s.lights[0].type);
    }
    assert(s.gifts==3&&s.joins==3);
    assert(affinity(a,donor->id)==1&&affinity(a,sharer->id)==1);
    a->flash=a->boost=0;a->energy=61;
    s.tick+=10*HZ;
    for(int j=0;j<10;j++)social_fade(social_body(a));
    for(int k=0;k<N_CUES;k++){
        for(int j=1;j<4;j++){
            Mote *p=s.life+j;
            p->x=200;p->energy=61;p->demo=0;p->flash=0;
            p->clan=(a->clan+1)%K;
        }
        Mote *peer=s.life+1+k;
        peer->x=a->x+48;peer->y=a->y+mirror*18;
        senseGrid();
        Cue *c=cues+k;
        memset(c,0,sizeof *c);
        assert(!sense(a,c->old));
        SocialBody *b=social_body(a);
        assert(b->neighbour==peer->id);
        memcpy(c->extra,b->input,sizeof c->extra);
    }
    assert(!memcmp(cues[0].old,cues[1].old,sizeof cues[0].old));
    for(int i=0;i<LL_SOCIAL_INPUTS;i++){
        assert(cues[0].extra[i]==(i==LL_RECEIVED?cues[1].extra[LL_TOGETHER]:0));
        assert(cues[1].extra[i]==(i==LL_TOGETHER?cues[0].extra[LL_RECEIVED]:0));
        assert(!cues[STRANGER].extra[i]);
    }
    assert(cues[0].extra[LL_RECEIVED]>.8f&&cues[STRANGER].old[15]==0);
}
static int choice(Mote *a,Cue *cue,int arm){
    SocialBody *b=social_body(a);
    if(arm==LEGACY)memset(b->input,0,sizeof b->input);
    else memcpy(b->input,cue->extra,sizeof b->input);
    respond(a,cue->old,NULL);
    return a->motor[0]>0?1:-1;
}
/* TEST:recognition-cues-end */
static void session(FILE *out,uint seed,int mirror,int rule,int arm,Cue cues[N_CUES]){
    const char *names[]={"active","frozen","affinity","unrelated"};
    configure(arm==FROZEN?"frozen":"active");
    ll_init_social(&field,seed);
    Mote *a=s.life;
    SocialBody *b=social_body(a);
    for(int phase=0;phase<3;phase++){
        int label=phase==1?-rule:rule;
        for(int block=0;block<4;block++){
            int wins=0,paired=0,swapped=0,unknown=0,unfamiliar=0;
            for(int i=0;i<32;i++){
                s.tick+=6;
                // Examine both histories from the very same incoming state.
                // The score, companion schedule and rule stay outside the body.
                uint draw=s.rng;
                Mote before=*a;
                SocialBody initial=*b;
                int moves[N_CUES];
                for(int k=0;k<N_CUES;k++){
                    moves[k]=choice(a,&cues[k],arm);
                    *a=before;*b=initial;s.rng=draw;
                }
                for(int k=0;k<2;k++){
                    int wanted=k?-label:label;
                    paired+=moves[k]==wanted;
                    swapped+=moves[1-k]==wanted;
                    unknown+=moves[STRANGER]==wanted;
                }
                int shown=hash(seed+0x4b4d77u*(uint)(s.tick/6))&1;
                int action=choice(a,&cues[shown],arm);
                assert(action==moves[shown]&&brain_valid(a));
                int correct=action==(shown?-label:label);
                unfamiliar+=moves[STRANGER]==(shown?-label:label);
                wins+=correct;
                // Reward is delivered to the previous action, as in Probe.c.
                int paid=arm==UNRELATED?(hash(seed^0x791a3du^(uint)s.tick)&1):correct;
                a->reward=paid?11.f:-11.f;
            }
            assert(unknown==32&&paired+swapped==64);
            if(arm==FROZEN||arm==LEGACY)assert(paired==32);
            fprintf(out,"%u,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d\n",
                seed,mirror,rule,names[arm],phase+1,32*(block+1),wins,paired,swapped,unknown,unfamiliar);
        }
    }
}
static void lab_task(uint first,uint count){
    FILE *f=table("Training.csv","seed,mirror,rule,arm,phase,through,trained,matched,swapped,stranger,unfamiliar");
    for(uint seed=first;seed<first+count;seed++)for(int mirror=-1;mirror<=1;mirror+=2){
        Cue cues[N_CUES];
        make_cues(seed,mirror,cues);
        for(int rule=-1;rule<=1;rule+=2)for(int arm=ACTIVE;arm<=UNRELATED;arm++)
            session(f,seed,mirror,rule,arm,cues);
    }
    assert(!fclose(f));
}

// Observe the first separated return of each ordered pair. Keep the earlier
// affinity, preceding memory, concurrent learning and noise on every path.
enum { N_ID=2048, STOP=30*60*HZ, WINDOW=6*HZ };
enum { QUIET, RECORDING, ACTUAL, CLEARED, SUBSTITUTE, BIRTH_WEIGHTS };
enum { GAVE=1, RECEIVED=2, TOGETHER=4, TOOK=8, LOST=16 };
typedef struct {int last,kind,away,seen;} Pair;
typedef struct {
    int epoch,tick,id,peer,donor,last,kind,away;
    float distance,legacy,input[LL_SOCIAL_INPUTS],other[LL_SOCIAL_INPUTS];
} Scene;
typedef struct {
    float turn,tap,energy;
    int give,take,shared,alive;
} Outcome;
static Pair history[N_ID][N_ID];
static Scene queued[MAX],focus;
static Outcome result;
static int mode,entered,responded,enrolled,exchanges,returns,recalled;
static Mote *by_serial(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
static void note(int a,int b,int kind){
    assert(a>0&&b>0&&a!=b&&a<N_ID&&b<N_ID);
    Pair *p=&history[a][b];
    if(p->last!=s.tick)p->kind=0;
    p->last=s.tick;p->away=0;p->kind|=kind;
}
static void observe(int head){
    Tide *t=&field.tide;
    for(int i=head;i!=t->head;i=(i+1)%LL_BEATS){
        LLBeat e=t->beats[i];assert(e.tick==s.tick);
        if(e.kind==LL_SHARE){note(e.a,e.b,TOGETHER);note(e.b,e.a,TOGETHER);}
        else if(e.kind==LL_GIVE){note(e.a,e.b,GAVE);note(e.b,e.a,RECEIVED);}
        else if(e.kind==LL_TAKE||e.kind==LL_PURSUIT){note(e.a,e.b,TOOK);note(e.b,e.a,LOST);}
        else continue;
        exchanges++;
    }
    if(s.tick%(HZ/2))return;
    for(int i=0;i<s.n;i++)for(int j=i+1;j<s.n;j++){
        Mote *a=s.life+i,*b=s.life+j;
        Pair *p=&history[a->id][b->id];
        // Max vision 297. A long gap in contact alone is insufficient.
        if(p->last&&!p->away&&s.tick>p->last&&d2(a->x,a->y,b->x,b->y)>sq(300))
            p->away=history[b->id][a->id].away=s.tick;
    }
}
static int focal(Mote *a){
    return mode>=ACTUAL&&s.tick==focus.tick&&a->id==focus.id;
}
static void inspect_input(Mote *a,const float *sensors){
    SocialBody *b=social_body(a);
    if(focal(a)){
        assert(!entered++&&b->neighbour==focus.peer&&sensors[15]==focus.legacy);
        assert(!memcmp(b->input,focus.input,sizeof b->input));
        if(mode==CLEARED)memset(b->input,0,sizeof b->input);
        if(mode==SUBSTITUTE)memcpy(b->input,focus.other,sizeof b->input);
        return;
    }
    if(mode!=RECORDING||!b->neighbour)return;
    assert(a->id<N_ID&&b->neighbour<N_ID);
    Pair *p=&history[a->id][b->neighbour];
    if(!p->last||!p->away||p->seen||s.tick-p->last<10*HZ)return;
    Mote *peer=by_serial(b->neighbour);assert(peer);
    if(peer->parent==a->id||a->parent==peer->id)return;
    float d=d2(a->x,a->y,peer->x,peer->y);
    if(d<sq(40)||d>sq(100))return;
    p->seen=1;returns++;
    // Retained transfer history must predate the separation. Repeated
    // glimpses on approach alone do not establish the original encounter.
    const LLSocialMemory *own=NULL,*other=NULL;
    for(int i=0;i<LL_SOCIAL_SLOTS;i++){
        const LLSocialMemory *m=b->peers+i;
        if(m->id==peer->id){own=m;continue;}
        if(!m->id)continue;
        // Nearest familiarity, deterministic hash in a tie, no selection
        // for favourable payoffs or for a particular direction of change.
        float gap=fabsf(m->trace[LL_FAMILIAR]-b->input[LL_FAMILIAR]);
        float best=other?fabsf(other->trace[LL_FAMILIAR]-b->input[LL_FAMILIAR]):2;
        if(!other||gap<best||(gap==best&&hash(m->id)<hash(other->id)))other=m;
    }
    assert(own&&p->last<p->away&&p->away<s.tick);
    if(own->lastContact!=p->last)return;
    recalled++;
    if(!other)return;
    assert(enrolled<MAX);
    Scene *q=queued+enrolled++;
    *q=(Scene){s.epoch,s.tick,a->id,peer->id,other->id,p->last,p->kind,p->away,root(d),sensors[15]};
    memcpy(q->input,b->input,sizeof q->input);
    memcpy(q->other,other->trace,sizeof q->other);
}
static float inspect_drive(Mote *a,SocialBody *b,int k){
    // Only the motor contribution is evaluated at its inherited setting.
    // The critic, representation, updated weights and eligibility stay intact.
    return mode==BIRTH_WEIGHTS&&focal(a)?social_dot(b,b->base[k]):b->drive[k];
}
static void inspect_motor(Mote *a){
    if(!focal(a))return;
    assert(entered==1&&!responded++);
    result.turn=a->motor[0];result.tap=a->motor[2];
}
static Outcome trial(int arm){
    assert(twin.state.tick+1==focus.tick);
    copy=twin;
    mode=arm;entered=responded=0;result=(Outcome){0};
    for(int n=0;n<WINDOW;n++){
        int head=copy.tide.head;
        ll_step(&copy,1);
        if(n==0){
            assert(entered==1&&responded==1&&s.epoch==focus.epoch);
            if(arm==ACTUAL)assert(!memcmp(&copy,&field,sizeof field));
        }
        for(int i=head;i!=copy.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=copy.tide.beats[i];assert(e.tick==s.tick);
            int direct=e.a==focus.id&&e.b==focus.peer;
            if(direct&&e.kind==LL_GIVE)result.give=1;
            if(direct&&(e.kind==LL_TAKE||e.kind==LL_PURSUIT))result.take=1;
            if(e.kind==LL_SHARE&&(direct||(e.b==focus.id&&e.a==focus.peer)))result.shared=1;
        }
    }
    Mote *a=by_serial(focus.id);
    if(a){result.alive=1;result.energy=a->energy;}
    mode=QUIET;
    return result;
}
static void field_task(uint seed){
    configure("active");
    char name[64];
    sprintf_s(name,sizeof name,"Returns-%u.csv",seed);
    FILE *f=table(name,"seed,epoch,tick,id,peer,donor,last,kind,away,distance,affinity,familiar,received,lost,shared,"
                  "otherFamiliar,otherReceived,otherLost,otherShared,arm,turn,tap,give,take,pearl,alive,energy");
    ll_init_social(&field,seed);ll_init_social(&twin,seed);
    const char *names[]={"actual","cleared","substitute","birth"};
    int tested=0;
    for(int tick=1;tick<=STOP;tick++){
        int head=field.tide.head;
        mode=RECORDING;enrolled=0;
        ll_step(&field,1);
        mode=QUIET;
        assert(s.serial<N_ID);
        observe(head);
        for(int i=0;i<enrolled;i++){
            focus=queued[i];
            const Scene *q=&focus;
            for(int arm=ACTUAL;arm<=BIRTH_WEIGHTS;arm++){
                Outcome r=trial(arm);
                fprintf(f,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,",seed,q->epoch,q->tick,q->id,q->peer,
                        q->donor,q->last,q->kind,q->away,q->distance,q->legacy);
                for(int k=0;k<LL_SOCIAL_INPUTS;k++)fprintf(f,"%.9g,",q->input[k]);
                for(int k=0;k<LL_SOCIAL_INPUTS;k++)fprintf(f,"%.9g,",q->other[k]);
                fprintf(f,"%s,%.9g,%.9g,%d,%d,%d,%d,%.9g\n",names[arm-ACTUAL],r.turn,r.tap,r.give,r.take,r.shared,r.alive,r.energy);
            }
            tested++;
        }
        ll_step(&twin,1);
    }
    assert(!fclose(f));
    assert(ll_valid(&field)&&ll_valid(&twin)&&!memcmp(&field,&twin,sizeof twin));
    assert(exchanges==s.raids+s.gifts+s.joins);
    sprintf_s(name,sizeof name,"Check-%u.csv",seed);
    f=table(name,"seed,tick,epoch,population,births,deaths,transfers,returns,recalled,tested,hash,tide,social");
    fprintf(f,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u\n",seed,s.tick,s.epoch,s.n,s.births,s.deaths,
            exchanges,returns,recalled,tested,ll_hash(&field),ll_tide_hash(&field),ll_social_hash(&field));
    assert(!fclose(f));
    printf("Sea %u reached %d returns, tested %d with retained records and a substitute\n",seed,returns,tested);
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2);
    if(!strcmp(argv[1],"train"))lab_task(65001,64);
    else if(!strcmp(argv[1],"confirm"))lab_task(93001,256);
    else{
        uint seed=(uint)strtoul(argv[1],NULL,10);
        assert(seed>=71001&&seed<=71024);
        field_task(seed);
    }
    return 0;
}
