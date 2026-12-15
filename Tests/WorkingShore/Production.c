// Tick both unmodified rules side by side. Only the one-tick mouth check
// uses a copy. Never replace the trajectory with the result of that probe.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error The field comparison requires assertions
#endif

static LLContext wild,shore,probe;
static LLShoreTick report,mouths;
static unsigned moved[FOOD];
static struct {
    int split,draw,moves,lights,contested,blocked,unresolved;
    int gain,loss,both,neither,expired,absent,newEra,footprints;
    double distance;
} field;

static int footprint(float x,float y){
    int i=(int)limit(x*(HAB_COLS/(float)W)-.5f,0,HAB_COLS-2);
    int j=(int)limit(y*(HAB_ROWS/(float)H)-.5f,0,HAB_ROWS-2);
    return i+j*HAB_COLS;
}
static void reach(const LLShoreEffect *e){
    const int tick=report.scope.tick;
    if(tick+1>=(e->light.born/16+87)*16){field.expired++;return;}
    probe=shore;
    Light *q=probe.state.lights+e->light.slot-1;
    q->x=e->fromX;q->y=e->fromY;
    assert(ll_shore_step(&probe,&mouths)&&mouths.scope.complete&&mouths.scope.tick==tick+1);
    if(mouths.scope.epoch!=report.scope.epoch){field.newEra++;return;}
    for(int k=0;k<mouths.mouths;k++){
        const LLShoreMouth *a=mouths.mouth+k;
        if(a->id!=e->holder)continue;
        int old=d2(a->x,a->y,e->fromX,e->fromY)<sq(a->radius);
        int now=d2(a->x,a->y,e->toX,e->toY)<sq(a->radius);
        if(old&&now)field.both++;
        else if(old)field.loss++;
        else if(now)field.gain++;
        else field.neither++;
        return;
    }
    field.absent++;
}
static void physical(void){
    int last=0;
    field.blocked+=report.blocked;field.unresolved+=report.unresolved;
    for(int j=0;j<report.effects;j++){
        const LLShoreEffect *e=report.effect+j;
        int i=e->light.slot-1;
        assert(e->light.slot>last&&i<FOOD&&e->light.generation&&e->contenders>0);
        const Light *p=shore.state.lights+i;
        assert(p->type==1&&p->birth==e->light.born&&shore.shore.generation[i]==e->light.generation);
        assert(p->x==e->toX&&p->y==e->toY);
        const double dx=(double)e->toX-e->fromX,dy=(double)e->toY-e->fromY;
        assert(dx*dx+dy*dy>0&&dx*dx+dy*dy<=4);
        field.distance+=sqrt(dx*dx+dy*dy);
        field.footprints+=footprint(e->fromX,e->fromY)!=footprint(e->toX,e->toY);
        field.moves++;field.contested+=e->contenders>1;
        field.lights+=moved[i]!=e->light.generation;
        moved[i]=e->light.generation;
        last=i+1;
    }
}
static void common(int tick){
    // Actor slots after n are cleared by swap removal. Other than the
    // separate rule state all shared data must agree through first contact.
    const World *a=&wild.state,*b=&shore.state;
    assert(!memcmp(a,b,offsetof(World,life)+a->n*sizeof(Mote)));
    assert(!memcmp(a->events,b->events,sizeof(World)-offsetof(World,events)));
    assert(!memcmp(&wild.tide,&shore.tide,sizeof(Tide)));
    if(!report.effects){
        assert(!memcmp(a->lights,b->lights,sizeof a->lights));
        return;
    }
    field.split=tick;
    probe=shore;
    for(int i=0;i<report.effects;i++){
        const LLShoreEffect *e=report.effect+i;
        Light *p=probe.state.lights+e->light.slot-1;
        p->x=e->fromX;p->y=e->fromY;
    }
    assert(!memcmp(a,&probe.state,sizeof(World)));
}
static void emit(const LLContext *ctx,int censored){
    LLShoreHashes h;
    assert(ll_shore_hashes(ctx,&h));
    printf("%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,",ctx->seed,ll_rules(ctx),ctx->state.tick,
        ll_hash(ctx),ll_tide_hash(ctx),ll_social_hash(ctx),h.rules,h.body,h.lights,ctx->state.rng,field.split,field.draw);
    if(ctx==&wild){puts("0,0,0,0,0,0,0,0,0,0,0,0,0,0,0");return;}
    assert(field.gain+field.loss+field.both+field.neither+field.expired+field.absent+field.newEra+censored==field.moves);
    printf("%d,%d,%d,%d,%d,%.9f,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
        field.moves,field.lights,field.contested,field.blocked,field.unresolved,field.distance,field.footprints,
        field.gain,field.loss,field.both,field.neither,field.expired,field.absent,field.newEra,censored);
}
int main(int argc,char **argv){
    assert(argc==2);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    assert(ll_init_rules(&wild,seed,LL_RULE_WILD)&&ll_init_rules(&shore,seed,LL_RULE_WORKING_SHORE_V1));
    assert(!memcmp(&wild,&shore,offsetof(LLContext,shore)));
    puts("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,firstSplit,firstDraw,"
         "moves,lights,contested,blocked,unresolved,distance,footprints,gain,loss,both,neither,expired,absent,newEra,censored");
    for(int t=1;t<=28800;t++){
        ll_step(&wild,1);
        assert(ll_shore_step(&shore,&report)&&report.scope.complete&&report.scope.tick==t);
        assert(report.scope.rules==LL_RULE_WORKING_SHORE_V1&&report.scope.seed==seed);
        if(!field.split)common(t);
        if(!field.draw&&wild.state.rng!=shore.state.rng)field.draw=t;
        physical();
        if(t==1920||t==9600||t==11520||t==28800){
            assert(ll_valid(&wild)&&ll_valid(&shore));
            emit(&wild,0);emit(&shore,report.effects);
        }
        // No outcome beyond the current horizon enters a checkpoint.
        if(t<28800)for(int i=0;i<report.effects;i++)reach(report.effect+i);
    }
    return ferror(stdout)!=0;
}
