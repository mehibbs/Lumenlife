#include "../../Source/ThirdParty/Lumen/LumeFooting.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<LLFootingTick>);
static_assert(LL_FOOTING_FEET==8 && LL_FOOTING_TICKS==128 && LL_FOOTING_ABI==104001);

int main(){
    auto c=std::make_unique<unsigned char[]>(ll_size());
    auto before=std::make_unique<unsigned char[]>(ll_size());
    auto out=std::make_unique<LLFootingTick>();
    auto shore=std::make_unique<LLShoreTick>();
    assert(ll_size()==2833280+4104);
    const unsigned rules[]={LL_RULE_REFERENCE,LL_RULE_SHORE,LL_RULE_WILD,LL_RULE_SOCIAL,
        LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2,LL_RULE_SHORE_FIXED,
        LL_RULE_SHORE_MARKER,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,LL_RULE_FLOW_UNTOUCHED};
    for(unsigned rule:rules){
        assert(ll_init_rules(c.get(),709,rule)&&ll_rules(c.get())==rule);
        std::memcpy(before.get(),c.get(),ll_size());
        out->scope.complete=out->count=out->pieces=out->masked=1;
        shore->scope.complete=shore->meals=1;
        assert(!ll_footing_step(c.get(),out.get(),shore.get()));
        assert(!out->scope.complete&&!out->count&&!out->pieces&&!out->masked);
        assert(!shore->scope.complete&&!shore->meals);
        LLFootingOmit omit={{LL_FOOTING_ABI,rule,709,1,1,1},1,0};
        assert(!ll_footing_masked_step(c.get(),&omit,out.get(),nullptr));
        assert(!std::memcmp(c.get(),before.get(),ll_size()));
    }
    std::printf("PASS C++17 ABI, all earlier rules reject without advance, actor %zu bearing %zu tick %zu context %u\n",
        sizeof(LLFootingActor),sizeof(LLFootingBearing),sizeof(LLFootingTick),ll_size());
}
