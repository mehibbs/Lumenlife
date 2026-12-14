#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"

_Static_assert(sizeof(LLContext)==2833280&&sizeof(World)==2607084,"Existing checkpoint layout");
_Static_assert(sizeof(LLShoreTick)==50228&&LL_SHORE_ABI==102001,"Independent shore record");
enum { PEAK=8192 };
static LLContext live,plain,copy;
static LLFlowTick flow;
static LLShoreTick shore;

// A quiet synthetic moment with a known contour current and no new supply.
static void arrange(uint rules){
    assert(ll_init_rules(&live,709,rules));
    s.tick=PEAK-1;s.firstLand=3300;
    s.n=0;s.deaths=s.serial;s.wipe=PEAK+48;
    memset(s.life,0,sizeof s.life);
    memset(s.lights,0,sizeof s.lights);
    memset(live.shore.pair,0,sizeof live.shore.pair);
    memset(live.shore.generation,0,sizeof live.shore.generation);
    for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)
        topo[x+y*GW]=(byte)limit(coast()-12+10*(y-60),0,255);
}
static void single(int number,float x){
    s.lights[number-1]=(Light){x,600,1,s.tick};
    live.shore.generation[number-1]++;
}
static void current(void){
    arrange(LL_RULE_FLOW_CURRENT);
    single(1,119.95f);single(2,200);single(3,400);
    s.lights[1].type=2;
    s.lights[2].birth=PEAK-87*HZ;
    assert(ll_valid(&live));
    plain=copy=live;
    plain.shore.rules=LL_RULE_WORKING_SHORE_V1;
    assert(ll_flow_step(&live,&flow,&shore)&&flow.scope.complete&&shore.scope.complete);
    assert(flow.scope.tick==PEAK&&flow.scope.version==LL_FLOW_ABI&&flow.scope.rules==LL_RULE_FLOW_CURRENT);
    assert(shore.scope.tick==PEAK&&shore.scope.version==LL_SHORE_ABI&&shore.scope.rules==flow.scope.rules);
    assert(flow.singles==1&&flow.shallow==1&&flow.count==1&&!flow.contacts&&!flow.masked);
    const LLFlowPath *m=flow.move;
    assert(m->light.slot==1&&m->light.born==PEAK-1&&m->light.generation==1);
    assert(m->expires==PEAK+86*HZ&&m->x0==119.95f&&m->y0==600);
    assert(m->x1==m->x0+3.f/16&&m->y1==600&&m->freeX==m->x1&&m->freeY==m->y1);
    assert(!m->reed.slot&&s.lights[0].x==m->x1&&!s.lights[2].type);
    assert(lightHead[grid(119,600)]==-1&&lightHead[grid(120,600)]==1&&lightNext[1]==0);
    ll_step(&copy,1);
    assert(!memcmp(&copy,&live,sizeof live));
    ll_step(&plain,1);
    copy.shore.rules=plain.shore.rules;
    copy.state.lights[0].x=m->x0;
    assert(!memcmp(&copy,&plain,sizeof copy));
    assert(!ll_flow_step(&plain,&flow,&shore)&&!flow.scope.complete&&!flow.count&&!shore.scope.complete);
    assert(!ll_flow_masked_step(&live,NULL,&flow,NULL)&&ll_tick(&live)==PEAK);
    assert(!ll_flow_step(&live,NULL,&shore)&&ll_tick(&live)==PEAK);
    puts("PASS expiry, pearl, new grid cell, full byte conservation after XY restore, unobserved repeat");
}
static void pilot(void){
    assert(ll_init_rules(&live,709,LL_RULE_FLOW_CURRENT));
    LLShoreBody body;
    assert(ll_shore_body(&live,1,&body)&&body.grip.boundPair==1&&!body.birth.hasBias&&!body.poseValid);
    plain=copy=live;
    int singles=0,shallow=0,steps=0;
    for(int tick=1;tick<=4100;tick++){
        assert(ll_flow_step(&live,&flow,NULL)&&flow.scope.complete&&flow.scope.tick==tick);
        singles+=flow.singles;shallow+=flow.shallow;steps+=flow.count;
        assert(!flow.visits&&!flow.pairs&&!flow.contacts);
        if(tick%160==0)assert(ll_valid(&live));
    }
    ll_step(&plain,4100);
    LLHistory h;
    ll_history_init(&copy,&h);
    ll_history_step(&copy,&h,4100);
    assert(ll_valid(&live)&&!memcmp(&live,&plain,sizeof live)&&!memcmp(&live,&copy,sizeof live));
    assert(steps&&steps<=shallow&&shallow<=singles);
    LLShoreHashes extra;
    assert(ll_shore_hashes(&live,&extra));
    printf("PASS current 709 tick 4100 singles %d shallow %d paths %d world %u tide %u rng %u rules %u body %u lights %u\n",
        singles,shallow,steps,ll_hash(&live),ll_tide_hash(&live),live.state.rng,extra.rules,extra.body,extra.lights);
}
int main(void){
    current();
    pilot();
    printf("Context %u unchanged, caller flow %zu, scratch batch %zu bytes\n",
           ll_size(),sizeof(LLFlowTick),sizeof(LLFlowBatch));
    return 0;
}
