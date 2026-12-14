// No timers or launch hooks. The direct reader and the separately compiled
// DLL have independent simulation scratch storage and advance differently.
#include "Checkpoints.h"
#include "../Performance100/LiveTrace.h"

static Snapshot world,opening,frames,stops[4];
static LLShoreTick shore;
static void direct(unsigned seed,int rule,int tick){
    assert(ll_init_rules(&world.ctx,seed,rule)&&ll_rules(&world.ctx)==(unsigned)rule);
    ll_history_init(&world.ctx,&world.log);
    for(int i=0;i<tick;i+=137)
        ll_history_step(&world.ctx,&world.log,tick-i<137?tick-i:137);
    assert(world.log.tick==tick&&ll_valid(&world.ctx));
}
static void launch(unsigned seed,int rule,const char *mode,int warm){
    const NativeApi *api=rule==110?candidate110():prior106();
    const int quarters[]={1,4,12,40};
    const char *rates[]={"0.25","1","3","10"};
    int population[COUNT+1];
    direct(seed,rule,warm);
    start(api,&opening,seed,rule);
    api->history(&opening.ctx,&opening.log,warm);
    same(&world,&opening);
    // A single uninterrupted path and a separate 810-draw replay per speed.
    population[0]=world.ctx.state.n;
    int next=0;
    for(int i=1;i<=COUNT;i++){
        ll_history_step(&world.ctx,&world.log,1);
        population[i]=world.ctx.state.n;
        if(i==54*quarters[next])stops[next++]=world;
    }
    assert(next==4);
    for(int rate=0;rate<4;rate++){
        int lo=MAX,hi=0;
        double cursor=warm;
        frames=opening;
        for(int frame=1;frame<=810;frame++){
            cursor+=(1.f/60.f)*16.*(quarters[rate]/4.);
            int due=(int)cursor-frames.log.tick;
            if(due)api->history(&frames.ctx,&frames.log,due);
            int index=frame*quarters[rate]/15;
            assert(frames.log.tick==warm+index&&frames.ctx.state.n==population[index]);
            if(frame<=90)continue;
            if(population[index]<lo)lo=population[index];
            if(population[index]>hi)hi=population[index];
        }
        same(&frames,&stops[rate]);
        assert(api->valid(&frames.ctx)&&ll_valid(&frames.ctx));
        printf("%u,%s,%s,%d,%d,%d,%u,",seed,mode,rates[rate],frames.log.tick,lo,hi,frames.ctx.state.rng);
        hashes(&frames);
        puts("");
    }
}
static void endpoints(int smoke){
    const int rules[]={3,4,100,101,110};
    const char *modes[]={"Ordinary","Social","Working","Load","Blueprint"};
    puts("seed,mode,speed,tick,min,max,rng,world,tide,memory,rules,body,lights,blueprint,history");
    if(smoke){launch(71038,110,"Blueprint",3851);return;}
    for(int scene=0;scene<2;scene++)for(int m=0;m<5;m++)
        launch(seeds[scene],rules[m],modes[m],WARM);
}
static void row(const Live100Counts *trace,int hauls,int effects,int full){
    LLContext *c=&world.ctx;
    printf("%d,%d,%d,%u,%u,%u,%d,%d,%d,0",c->state.tick,c->state.n,c->state.serial,
        c->state.rng,trace->decisions,trace->sequence,held(c),hauls,effects);
    if(full){
        assert(ll_valid(c)&&ll_rules(c)==110&&world.log.tick==ll_tick(c));
        printf(",");
        hashes(&world);
    }else printf(",,,,,,,,");
    puts("");
}
static void live(unsigned seed,int first,int last,int readback){
    const NativeApi *api=candidate110();
    Live100Counts trace={0,0,2166136261u};
    puts("tick,pop,lives,rng,decisions,sequence,held,hauls,effects,example,world,tide,memory,rules,body,lights,blueprint,history");
    direct(seed,110,first);
    start(api,&frames,seed,110);
    api->history(&frames.ctx,&frames.log,first);
    same(&world,&frames);
    row(&trace,0,0,1);
    if(readback){
        const int points[]={115199,115200,116080};
        for(int i=0;i<3;i++){
            for(int tick=world.log.tick+1;tick<=points[i];tick++){
                ll_history_step(&world.ctx,&world.log,1);
                assert(world.log.tick==tick);
            }
            api->history(&frames.ctx,&frames.log,points[i]-frames.log.tick);
            same(&world,&frames);
            row(&trace,0,0,1);
        }
        return;
    }
    // Count decisions due before the controller runs, independently of
    // the post-decision Shipping hook. Founders can act on entry. Buds
    // admitted after movement cannot. The observed copy verifies hauls.
    LLContext *copy=&opening.ctx;
    *copy=world.ctx;
    for(int tick=first+1;tick<=last;tick++){
        const World *w=&world.ctx.state;
        int incoming=!w->n&&tick>=w->wipe;
        for(int i=0;i<w->n;i++){
            const Mote *a=w->life+i;
            if(a->think<=tick)live100_choice(&trace,tick,a->id,(unsigned)a->neural[0]+1u);
        }
        api->history(&world.ctx,&world.log,1);
        assert(w->tick==tick&&world.log.tick==tick);
        if(incoming)for(int i=0;i<w->n;i++){
            const Mote *a=w->life+i;
            if(!a->parent&&a->neural[0]){
                assert(a->neural[0]==1);
                live100_choice(&trace,tick,a->id,1);
            }
        }
        assert(ll_shore_step(copy,&shore)&&shore.scope.complete&&shore.scope.tick==tick);
        assert(copy->state.n==w->n&&copy->state.rng==w->rng&&copy->state.serial==w->serial);
        if(!(tick%160)||tick==last)assert(!memcmp(copy,&world.ctx,sizeof *copy));
        row(&trace,shore.hauls,shore.effects,tick==last);
    }
    ll_history_step(&frames.ctx,&frames.log,last-first);
    same(&frames,&world);
}
int main(int argc,char **argv){
    if(argc==2&&!strcmp(argv[1],"endpoints"))endpoints(0);
    else if(argc==2&&!strcmp(argv[1],"smoke"))endpoints(1);
    else if(argc==2&&!strcmp(argv[1],"trace"))live(71038,3851,3900,0);
    else if(argc==5&&!strcmp(argv[2],"110")&&!strcmp(argv[3],"9600")){
        char *end=NULL;
        long last=strtol(argv[4],&end,10);
        if(*end||last<=WARM||last>116080)return 2;
        if(!strcmp(argv[1],"709")&&last==116080)live(709,WARM,116080,1);
        else if(!strcmp(argv[1],"91638")||!strcmp(argv[1],"91932"))
            live((unsigned)atoi(argv[1]),WARM,(int)last,0);
        else return 2;
    }else return 2;
    return ferror(stdout)!=0;
}
