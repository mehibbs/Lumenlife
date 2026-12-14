// Follow named lights in the uninstrumented game. The observer has no
// access to internal world state. It neither masks nor changes a path.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include "../../Source/ThirdParty/Lumen/LumeFlow.h"
#ifdef NDEBUG
#error Assertions required
#endif
typedef struct {
    int epoch,tick;
    LLShoreLight key;
    LLShoreReed reed;
    int revision,grab,trap;
    float x,y,freeX,freeY,actualX,actualY;
    unsigned prior,priorTide,hash,tide;
    int lastStall,drift,push,grasp,meal,eater,expired,end;
    float energy;
} Target;
static Target sample[128];
static LLFlowTick flow;
static LLShoreTick shore;

static int matches(const Target *v,LLShoreLight l){
    return l.slot==v->key.slot&&l.born==v->key.born&&l.generation==v->key.generation;
}
static int alive(const void *sea,const Target *v){
    LLShoreLight l;float x,y;
    return ll_shore_light(sea,v->key.slot,&l,&x,&y)&&matches(v,l);
}
static void read_event(void *sea,Target *v,int t){
    const int due=(v->key.born/16+87)*16;
    assert(flow.scope.epoch==v->epoch&&t<=due);
    const LLFlowPath *path=NULL;
    for(int i=0;i<flow.count;i++)if(matches(v,flow.move[i].light))path=flow.move+i;
    int same=path&&path->reed.slot==v->reed.slot&&path->reed.born==v->reed.born&&
        path->revision==v->revision&&path->grabTick==v->grab;
    int moved=path&&(path->x0!=path->x1||path->y0!=path->y1);
    if(t<=v->tick){
        if(v->trap)assert(same&&!moved);
        if(t<v->tick)return;
        assert(same&&path->expires==due&&path->x0==v->x&&path->y0==v->y);
        assert(path->freeX==v->freeX&&path->freeY==v->freeY&&path->x1==v->actualX&&path->y1==v->actualY);
        v->hash=ll_hash(sea);v->tide=ll_tide_hash(sea);
    }
    if(v->trap&&same&&!moved&&(t==v->tick||v->lastStall==t-1))v->lastStall=t;
    if(moved&&!v->drift)v->drift=t;
    for(int j=0;j<shore.meals;j++)if(matches(v,shore.meal[j].light)){
        assert(!v->meal&&t<due);
        v->meal=t;v->eater=shore.meal[j].eater;v->energy=shore.meal[j].absorbed;
    }
    if(t==due)v->expired=t;
    assert(alive(sea,v)==(!v->meal&&!v->expired));
    if(!v->meal&&!v->expired){
        for(int j=0;j<shore.effects;j++)if(!v->push&&matches(v,shore.effect[j].light))v->push=t;
        for(int j=0;j<shore.hauls;j++){
            LLShoreReed q=shore.haul[j].reed;
            if(!v->grasp&&q.slot==v->reed.slot&&q.born==v->reed.born)v->grasp=t;
        }
    }
    if(v->meal||v->expired||t==28800||(!v->trap&&t==v->tick+95))v->end=t;
}
int main(int argc,char **argv){
    assert(argc==3);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10),rules=(unsigned)strtoul(argv[2],NULL,10);
    assert((seed==709||(seed>=71001&&seed<=71048))&&(rules==103||rules==10302));
    int n=0;
    for(;;){
        assert(n<128);
        Target *v=sample+n;
        int fields=scanf_s("%d%d%d%d%u%d%d%d%d%d%f%f%f%f%f%f",&v->epoch,&v->tick,
            &v->key.slot,&v->key.born,&v->key.generation,&v->reed.slot,&v->reed.born,&v->revision,&v->grab,
            &v->trap,&v->x,&v->y,&v->freeX,&v->freeY,&v->actualX,&v->actualY);
        if(fields==EOF)break;
        assert(fields==16&&v->tick>v->key.born&&v->tick<=28800);
        n++;
    }
    void *sea=malloc(ll_size());
    assert(n&&sea&&ll_init_rules(sea,seed,rules));
    for(int t=1;t<=28800;t++){
        for(int j=0;j<n;j++)if(sample[j].tick==t){
            assert(alive(sea,sample+j));
            sample[j].prior=ll_hash(sea);sample[j].priorTide=ll_tide_hash(sea);
        }
        assert(ll_flow_step(sea,&flow,&shore)&&flow.scope.complete&&shore.scope.complete);
        assert(flow.scope.tick==t&&shore.scope.tick==t&&flow.scope.rules==rules&&flow.scope.seed==seed);
        if(t==1920||t==9600||t==11520||t==28800)
            printf("check,%d,%u,%u\n",t,ll_hash(sea),ll_tide_hash(sea));
        int done=0;
        for(int j=0;j<n;j++){
            Target *v=sample+j;
            if(!v->end&&t>=v->tick-(v->trap?15:0))read_event(sea,v,t);
            done+=!!v->end;
        }
        if(done==n)break;
    }
    assert(ll_valid(sea));
    for(int i=0;i<n;i++){
        const Target *v=sample+i;
        assert(v->end);
        printf("event,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%.9g,%d,%d\n",i,v->prior,v->priorTide,
            v->hash,v->tide,v->lastStall,v->drift,v->push,v->grasp,v->meal,v->eater,v->energy,v->expired,v->end);
    }
    free(sea);
    return ferror(stdout)!=0;
}
