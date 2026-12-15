// Isolate the last push of a single light, retaining all earlier motion.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext live,off;
static LLShoreTick frame;
static int target(LLShoreLight k){return k.slot==159&&k.born==4877&&k.generation==4;}
static void consume(LLContext *ctx,int expected,float x,float y){
    assert(ll_shore_step(ctx,&frame)&&frame.scope.complete&&frame.scope.tick==6244);
    for(int i=0;i<frame.effects;i++)assert(!target(frame.effect[i].light));
    int meals=0;
    for(int i=0;i<frame.meals;i++){
        const LLShoreMeal *m=frame.meal+i;
        if(!target(m->light))continue;
        assert(m->eater==expected&&m->absorbed>0&&m->x==x&&m->y==y);
        meals++;
        printf("tick %d eater %d intake %.9g XY %.9g %.9g\n",s.tick,m->eater,m->absorbed,m->x,m->y);
    }
    assert(meals==1&&!s.lights[158].type&&ll_valid(ctx));
}
int main(void){
    assert(ll_init_rules(&live,71002,LL_RULE_WORKING_SHORE_V1));
    int count=0;
    LLShoreEffect last={0};
    for(int t=1;t<=6243;t++){
        assert(ll_shore_step(&live,&frame)&&frame.scope.complete&&frame.scope.tick==t&&frame.scope.epoch==1);
        for(int i=0;i<frame.effects;i++){
            const LLShoreEffect *e=frame.effect+i;
            if(!target(e->light))continue;
            assert(e->holder==61&&e->reed.slot==93&&e->reed.born==4007&&s.materials.pieces[92].grabTick==6064);
            assert(t==6239+count&&e->contenders==1&&!frame.unresolved);
            last=*e;count++;
        }
        if(t==6242||t==6243)printf("tick %d world %u tide %u\n",t,ll_hash(&live),ll_tide_hash(&live));
    }
    assert(count==5&&target(last.light));
    printf("PASS fifth push, %d contender, %.9g %.9g -> %.9g %.9g\n",
        last.contenders,last.fromX,last.fromY,last.toX,last.toY);
    off=live;
    assert(ll_shore_undo(&off,&last,6243));
    assert(off.state.lights[158].x==last.fromX&&off.state.lights[158].y==last.fromY);
    off.state.lights[158].x=last.toX;off.state.lights[158].y=last.toY;
    assert(!memcmp(&off,&live,sizeof live)&&ll_shore_undo(&off,&last,6243));
    consume(&live,56,last.toX,last.toY);
    consume(&off,61,last.fromX,last.fromY);
    puts("PASS same light consumed without another push on either path");
    return 0;
}
