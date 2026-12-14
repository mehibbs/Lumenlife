// Test-only replay against the stock 10.0 DLL. The endpoint reader is
// compiled from the candidate export. Neither source tree is instrumented.
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#ifdef NDEBUG
#error This check needs assertions
#endif
#define main frame_endpoints_100
#include "Tests/Performance100/FramesNative.c"
#undef main
#include "../Performance100/NativeApi.h"

__declspec(dllimport) const NativeApi *native100(void);
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);
enum { LOAD_RULE=LL_RULE_WORKING_SHORE_V2, POSES=6, ROUNDS=4 };
_Static_assert(LOAD_RULE==101&&offsetof(LLContext,shore)+offsetof(ShoreState,bias)==2832256,
               "Check the released context prefix and rule number");
static const NativeApi *old;
static LLContext from[2],expected[2],work;
static LLHistory logbook;
static LLShoreTick observation;
typedef void (*Advance)(void *,int);
static void empty(void *ctx,int count){(void)ctx;(void)count;}

// Same address for both arms. Copy, warm and validate outside the clock.
// Frequency is zero in every fixture and rehearsal.
__declspec(noinline) static long long sample(Advance advance,int arm,long long frequency){
    work=from[arm];
    int live=work.state.n;
    volatile const byte *bytes=(const byte *)&work;
    for(usize i=0;i<offsetof(World,life)+live*sizeof(Mote);i+=64)(void)bytes[i];
    for(usize i=offsetof(World,lights);i<sizeof work;i+=64)(void)bytes[i];
    long long begin=0,end=0;
    if(frequency)assert(QueryPerformanceCounter(&begin));
    advance(&work,1);
    if(frequency)assert(QueryPerformanceCounter(&end));
    assert(end>=begin);
    const LLContext *target=advance==empty?&from[arm]:&expected[arm];
    assert(!memcmp(&work,target,sizeof work));
    return end-begin;
}
static int held(const LLContext *ctx){
    int n=0;
    for(int i=0;i<ctx->state.n;i++)n+=ctx->state.life[i].holding!=0;
    return n;
}
// Remove only the attachment and accumulated motion on a test copy.
// Retain grip output, eligibility and normal pickup. Record re-grasps.
static void detach(LLContext *ctx){
    for(int i=0;i<ctx->state.n;i++){
        Mote *a=ctx->state.life+i;
        if(!a->holding)continue;
        LLFrond *p=ctx->state.materials.pieces+a->holding-1;
        assert(p->owner==a->id);
        p->owner=a->holding=0;
        if(ctx->shore.rules==LOAD_RULE)ctx->shore.pair[i]=0;
        p->slipX=p->slipY=p->torque=0;
    }
}
static void match(int rule,int loaded){
    from[1]=sea;
    if(!loaded)detach(&from[1]);
    assert(held(&from[1])==(loaded?held(&sea):0)&&ll_valid(&from[1]));
    // The V2 path supplies its own real inheritance. Only the common
    // physical inputs go into the V1 control, never V2-specific state.
    if(rule==LOAD_RULE){
        memset(&from[0],0,sizeof from[0]);
        memcpy(&from[0],&from[1],offsetof(LLContext,shore));
        from[0].shore.rules=LL_RULE_WORKING_SHORE_V1;
        // V1 binds every free animal. V2 clears the key at release and
        // may bind a pair while sensing. Preserve every actual binding.
        for(int i=0;i<from[1].state.n;i++){
            byte key=from[1].shore.pair[i];
            assert(key||!from[1].state.life[i].holding);
            from[0].shore.pair[i]=key?key:SHORE_FRONT_PAIR;
        }
        memcpy(from[0].shore.generation,from[1].shore.generation,sizeof from[0].shore.generation);
        assert(ll_valid(&from[0])&&ll_rules(&from[0])==LL_RULE_WORKING_SHORE_V1);
        for(int i=0;i<sea.state.n;i++)if(sea.state.life[i].holding){
            LLShoreGrip a;
            LLShoreBody body;
            int id=sea.state.life[i].id;
            assert(ll_shore_grip(&from[0],id,&a)&&ll_shore_body(&from[1],id,&body));
            assert(body.scope.complete&&body.poseValid&&body.scope.rules==LOAD_RULE);
            LLShoreGrip b=body.grip;
            assert(a.activePair==b.activePair&&a.reed.slot==b.reed.slot&&a.reed.born==b.reed.born);
            assert(a.loadedX==b.loadedX&&a.loadedY==b.loadedY&&a.grabOffset==b.grabOffset);
            if(loaded)assert(b.activePair==sea.shore.pair[i]&&b.activePair&&body.load>0);
            else assert(!b.activePair&&!b.boundPair&&a.boundPair==SHORE_FRONT_PAIR&&
                        body.load==0&&body.propulsion==1);
        }
    }else{
        // Unchanged modes must fit the exact released context prefix.
        from[0]=from[1];
        assert(old->valid(&from[0]));
    }
    assert(!memcmp(&from[0],&from[1],offsetof(LLContext,shore)));
    assert(!memcmp(from[0].shore.generation,from[1].shore.generation,sizeof from[0].shore.generation));
}
static void pose(int rule,int loaded,long long frequency){
    match(rule,loaded);
    Advance ops[]={rule==LOAD_RULE?ll_step:old->raw,ll_step,empty};
    for(int arm=0;arm<2;arm++){
        expected[arm]=from[arm];
        ops[arm](&expected[arm],1);
        assert(ll_valid(&expected[arm])&&ll_tick(&expected[arm])==sea.state.tick+1);
    }
    if(rule!=LOAD_RULE)assert(!memcmp(&expected[0],&expected[1],sizeof work));
    const int input=held(&from[1]),afterA=held(&expected[0]),afterB=held(&expected[1]);
    const uint hashA=ll_hash(&expected[0]),hashB=ll_hash(&expected[1]);
    // Both orders are rehearsed before assigning time to either arm.
    // Two predeclared repetition counts expose changes after warm-up.
    for(int round=0;round<=(frequency?ROUNDS:0);round++){
        for(int stage=0;stage<2;stage++){
            int cycles=2<<stage,first=(round+stage+sea.state.tick)%2;
            int order[]={2,first,1-first,1-first,first,2};
            long long sum[3]={0};
            for(int repeat=0;repeat<cycles;repeat++)for(int j=0;j<6;j++){
                int op=order[j];
                sum[op]+=sample(ops[op],op==2?(j==5):op,round?frequency:0);
            }
            if(!round){assert(!sum[0]&&!sum[1]&&!sum[2]);continue;}
            printf("%u,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d,%d,%d,%d,%lld,%lld,%lld,%lld\n",
                sea.seed,rule,sea.state.tick,loaded,sea.state.n,input,afterA,afterB,sea.state.rng,
                hashA,hashB,round,cycles,first,2*cycles,frequency,sum[2],sum[0],sum[1]);
        }
    }
}
static void begin_pair(int rule,int fixture){
    uint seed=fixture?709:91638;
    assert(ll_init_rules(&sea,seed,rule)&&ll_rules(&sea)==(uint)rule);
    int tick=fixture?277:9600;
    ll_step(&sea,tick);
    if(rule!=LOAD_RULE){
        memset(&work,0,sizeof work);
        int mode=rule==LL_RULE_WILD?ORDINARY:rule==LL_RULE_SOCIAL?SOCIAL:WORKING;
        old->start(&work,&logbook,seed,mode);
        old->raw(&work,tick);
        assert(old->valid(&work)&&ll_valid(&sea)&&!memcmp(&work,&sea,sizeof work));
    }
    if(fixture)assert(ll_hash(&sea)==(rule==LL_RULE_SOCIAL?1761443520u:15181611u));
}
static void run(int rule,int fixture,long long frequency){
    begin_pair(rule,fixture);
    // First six naturally loaded ticks in the busy window. Never
    // substitute a synthetic carrier when an enabled rule has none.
    int count=0;
    while(count<(fixture?1:POSES)){
        assert(sea.state.tick<(fixture?6000:11760));
        if(held(&sea)){
            if(fixture){
                int i=0;
                while(!sea.state.life[i].holding)i++;
                printf("Untimed rule %d at %d, holder %d, piece %d, pair %d\n",rule,sea.state.tick,
                       sea.state.life[i].id,sea.state.life[i].holding,sea.shore.pair[i]);
            }
            pose(rule,0,frequency);
            pose(rule,1,frequency);
            ll_step(&sea,1);
            assert(!memcmp(&sea,&expected[1],sizeof sea));
            count++;
        }else ll_step(&sea,1);
    }
}
static int active_load(void){
    LLShoreBody body;
    assert(ll_shore_body(&sea,sea.state.life[0].id,&body));
    assert(body.scope.complete&&body.scope.version==LL_SHORE_BODY_ABI&&body.scope.rules==LOAD_RULE);
    assert(body.birth.hasBias&&!body.grip.activePair);
    return body.poseValid;
}

