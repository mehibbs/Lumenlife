#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"

_Static_assert(offsetof(LLContext,blueprint)==2833280&&sizeof(World)==2607084,"Existing checkpoint layout");
_Static_assert(sizeof(LLShoreTick)==50228&&LL_SHORE_ABI==102001,"Independent shore record");
enum { PEAK=8192 };
static LLContext live,plain,copy;
static LLFlowTick flow;
static LLShoreTick shore;

static void legacy(void){
    // Full native prefix and LLHistory digests at tick 4100 of 709, checked
    // against the six independently compiled v10.2 contexts.
    const uint rules[]={1,2,3,4,100,101};
    const uint context[]={1177942840u,3286744340u,1564460430u,1037431546u,622230956u,1462700652u};
    const uint notes[]={1675533689u,1980500253u,1435716184u,2574498664u,1435716184u,343022016u};
    LLHistory h;
    for(int i=0;i<6;i++){
        assert(ll_init_rules(&live,709,rules[i])&&!ll_flow_step(&live,&flow,&shore)&&!ll_tick(&live));
        ll_history_init(&live,&h);
        ll_history_step(&live,&h,4100);
        static const BlueprintState disabled={0};
        assert(ll_valid(&live)&&!memcmp(&live.blueprint,&disabled,sizeof disabled));
        assert(shore_hash(&live,offsetof(LLContext,blueprint))==context[i]&&shore_hash(&h,sizeof h)==notes[i]);
    }
    puts("PASS v10.2 context and history digests, rules 1, 2, 3, 4, 100, 101");
}

