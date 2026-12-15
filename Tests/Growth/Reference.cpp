// Exercise the header from C++ as well as the native C core.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../../LumenCore/Core/growth.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include "../../Source/ThirdParty/Lumen/LumeShore.h"
#ifdef NDEBUG
#error Enable assertions
#endif

extern "C" void growth_geometry(void);

static void geometry(){
    growth_geometry();
    LLGrowthTip tip{},empty{};
    assert(ll_growth_tip(0,0,1,0,10,.5f,.5f,1,.125f,&tip));
    assert(tip.scale==1.125f&&tip.targetX==5+tip.extension&&tip.pickupRadius<10.5f);
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.5f,1,.126f,&tip));
    assert(!std::memcmp(&tip,&empty,sizeof tip));
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.5f,1,-.126f,&tip));
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.5f,1,0,nullptr));
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.5f,-.1f,0,&tip));
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.5f,1.1f,0,&tip));
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.5f,1,NAN,&tip));
    assert(!ll_growth_tip(0,0,1,0,10,.5f,.98f,1,0,&tip));
    assert(!ll_growth_tip(0,0,1,0,10,-.5f,.5f,1,0,&tip));
    assert(!ll_growth_tip(0,0,1,0,0,.5f,.5f,1,0,&tip));
    assert(!ll_growth_tip(0,0,1,0,INFINITY,.5f,.5f,1,0,&tip));
    assert(!ll_growth_tip(0,0,0,0,10,.5f,.5f,1,0,&tip));
    assert(!ll_growth_tip(NAN,0,1,0,10,.5f,.5f,1,0,&tip));
    std::puts("PASS C++ front tip and invalid inputs");
}

// This module links against the unchanged core. Reproduce the recording
// independently and supply the previous completed tick for matched trials.
extern "C" __declspec(dllexport) void growth_reference(const void *candidate,unsigned bytes,int tick,void *prior){
    static std::vector<unsigned char> reference(ll_size());
    auto *world=reference.data();
    assert(bytes==reference.size());
    if(!tick){
        geometry();
        assert(ll_init_rules(world,71038,LL_RULE_WORKING_SHORE_V1));
    }
    if(prior){
        assert(tick>ll_tick(world));
        ll_step(world,tick-1-ll_tick(world));
        assert(ll_valid(world)&&ll_tick(world)==tick-1);
        std::memcpy(prior,world,bytes);
    }
    assert(tick>=ll_tick(world));
    ll_step(world,tick-ll_tick(world));
    assert(ll_valid(world)&&ll_tick(world)==tick);
    assert(!std::memcmp(world,candidate,bytes));
}
