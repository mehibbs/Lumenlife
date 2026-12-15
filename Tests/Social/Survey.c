// Ordinary play throughout. Only the initializer differs between arms.
// Read complete ticks and retain serial identity through deaths and reseeding.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#ifdef NDEBUG
#error Assertions are required
#endif
#ifndef NATIVE_TIMING
#define LL_LAB 1
#endif
#include "../../LumenCore/LumenCore.c"

static LLContext sea;
static LLHistory observer;
static void begin(unsigned seed,int social){
    if(social)ll_init_social(&sea,seed);
    else ll_init_wild(&sea,seed);
    assert(ll_is_social(&sea)==social);
    ll_history_init(&sea,&observer);
}
#ifndef NATIVE_TIMING
enum { MINUTE=60*HZ, DURATION=30*MINUTE };
typedef struct {
    int start, parent, root, epoch, end, turn, paid, followed, pursued;
    double stolen;
} Life;
static Life lives[MAX_IDS];
static int changes[DURATION+1][2];
static void admitted(void){
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        Life *p=lives+a->id;
        if(p->root)continue;
        p->start=s.tick;p->epoch=s.epoch;p->parent=a->parent;
        p->root=a->parent?lives[a->parent].root:a->id;
        assert(p->root>0&&lives[p->root].epoch==s.epoch);
    }
}
// Historical Long Watch main screen. Only completed eligible lives, never
// incorporating a death beyond this checkpoint. Occupancy includes empty time.
static int occupancy(int tick){
    memset(changes,0,sizeof changes);
    for(int id=1;id<=s.serial;id++){
        Life p=lives[id];
        double total=p.stolen+lab.byId[id];
        if(p.end-p.start<MINUTE||total<30)continue;
        int pattern=p.paid>=2&&p.stolen>=.5*total?0:
            p.pursued>=2&&!p.followed&&p.stolen<=.1*total?1:-1;
        if(pattern<0)continue;
        changes[p.start+MINUTE][pattern]++;changes[p.end][pattern]--;
    }
    int left=0,right=0,overlap=0;
    for(int t=1;t<=tick;t++){
        left+=changes[t][0];right+=changes[t][1];
        overlap+=left>=3&&right>=3;
    }
    assert(!left&&!right);
    return overlap;
}
// The forecast study appends its own fields to this exact counter pass.
/* TEST:survey-declarations */
#ifdef LL_FORECAST_STUDY
#define SURVEY_ROW(...) fprintf(worlds,__VA_ARGS__)
#define SURVEY_EOL ""
#else
#define SURVEY_ROW printf
#define SURVEY_EOL "\n"
#endif
static void survey(unsigned seed,int social){
    configure("active"); // normal learner, with the existing lab counters
    /* TEST:survey-before-init */
    begin(seed,social);
    memset(lives,0,sizeof lives);admitted();
    int exposure=0,empty=0,firstEmpty=0,turns=0,quiet=0,longest=0;
    int drains=0,pursuits=0,paid=0,final=0,gifts=0,pearls=0;
    int inspected=0,visible=0,remembered=0,drive=0,cues[LL_SOCIAL_INPUTS]={0};
    double pursuitEnergy=0,magnitude=0;
    for(int t=1;t<=DURATION;t++){
        int prior=s.serial,head=sea.tide.head;
        /* TEST:survey-before-exposure */
        exposure+=s.n; // match the start-of-tick convention of Tests/Hunt.c
        assert(prior+MAX<MAX_IDS);
        ll_history_step(&sea,&observer,1);
        assert(observer.tick==t&&observer.count==s.n&&s.serial-s.deaths==s.n);
        if(prior!=s.serial)admitted();
        /* TEST:survey-after-admissions */
        if(!s.n){empty++;if(!firstEmpty)firstEmpty=t;}
        quiet=head==sea.tide.head?quiet+1:0;
        if(quiet>longest)longest=quiet;
        for(int i=head;i!=sea.tide.head;i=(i+1)%LL_BEATS){
            LLBeat event=sea.tide.beats[i];
            Life *a=lives+event.a,*b=lives+event.b;
            assert(event.tick==t&&a->epoch==s.epoch);
            gifts+=event.kind==LL_GIVE;pearls+=event.kind==LL_SHARE;
            if(event.kind==LL_TAKE||event.kind==LL_PURSUIT){
                assert(b->epoch==a->epoch);
                drains++;a->stolen+=event.value;
                if(event.kind==LL_PURSUIT){
                    a->followed++;b->pursued++;pursuits++;
                    a->paid+=event.value>0;paid+=event.value>0;
                    pursuitEnergy+=event.value;
                }
            }else if(event.kind==LL_LOSS){
                assert(!a->end);a->end=t;final+=event.b!=0;
            }
        }
        for(int i=0;i<s.n;i++){
            Mote *a=s.life+i;
            Life *p=lives+a->id;
            assert(observer.people[i].id==a->id&&observer.people[i].root==p->root&&!p->end);
            // Same sustained turn measure as Tests/Field.c.
            if(a->motor[0]>.7f)p->turn=(p->turn>0?p->turn:0)+1;
            else if(a->motor[0]<-.7f)p->turn=(p->turn<0?p->turn:0)-1;
            else p->turn=0;
            turns+=abs(p->turn)>=6*HZ;
            if(!a->neural[0]||a->think!=t+6)continue;
            inspected++;
            visible+=a->input[0][8]>0;
            if(social){
                assert(sea.social.bodies[i].decision==t);
                const float *sensed=sea.social.bodies[i].input;
                const float *learned=sea.social.bodies[i].drive;
                double strength=0,signal=0;
                for(int j=0;j<LL_SOCIAL_INPUTS;j++){
                    signal+=fabs(sensed[j]);cues[j]+=sensed[j]>0;
                }
                for(int j=0;j<MOT;j++)strength+=fabs(learned[j]);
                assert(!strength||signal);
                remembered+=signal>0;drive+=strength>0;magnitude+=strength;
            }
        }
        if(t!=2*MINUTE&&t!=10*MINUTE&&t!=12*MINUTE&&t!=DURATION)continue;
        assert(ll_valid(&sea)&&drains==s.raids&&gifts==s.gifts&&pearls==s.joins);
        int original=0,lines=0,families[31]={0},eligible=0,survived=0,deaths=0;
        for(int id=1;id<=s.serial;id++){
            Life p=lives[id];
            assert(p.root>0);
            deaths+=p.end!=0;
            if(!p.end&&p.root<=30){original++;families[p.root]++;}
            if(p.parent&&p.start+MINUTE<=t){
                eligible++;survived+=!p.end||p.end>p.start+MINUTE;
            }
        }
        assert(deaths==s.deaths&&survived<=eligible);
        double squares=0;
        for(int j=1;j<=30;j++){lines+=families[j]>0;squares+=families[j]*families[j];}
        const LLMaterials *m=&s.materials;
        unsigned extra=ll_social_hash(&sea);
        SURVEY_ROW("%u,%d,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%d,%d,",
            seed,social,t,ll_hash(&sea),ll_tide_hash(&sea),extra,s.epoch,s.n,s.record,
            s.births,s.deaths,exposure,firstEmpty,empty,longest,lines,squares?original*original/squares:0,eligible,survived);
        SURVEY_ROW("%.9f,%.9f,%d,%.9f,%d,%d,%.9f,%.9f,%d,%d,%.9f,%d,%d,%d,%d,",
            lab.solo+lab.paired,lab.paired,gifts,lab.given,pearls,drains,lab.taken,lab.drain,
            pursuits,paid,pursuitEnergy,final,occupancy(t),turns,s.lessons);
        SURVEY_ROW("%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9f" SURVEY_EOL,
            m->firstSite,m->uses,m->shared,m->returns,m->saved,lab.decisions,
            inspected,visible,remembered,drive,cues[LL_FAMILIAR],cues[LL_RECEIVED],
            cues[LL_LOST],cues[LL_TOGETHER],magnitude);
        /* TEST:survey-extra-fields */
    }
}
#undef SURVEY_ROW
#undef SURVEY_EOL
static const char surveyColumns[] =
    "seed,social,tick,hash,tideHash,socialHash,epoch,population,generation,births,deaths,bodyTicks,firstEmpty,emptyTicks,longestQuietTicks,lines,effective,eligible60,survived60,"
    "food,pearlEnergy,gifts,giftEnergy,pearls,drains,removed,absorbed,pursuits,paid,pursuitEnergy,finalDrains,overlapTicks,turnTicks,lessons,"
    "firstSite,uses,shared,returns,saved,decisions,observed,visible,remembered,drive,familiar,received,lost,together,motorL1";
