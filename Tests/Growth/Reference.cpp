// Exercise the header from C++ as well as the native C core.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../../Bridge/Core/growth.h"
#ifdef NDEBUG
#error Enable assertions
#endif

extern "C" void growth_geometry(void);

int main(){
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
