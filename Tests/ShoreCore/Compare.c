// Separate a one-tick geometric comparison from two freely diverging
// outcomes. Nothing in this reader is an input to a Lume or the solver.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"

static LLContext live,branch;
static LLShoreTick pass,next;
typedef struct {
    int eater,meal,expired,interrupted,holderSeen;
    float absorbed,original,moved,radius;
} Outcome;
static int same(LLShoreLight a,LLShoreLight b){
    return a.slot==b.slot&&a.born==b.born&&a.generation==b.generation;
}
static Outcome follow(const LLShoreEffect *e,int suppress){
    Outcome o={0};
    branch=live;
    int i=e->light.slot-1;
    assert(i>=0&&i<FOOD);
    Light *p=branch.state.lights+i;
    assert(p->type==1&&p->birth==e->light.born&&branch.shore.generation[i]==e->light.generation);
    assert(p->x==e->toX&&p->y==e->toY);
    // The only writes of the resolver are XY. Neither death nor birth reads
    // a light in this ruleset. Undo just the selected write, retaining all
    // other displacements, draws, grip costs and the original expiry.
    if(suppress)assert(ll_shore_undo(&branch,e,pass.scope.tick));
    for(int dt=1;dt<=LL_SHORE_OUTCOME_TICKS;dt++){
        assert(ll_shore_step(&branch,&next)&&next.scope.complete);
        int tick=next.scope.tick;
        assert(tick==pass.scope.tick+dt);
        if(next.scope.epoch!=pass.scope.epoch){o.interrupted=tick;break;}
        // Use the same post-separation mouth for both positions. Use strict
        // squared distance just as the food loop does. A prior eater can
        // prevent intake even when the geometry alone would permit it.
        if(dt==1&&tick<(e->light.born/HZ+87)*HZ){
            for(int k=0;k<next.mouths;k++){
                const LLShoreMouth *a=next.mouth+k;
                if(a->id!=e->holder)continue;
                o.holderSeen=1;
                o.radius=sq(a->radius);
                o.original=d2(a->x,a->y,e->fromX,e->fromY);
                o.moved=d2(a->x,a->y,e->toX,e->toY);
            }
        }
        for(int k=0;k<next.meals;k++){
            const LLShoreMeal *m=next.meal+k;
            if(!same(m->light,e->light))continue;
            o.eater=m->eater;o.meal=tick;o.absorbed=m->absorbed;
            return o;
        }
        if(!p->type||branch.shore.generation[i]!=e->light.generation){
            if(tick==(e->light.born/HZ+87)*HZ)o.expired=tick;
            else if(!o.interrupted)o.interrupted=tick;
            break;
        }
        for(int k=0;k<next.effects;k++)if(same(next.effect[k].light,e->light)&&!o.interrupted)
            o.interrupted=tick;
    }
    return o;
}

int main(int argc,char **argv){
    unsigned seed=argc>1?(unsigned)strtoul(argv[1],NULL,10):709;
    assert(seed&&ll_init_rules(&live,seed,LL_RULE_WORKING_SHORE_V1));
    puts("seed,tick,holder,reed,born,light,birth,generation,contenders,x0,y0,x1,y1,seen,old2,new2,radius2,gained,lost,eater,meal,food,expiry,again,offEater,offMeal,offFood,offExpiry,offAgain");
    int moves=0,gains=0,losses=0,blocked=0,unresolved=0;
    for(int t=1;t<=28800;t++){
        assert(ll_shore_step(&live,&pass)&&pass.scope.tick==t&&pass.scope.complete);
        blocked+=pass.blocked;unresolved+=pass.unresolved;
        for(int j=0;j<pass.effects;j++){
            const LLShoreEffect *e=pass.effect+j;
            Outcome off=follow(e,1),on=follow(e,0);
            int gain=off.holderSeen&&off.original>=off.radius&&off.moved<off.radius;
            int loss=off.holderSeen&&off.original<off.radius&&off.moved>=off.radius;
            moves++;gains+=gain;losses+=loss;
            printf("%u,%d,%d,%d,%d,%d,%d,%u,%d,%.9g,%.9g,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%d,%d,"
                   "%d,%d,%.9g,%d,%d,%d,%d,%.9g,%d,%d\n",
                   seed,t,e->holder,e->reed.slot,e->reed.born,e->light.slot,e->light.born,
                   e->light.generation,e->contenders,e->fromX,e->fromY,e->toX,e->toY,
                   off.holderSeen,off.original,off.moved,off.radius,gain,loss,
                   on.eater,on.meal,on.absorbed,on.expired,on.interrupted,
                   off.eater,off.meal,off.absorbed,off.expired,off.interrupted);
        }
    }
    assert(ll_valid(&live)&&ll_init_rules(&branch,seed,LL_RULE_WORKING_SHORE_V1));
    ll_step(&branch,28800);
    assert(!memcmp(&live,&branch,sizeof live));
    fprintf(stderr,"PASS %u moves %d gains %d losses %d blocked %d unresolved %d world %u tide %u\n",
            seed,moves,gains,losses,blocked,unresolved,ll_hash(&live),ll_tide_hash(&live));
    return ferror(stdout)!=0;
}