static void tavi(void){
    assert(ll_init_rules(&sea,71028,LL_RULE_WORKING_SHORE_V1));
    ll_history_init(&sea,&logbook);
    ll_history_step(&sea,&logbook,23834);
    work=sea;
    LLShoreLight key={172,23526,18};
    for(int tick=23835;tick<=23839;tick++){
        assert(ll_shore_step(&work,&observation)&&observation.scope.complete);
        assert(observation.scope.tick==tick&&observation.scope.rules==100);
        ll_history_step(&sea,&logbook,1);
        assert(!memcmp(&work,&sea,sizeof sea));
        int found=0;
        if(tick<23839)for(int j=0;j<observation.effects;j++){
            LLShoreEffect *e=observation.effect+j;
            if(memcmp(&key,&e->light,sizeof key))continue;
            assert(e->holder==302&&e->reed.slot==51&&e->reed.born==3895);
            if(tick==23838){
                // Suppress only the final push, not the three prior ones.
                from[0]=sea;
                assert(ll_shore_undo(&from[0],e,tick));
                for(int dt=1;dt<=LL_SHORE_OUTCOME_TICKS;dt++){
                    LLShoreLight id;float x,y;
                    ll_step(&from[0],1);
                    assert(ll_shore_light(&from[0],key.slot,&id,&x,&y)&&!memcmp(&key,&id,sizeof key));
                    assert(x==e->fromX&&y==e->fromY);
                }
            }
            found++;
        }else for(int j=0;j<observation.meals;j++){
            LLShoreMeal *m=observation.meal+j;
            if(memcmp(&key,&m->light,sizeof key))continue;
            assert(m->eater==302&&m->absorbed==16.93235588f);found++;
        }
        assert(found==1);
        if(tick==23838)assert(ll_hash(&sea)==3203702752u&&ll_tide_hash(&sea)==522732108u&&
                              sea.state.rng==794126529u);
    }
    ll_history_step(&sea,&logbook,26445-logbook.tick);
    LLShoreHashes h;
    assert(ll_valid(&sea)&&ll_shore_hashes(&sea,&h));
    assert(ll_hash(&sea)==3770455353u&&ll_tide_hash(&sea)==2713151036u&&sea.state.rng==355277628u);
    assert(!ll_social_hash(&sea)&&h.rules==89986737u&&h.body==266455021u&&h.lights==2391110166u);
    assert(shore_hash(&logbook,sizeof logbook)==139210779u);
}
int main(int argc,char **argv){
    if(argc!=3||(strcmp(argv[2],"original")&&strcmp(argv[2],"load")))return 2;
    int load=!strcmp(argv[2],"load");
    old=native100();
    assert(old->contextBytes==2832256&&old->contextBytes<=sizeof(LLContext));
    assert(old->worldBytes==sizeof(World)&&old->historyBytes==sizeof(LLHistory));
    if(load&&!ll_init_rules(&sea,709,LOAD_RULE)){
        fputs("Rule 101 unavailable. Use the original plan only.\n",stderr);return 3;
    }
    int fixture=!strcmp(argv[1],"check");
    if(load&&!active_load()){
        fputs("Rule 101 has no physical pose. Use the original plan only.\n",stderr);return 4;
    }
    if(!strcmp(argv[1],"ready"))return 0;
    if(!strcmp(argv[1],"scene")){
        tavi();
        puts("PASS rule 100 Sea 71028, four pushes, meal, held-back copy at +96 and archived tick 26445");
        return 0;
    }
    if(!strcmp(argv[1],"endpoints")){
        tavi();
        if(frame_endpoints_100())return 1;
        if(load&&(!endpoints(91932,LOAD_RULE,"Load")||!endpoints(91638,LOAD_RULE,"Load")))return 1;
        return ferror(stdout)!=0;
    }
    long long frequency=0;
    if(!fixture){
        if(strcmp(argv[1],"measure"))return 2;
        assert(QueryPerformanceFrequency(&frequency)&&frequency>0);
        puts("seed,rule,tick,loaded,pop,held,heldA,heldB,rng,worldA,worldB,round,cycles,first,calls,hz,empty,a,b");
    }
    const int rules[]={LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LOAD_RULE};
    for(int k=0;k<3+load;k++)run(rules[k],fixture,frequency);
    if(fixture)printf("PASS %d rule pairs, hot bracket without clocks, both orders, held and detached copies\n",3+load);
    return ferror(stdout)!=0;
}
