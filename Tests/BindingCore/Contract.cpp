#include "../../Source/ThirdParty/Lumen/LumeRenewal.h"
#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<LLRenewalTick>);
int main(){
    auto ctx=std::make_unique<unsigned char[]>(ll_size());
    auto control=std::make_unique<unsigned char[]>(ll_size());
    auto out=std::make_unique<LLRenewalTick>();
    assert(ll_size()==2833280+4104&&LL_RENEWAL_ABI==105001&&LL_RENEWAL_TRAVEL==10);
    const unsigned rules[]={LL_RULE_REFERENCE,LL_RULE_SHORE,LL_RULE_WILD,LL_RULE_SOCIAL,
        LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2,LL_RULE_SHORE_FIXED,
        LL_RULE_SHORE_MARKER,LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,LL_RULE_FLOW_UNTOUCHED,
        LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW};
    for(unsigned rule:rules){
        assert(ll_init_rules(ctx.get(),709,rule));
        std::memcpy(control.get(),ctx.get(),ll_size());
        out->scope.complete=out->links=out->shades=out->releases=1;
        assert(!ll_renewal_bypass_step(ctx.get(),out.get())&&!out->scope.complete);
        if(rule==LL_RULE_REFERENCE||rule==LL_RULE_SHORE){
            assert(!ll_renewal_step(ctx.get(),out.get())&&!out->scope.complete);
        }else{
            assert(ll_renewal_step(ctx.get(),out.get())&&out->scope.complete);
            assert(out->scope.version==LL_RENEWAL_ABI&&out->scope.tick==1&&out->scope.rules==rule);
            ll_step(control.get(),1);
        }
        assert(!out->links&&!out->shades&&!out->releases);
        assert(!std::memcmp(ctx.get(),control.get(),ll_size()));
    }
    assert(ll_init_rules(ctx.get(),709,LL_RULE_RENEWAL)&&ll_rules(ctx.get())==LL_RULE_RENEWAL);
    assert(ll_renewal_bypass_step(ctx.get(),out.get())&&out->scope.rules==LL_RULE_RENEWAL);
    std::printf("PASS C++17 renewal ABI, legacy controls and reset, tick %zu bytes, context %u\n",
                sizeof(LLRenewalTick),ll_size());
}