// A quiet synthetic moment with a known contour current and no new supply.
static void arrange(uint rules){
    assert(ll_init_rules(&live,709,rules));
    s.tick=PEAK-1;s.firstLand=3300;
    s.n=0;s.deaths=s.serial;s.wipe=PEAK+200;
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
static void obstruction(int placed){
    single(1,600);single(2,600);
    LLFrond *p=s.materials.pieces;
    s.materials.count=1;
    p->born=PEAK-512;p->x=604.125f;p->y=600;p->angle=PI*.5f;
    p->half=20;p->width=8;p->wet=1;
    if(placed){
        p->revision=1;p->maker=5;p->placed=PEAK-10;p->grabTick=PEAK-20;
        p->settledX=p->x;p->settledY=p->y;p->settledAngle=p->angle;
    }
    assert(ll_valid(&live));
}
static void blocked(void){
    arrange(LL_RULE_FLOW_UNTOUCHED);obstruction(0);
    assert(ll_flow_step(&live,&flow,NULL)&&flow.scope.complete&&flow.contacts==2);
    LLFlowPath untouched=flow.move[0];
    assert(untouched.kind==LL_FLOW_UNTOUCHED&&untouched.reed.slot==1);
    arrange(LL_RULE_FLOW_UNTOUCHED);obstruction(1);
    assert(ll_flow_step(&live,&flow,NULL)&&!flow.contacts&&!flow.reeds);
    assert(flow.move[0].x1==600.1875f);
    arrange(LL_RULE_FLOW);obstruction(1);
    plain=copy=live;
    assert(ll_flow_step(&live,&flow,&shore)&&flow.scope.complete&&flow.count==2&&flow.contacts==2);
    const LLFlowPath first=flow.move[0],second=flow.move[1];
    assert(first.kind==LL_FLOW_PLACED&&first.reed.slot==1&&first.reed.born==PEAK-512);
    assert(first.revision==1&&first.grabTick==PEAK-20&&first.placed==PEAK-10&&first.maker==5);
    assert(first.pose.x==604.125f&&first.half==20&&first.width==8&&first.wet==1&&!first.wear);
    assert(live.state.materials.pieces[0].wear>0); // captured before materials_begin
    printf("Frozen X %.9g, free %.9g, untouched %.9g, placed %.9g, radius %.9g\n",
           first.x0,first.freeX,untouched.x1,first.x1,first.radius);
    // Outward rounding may stop one float short of the ideal tangent.
    assert(first.x1==untouched.x1&&first.x1>=nextafterf(600.125f,0)&&first.x1<=600.125f);
    assert(first.freeX==600.1875f&&first.radius==4);
    assert(first.contenders==1&&!first.limit&&fabs(first.fraction-2./3)<.00001);
    LLFlowOmit omit={flow.scope,first.light,first.reed,first.revision,first.grabTick};
    LLFlowOmit wrong=omit;
    wrong.scope.seed++;
    assert(!ll_flow_masked_step(&copy,&wrong,&flow,&shore)&&!flow.scope.complete&&!shore.scope.complete);
    wrong=omit;wrong.scope.tick++;
    assert(!ll_flow_masked_step(&copy,&wrong,&flow,NULL));
    wrong=omit;wrong.light.slot=FOOD+1;
    assert(!ll_flow_masked_step(&copy,&wrong,&flow,NULL)&&!memcmp(&copy,&plain,sizeof copy));
    // Ending a valid comparison changes no physics for later instances.
    for(int i=0;i<4;i++){
        wrong=omit;
        if(i==0)wrong.light.generation++;
        if(i==1)wrong.reed.born--;
        if(i==2)wrong.revision++;
        if(i==3)wrong.grabTick--;
        copy=plain;
        assert(ll_flow_masked_step(&copy,&wrong,&flow,NULL)&&!flow.masked&&flow.scope.complete);
        assert(!memcmp(&copy,&live,sizeof live));
    }
    copy=plain;
    assert(ll_flow_masked_step(&copy,&omit,&flow,&shore)&&flow.masked&&flow.contacts==1);
    assert(flow.move[0].x1==first.freeX&&!flow.move[0].reed.slot);
    assert(!memcmp(&second,flow.move+1,sizeof second));
    assert(copy.state.rng==live.state.rng&&shore.scope.complete);
    plain=copy;
    plain.state.lights[0]=live.state.lights[0];
    assert(!memcmp(&plain,&live,sizeof live));
    for(int i=1;i<LL_SHORE_OUTCOME_TICKS;i++)
        assert(ll_flow_masked_step(&copy,&omit,&flow,NULL)&&flow.masked&&flow.scope.complete);
    plain=copy;
    assert(ll_flow_masked_step(&copy,&omit,&flow,NULL)&&!flow.masked);
    ll_step(&plain,1);
    assert(!memcmp(&plain,&copy,sizeof copy));
    arrange(LL_RULE_FLOW);obstruction(1);
    omit.light.born=s.lights[0].birth=PEAK-87*HZ;
    assert(ll_flow_masked_step(&live,&omit,&flow,NULL)&&!flow.masked&&!s.lights[0].type);
    puts("PASS untouched/placed parity, frozen obstruction, one pair only, stale identities, expiry and exact 96-tick window");
}
static void sequence(void){
    // A held shaft is never a stationary obstruction. One light drifts
    // into the mouth and another is swept only after the feeding pass.
    arrange(LL_RULE_FLOW);
    for(int y=0;y<GH;y++)for(int x=0;x<GW;x++)
        topo[x+y*GW]=(byte)limit(coast()-12-10*(y-60),0,255);
    Mote *a=s.life;
    spawn(a,NULL,0);s.n=1;
    a->birth=s.tick-60*HZ;a->ageLimit=180*HZ;a->think=PEAK+5;
    a->gene[2]=.4f;a->x=206;a->y=600;a->angle=0;a->energy=45;
    a->power=.9f;a->reach=.5f;a->grip=.8f;a->motor[1]=-1;
    LLFrond *p=s.materials.pieces;
    s.materials.count=1;
    p->x=250;p->y=600;p->half=20;p->width=8;p->wet=1;p->born=PEAK-512;
    mat_grab(a,1,-20);p->slipX=-2;
    single(1,225.25f);single(2,224.125f);
    LLFlowOmit omit={{LL_FLOW_ABI,LL_RULE_FLOW,709,1,PEAK-1,1},
                     {1,PEAK-1,1},{1,p->born},0,0};
    plain=copy=live;
    assert(ll_flow_masked_step(&live,&omit,&flow,&shore)&&!flow.masked&&flow.scope.complete);
    assert(!flow.reeds&&!flow.contacts&&flow.count==2&&flow.move[0].x1==225.0625f);
    assert(shore.scope.complete&&shore.meals==1&&shore.effects==1&&shore.hauls==1);
    assert(shore.meal[0].light.slot==2&&shore.meal[0].x==flow.move[1].x1);
    assert(shore.effect[0].light.slot==1&&shore.effect[0].fromX==flow.move[0].x1);
    assert(s.lights[0].type==1&&shore.effect[0].toX==s.lights[0].x&&ll_valid(&live));
    ll_step(&plain,1);
    assert(ll_shore_step(&copy,&shore)&&!memcmp(&plain,&copy,sizeof copy)&&!memcmp(&plain,&live,sizeof live));
    assert(ll_flow_step(&live,&flow,&shore)&&shore.meals==1&&shore.meal[0].light.slot==1);
    puts("PASS regrip ends mask, drift before feeding, separate held push, next-tick intake and raw replay");
}
static void pilot(uint rules){
    assert(ll_init_rules(&live,709,rules));
    LLShoreBody body;
    assert(ll_shore_body(&live,1,&body)&&body.grip.boundPair==1&&!body.birth.hasBias&&!body.poseValid);
    plain=copy=live;
    int singles=0,shallow=0,steps=0,visits=0,pairs=0,hits=0;
    for(int tick=1;tick<=4100;tick++){
        assert(ll_flow_step(&live,&flow,NULL)&&flow.scope.complete&&flow.scope.tick==tick);
        assert(flow.scope.rules==rules&&!flow.masked);
        singles+=flow.singles;shallow+=flow.shallow;steps+=flow.count;
        visits+=flow.visits;pairs+=flow.pairs;hits+=flow.contacts;
        assert(flow.visits<=2*flow.reeds*flow.count&&flow.pairs<=flow.visits);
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
    if(rules==LL_RULE_FLOW_CURRENT){
        assert(!visits&&!pairs&&!hits&&steps==12739);
        assert(ll_hash(&live)==1535389444u&&ll_tide_hash(&live)==2658861180u);
    }
    printf("PASS 709 tick 4100 rule %u singles %d shallow %d paths %d visits %d pairs %d contacts %d world %u tide %u rng %u rules %u body %u lights %u\n",
        rules,singles,shallow,steps,visits,pairs,hits,ll_hash(&live),ll_tide_hash(&live),live.state.rng,extra.rules,extra.body,extra.lights);
}
int main(void){
    legacy();
    current();
    blocked();
    sequence();
    pilot(LL_RULE_FLOW_CURRENT);
    pilot(LL_RULE_FLOW_UNTOUCHED);
    pilot(LL_RULE_FLOW);
    printf("Context %u, caller flow %zu, scratch batch %zu bytes\n",
           ll_size(),sizeof(LLFlowTick),sizeof(LLFlowBatch));
    return 0;
}
