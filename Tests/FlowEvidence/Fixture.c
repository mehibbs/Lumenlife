#include <assert.h>
#include <stdio.h>
#include "LumenCore.c"
#include "Stock.h"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext test;
static LLShoreTick feeding;
static LLFlowTick drift;
int main(void){
    reset_audit();
    assert(ll_init_rules(&test,709,LL_RULE_FLOW_CURRENT));
    assert(audit.offered==58&&audit.arrived==58);
    // Artificial shallow bed, one single at the mouth and a distant pearl.
    s.tick=5000;s.firstLand=3600;s.n=1;s.deaths=29;
    s.life[0].x=900;s.life[0].y=600;s.life[0].energy=122;
    s.life[0].birth=4000;s.life[0].ageLimit=10000;s.life[0].think=5006;
    for(int i=0;i<96;i++)s.fertility[i]=.001f;
    for(int j=0;j<GH;j++)for(int i=0;i<GW;i++)
        topo[j*GW+i]=(byte)limit(coast()-12+(i-90)*4,0,255);
    memset(s.lights,0,sizeof s.lights);
    reset_audit();
    spawnLight(1,900,600);spawnLight(2,700,520);
    assert(audit.offered==2&&audit.arrived==2);
    Arrival single=audit.arrivals[0],pearl=audit.arrivals[1];
    TickAudit copy=audit;
    assert(same_supply(&audit,&copy));
    copy.arrivals[1].x+=.25f;
    assert(!same_supply(&audit,&copy));
    Stock stock;
    open_stock(&stock);
    reset_audit();
    assert(ll_flow_step(&test,&drift,&feeding)&&drift.scope.complete&&feeding.scope.complete);
    close_stock(&stock,&drift,&feeding);
    assert(stock.clipped==1&&stock.singles==1&&stock.remainingPearls==1&&stock.remaining==0);
    assert(audit.tick==5001&&!audit.arrived&&drift.count==1&&drift.singles==1);
    const LLFlowPath *p=drift.move;
    const LLShoreMeal *meal=feeding.meal;
    assert(p->light.slot==single.slot&&p->light.generation==single.generation&&p->light.born==single.birth);
    assert(p->x0==single.x&&p->y0==single.y&&p->y1!=p->y0);
    assert(p->x1==p->freeX&&p->y1==p->freeY&&!p->reed.slot);
    assert(feeding.meals==1&&meal->light.slot==single.slot&&meal->x==p->x1&&meal->y==p->y1);
    assert(audit.charged==1&&audit.charges[0].type==1);
    assert(audit.charges[0].x==meal->x&&audit.charges[0].y==meal->y);
    assert(audit.charges[0].debit>0&&audit.charges[0].debit<.12&&meal->absorbed<1);
    assert(!s.lights[single.slot-1].type&&s.lights[pearl.slot-1].type==2&&
           s.lights[pearl.slot-1].x==pearl.x&&s.lights[pearl.slot-1].y==pearl.y);
    printf("PASS drift before feeding, own identity, cap, clipped debit %.8g and unchanged pearl\n",audit.charges[0].debit);
    for(int i=0;i<FOOD;i++)s.lights[i].type=1;
    reset_audit();spawnLight(1,100,200);
    assert(audit.offered==1&&!audit.arrived);
    puts("PASS failed arrival and equal counts at different locations");
    return 0;
}