#ifdef LL_FORECAST_STUDY
static void header(void){
    fprintf(worlds,"%s," EXTRA_FIELDS "\n",surveyColumns);
}
#else
int main(int argc,char **argv){
    assert(argc==3);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    int social=atoi(argv[2]);
    assert(seed>0&&(social==0||social==1));
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    puts(surveyColumns);
    survey(seed,social);
    return 0;
}
#endif
#else
// The production integrator and observer, without lab counters. Check the
// instrumented trajectory first. Time the two live camera seeds and three
// occupancy checks, alternating which arm runs first on each pass.
static LLContext initial[2];
static LLHistory notes[2];
static LARGE_INTEGER frequency;
static double timestamp(void){
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return 1e6*now.QuadPart/frequency.QuadPart;
}
static int compare_time(const void *a,const void *b){
    return (*(const double*)a>*(const double*)b)-(*(const double*)a<*(const double*)b);
}
int main(int argc,char **argv){
    if(argc==3){
        SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
        unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
        int social=atoi(argv[2]);begin(seed,social);
        const int ticks[]={1920,9600,11520,28800};
        for(int i=0;i<4;i++){
            ll_history_step(&sea,&observer,ticks[i]-s.tick);
            assert(ll_valid(&sea));
            printf("%d,%u,%u,%u\n",s.tick,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
        }
        return 0;
    }
    assert(argc==1&&QueryPerformanceFrequency(&frequency));
    puts("seed,social,pass,first,start,tick,min,max,bodyTicks,meanUs,p50Us,p95Us,usPerLumeTick,ticksPerSecond,bytes,hash,tideHash,socialHash");
    const unsigned seeds[]={70037,70057,71003,71008,71046};
    enum { STEPS=2*60*HZ };
    for(int k=0;k<sizeof seeds/sizeof *seeds;k++){
        unsigned seed=seeds[k];
        for(int arm=0;arm<2;arm++){
            begin(seed,arm);ll_history_step(&sea,&observer,9600);
            initial[arm]=sea;notes[arm]=observer;
        }
        for(int round=-1;round<8;round++)for(int order=0;order<2;order++){
            int arm=order^(round&1),lo=MAX,hi=0,exposure=0;
            sea=initial[arm];observer=notes[arm];
            double samples[STEPS],total=0;
            for(int j=0;j<STEPS;j++){
                int n=sea.state.n;
                exposure+=n;if(n<lo)lo=n;if(n>hi)hi=n;
                double start=timestamp();
                ll_history_step(&sea,&observer,1);
                samples[j]=timestamp()-start;total+=samples[j];
            }
            assert(s.tick==11520&&ll_valid(&sea)&&total>0&&exposure>0);
            if(round<0)continue;
            qsort(samples,STEPS,sizeof(double),compare_time);
            printf("%u,%d,%d,%d,9600,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.3f,%zu,%u,%u,%u\n",
                seed,arm,round+1,!order,s.tick,lo,hi,exposure,total/STEPS,samples[STEPS/2-1],
                samples[STEPS*95/100-1],total/exposure,1e6*STEPS/total,sizeof sea,
                ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
        }
    }
    return 0;
}
#endif
