// Only public records on this side of the C/C++ boundary.
#include "../../Source/ThirdParty/Lumen/LumeBlueprint.h"
#include "../../Source/ThirdParty/Lumen/LumeLives.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <vector>

extern "C" void blueprint_core();
static_assert(std::is_trivially_copyable_v<LLBlueprintPickup>);
static_assert(LL_BLUEPRINT_ABI==110001&&sizeof(LLBlueprintBirth)==60);
using World=std::vector<unsigned char>;

// Rebuild draws from identity alone, without calling the native generator.
static unsigned mix(unsigned x){
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
static LLBlueprintBirth rows[128];
static int admission(void *user,int tick,int id,const LLEntry *entry){
    LLBlueprintBirth b{};
    if(!entry){
        assert(!ll_blueprint_birth(user,id,&b)&&!b.version);
        return 1;
    }
    assert(id>0&&id<128&&ll_blueprint_birth(user,id,&b));
    assert(b.version==LL_BLUEPRINT_ABI&&b.seed==71038&&b.rules==110&&b.epoch==entry->epoch);
    assert(id==b.id&&entry->parent==b.parent&&entry->birth==b.birth&&b.applied==b.units);
    if(b.parent){
        const auto& parent=rows[b.parent];
        assert(tick==b.birth&&parent.id==b.parent&&parent.origin==b.parentOrigin&&parent.units==b.inherited);
        unsigned key=mix(b.seed^0x47525701u);
        for(unsigned x:{unsigned(b.epoch),unsigned(b.parent),unsigned(id),0u})key=mix(key^x);
        int delta=key%16==0?-1:key%16==1?1:0;
        int proposed=parent.units+delta;
        int units=proposed>4?8-proposed:proposed< -4?-8-proposed:proposed;
        assert(b.delta==delta&&b.mutationKey==key&&b.units==units);
        assert(b.operation==(delta?LL_BLUEPRINT_CHANGE:LL_BLUEPRINT_COPY));
        assert(b.origin==(delta?id:parent.origin));
    }else assert(b.origin==id&&b.operation==LL_BLUEPRINT_FOUNDER&&!b.units&&!b.mutationKey);
    rows[id]=b;
    return 1;
}

static LLBlueprintPickup measure(const World& before,int id,int slot,LLBlueprintSwap swap){
    World copy=before,plain=before;
    LLBlueprintPickup p{};
    LLShoreTick shore{};
    assert(ll_blueprint_step(copy.data(),id,slot,&swap,&p,&shore));
    ll_step(plain.data(),1);
    assert(plain==copy&&ll_valid(copy.data()));
    assert(p.scope.complete&&p.observed&&p.compared&&p.scope.tick==ll_tick(copy.data()));
    assert(shore.scope.complete&&shore.scope.tick==p.scope.tick&&p.shaft.reed.slot==slot);
    assert(p.actual.winner==p.picked&&p.actual.body.id==id&&p.comparison.body.id==id);
    const auto& a=p.actual.body;
    const auto& b=p.comparison.body;
    assert(a.x==b.x&&a.y==b.y&&a.angle==b.angle&&a.radius==b.radius&&a.power==b.power&&a.stage==b.stage);
    if(swap.kind==LL_BLUEPRINT_GROWTH)assert(a.reach==b.reach&&b.d==swap.value);
    else assert(a.d==b.d&&b.reach==swap.value);
    LLBlueprintBody completed{};
    LLShoreGrip grip{};
    assert(ll_blueprint_body(copy.data(),id,&completed)&&ll_shore_grip(copy.data(),id,&grip));
    assert(completed.targetX==grip.handX&&completed.targetY==grip.handY&&completed.angle==a.angle);
    assert(completed.stage==a.stage&&completed.pickupRadius==a.pickupRadius);
    int efforts=0;
    for(int i=0;i<shore.efforts;i++)if(shore.effort[i].id==id){
        const auto& cost=shore.effort[i];
        assert(!p.holding&&cost.piece==p.picked&&(cost.grip>0)==(p.grip>0)&&(cost.carry>0)==(p.picked!=0));
        efforts++;
    }
    assert(efforts==1);
    for(const auto *test:{&p.actual,&p.comparison}){
        assert(test->nearestX==p.shaft.x+p.shaft.fx*test->offset);
        assert(test->nearestY==p.shaft.y+p.shaft.fy*test->offset);
        assert(test->gap==test->distance-test->body.pickupRadius);
    }
    std::printf("71038 rule %u tick %d #%d reed %d, pressure %.9g, reach %.9g to %.9g, d %.5f to %.5f, "
        "gap %.9g to %.9g, pick %d to %d\n",p.scope.rules,p.scope.tick,id,slot,p.grip,a.reach,b.reach,
        a.d,b.d,p.actual.gap,p.comparison.gap,p.picked,p.comparison.winner);
    return p;
}

static void transmission(){
    World sea(ll_size());
    LLHistory notes{};
    LLLifeWatch watch{};
    assert(ll_init_rules(sea.data(),71038,LL_RULE_BLUEPRINT));
    assert(ll_lives_init(sea.data(),&notes,&watch,admission,sea.data()));
    auto to=[&](int tick){
        assert(ll_lives_step(sea.data(),&notes,tick-notes.tick,&watch,admission,sea.data()));
        assert(notes.tick==tick&&ll_valid(sea.data()));
    };
    to(3856);
    auto gain=measure(sea,47,157,{LL_BLUEPRINT_GROWTH,0});
    assert(gain.actual.body.d==.0625f&&gain.picked==157&&!gain.comparison.winner);
    assert(gain.actual.gap<-.09f&&gain.comparison.gap>.24f);
    to(4698);
    auto loss=measure(sea,52,111,{LL_BLUEPRINT_GROWTH,0});
    assert(loss.actual.body.d==.0625f&&!loss.picked&&loss.comparison.winner==111);
    assert(loss.actual.gap>.25f&&loss.comparison.gap<-.54f);
    assert(rows[39].birth==1388&&rows[39].delta==1&&rows[39].units==2);
    assert(rows[47].parent==39&&rows[47].birth==2812&&rows[47].origin==39);
    assert(rows[52].parent==47&&rows[52].birth==4133&&rows[52].origin==39);
    std::puts("PASS natural #39 -> #47 -> #52 transmission and opposite effects of suppressing d");
}

static void historical(){
    World sea(ll_size());
    assert(ll_init_rules(sea.data(),71038,LL_RULE_WORKING_SHORE_V1));
    ll_step(sea.data(),5253);
    auto limit=measure(sea,52,178,{LL_BLUEPRINT_GROWTH,3.f/32.f});
    assert(limit.comparison.reachable&&!limit.comparison.centreEligible&&!limit.comparison.eligible);
    assert(limit.comparison.winner!=178);
    for(int tick:{5302,5303,5504,5505}){
        ll_step(sea.data(),tick-1-ll_tick(sea.data()));
        LLBlueprintBody parent{};
        assert(ll_blueprint_body(sea.data(),51,&parent));
        int reed=tick<5500?68:55;
        auto reach=measure(sea,56,reed,{LL_BLUEPRINT_REACH,parent.reach});
        auto growth=measure(sea,56,reed,{LL_BLUEPRINT_GROWTH,.125f});
        assert(!std::memcmp(&reach.actual,&growth.actual,sizeof reach.actual));
        assert(reach.picked==(tick%2?reed:0)&&reach.actual.body.reach!=parent.reach);
        for(const auto *p:{&reach,&growth}){
            assert(p->shaft.reed.born==3852&&!p->shaft.revision&&!p->shaft.owner);
            assert(p->actual.centreEligible&&p->comparison.centreEligible);
            assert(p->comparison.winner==(tick==5302?0:reed));
            assert(p->actual.reachable==(tick!=5504)&&p->comparison.reachable);
            assert((p->grip>.15f)==(tick!=5302));
        }
    }
    std::puts("PASS projected point inside but centre excluded, and a same-pose parental reach swap");
}

static void invalid(){
    World sea(ll_size());
    assert(ll_init_rules(sea.data(),71038,100));
    ll_step(sea.data(),5503);
    const World before=sea;
    LLBlueprintPickup p{};
    LLShoreTick shore{};
    for(unsigned rule:{0u,102u,109u,111u,11000u,11003u,110001u})
        assert(!ll_init_rules(sea.data(),709,rule)&&before==sea);
    LLBlueprintSwap bad[]={{0,0},{LL_BLUEPRINT_REACH,.02f},{LL_BLUEPRINT_REACH,1},
        {LL_BLUEPRINT_GROWTH,-.126f},{LL_BLUEPRINT_GROWTH,.126f},{LL_BLUEPRINT_GROWTH,NAN}};
    for(const auto& swap:bad){
        p.scope.complete=p.observed=shore.scope.complete=shore.efforts=1;
        assert(!ll_blueprint_step(sea.data(),56,55,&swap,&p,&shore));
        assert(!p.scope.complete&&!p.observed&&!shore.scope.complete&&!shore.efforts&&before==sea);
    }
    assert(!ll_blueprint_step(sea.data(),0,55,nullptr,&p,nullptr));
    assert(!ll_blueprint_step(sea.data(),56,-1,nullptr,&p,nullptr));
    assert(!ll_blueprint_step(sea.data(),56,193,nullptr,&p,nullptr)&&before==sea);
    assert(ll_blueprint_step(sea.data(),999,55,nullptr,&p,nullptr)&&p.scope.complete&&!p.observed);
    assert(ll_init_rules(sea.data(),71038,101));
    assert(!ll_blueprint_step(sea.data(),1,0,nullptr,&p,nullptr)&&!p.scope.complete&&!ll_tick(sea.data()));
    std::puts("PASS invalid IDs, wrong rule, missing actor, nonfinite and out-of-range swaps");
}

int main(){
    assert(ll_size()==2837384&&ll_state_size()==2607084);
    blueprint_core();
    transmission();
    historical();
    invalid();
    std::printf("PASS C++17 ABI, context %u, ring %zu, body %zu, pickup %zu bytes\n",
        ll_size(),32*(ll_size()+sizeof(LLHistory)),sizeof(LLBlueprintBody),sizeof(LLBlueprintPickup));
}
