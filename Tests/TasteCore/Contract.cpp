#include "../../Source/ThirdParty/Lumen/LumenCore.h"
#include <type_traits>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

static_assert(LL_RULE_TASTE==112 && LL_TASTE_ABI==112001);
static_assert(sizeof(LLTasteFood)==28 && sizeof(LLTasteActor)==32);
static_assert(sizeof(LLTasteFrame)==17180 && sizeof(LLTasteMeal)==68);
static_assert(std::is_trivially_copyable_v<LLTasteFrame>);
static_assert(std::is_trivially_copyable_v<LLTasteTick>);
static_assert(std::extent_v<decltype(LLPicture::actors)> == std::extent_v<decltype(LLTasteFrame::actors)>);
static_assert(std::extent_v<decltype(LLPicture::food)> == std::extent_v<decltype(LLTasteFrame::food)>);
static_assert(std::is_same_v<decltype(&ll_taste_hash),int (*)(const void*,unsigned*)>);
static_assert(std::is_same_v<decltype(&ll_taste_frame),int (*)(const void*,LLTasteFrame*)>);
static_assert(std::is_same_v<decltype(&ll_taste_step),int (*)(void*,LLTasteTick*,LLShoreTick*)>);

int main(){
    std::vector<unsigned char> a(ll_size(),0xa5),b(ll_size());
    unsigned digest=0;
    LLTasteTick tape{};
    LLTasteFrame frame{};
    LLShoreTick shore{};
    for(unsigned rule:{1u,2u,3u,4u,100u,101u,10101u,10102u,103u,10301u,10302u,104u,10401u,105u,110u,11001u,11002u}){
        assert(ll_init_rules(a.data(),71038,rule)&&ll_valid(a.data()));
        digest=1;
        assert(ll_taste_hash(a.data(),&digest)&&!digest);
        std::memset(&frame,0xa5,sizeof frame);
        assert(!ll_taste_frame(a.data(),&frame)&&!frame.version&&!frame.numFood&&!frame.count);
        b=a;
        assert(!ll_taste_step(a.data(),&tape,&shore)&&!tape.scope.complete&&!shore.scope.complete&&a==b);
    }
    assert(ll_init_rules(a.data(),71038,LL_RULE_TASTE)&&ll_rules(a.data())==112);
    assert(ll_valid(a.data())&&ll_taste_hash(a.data(),&digest)&&digest);
    assert(ll_taste_frame(a.data(),&frame)&&frame.numFood==58&&frame.count==30);
    ll_step(a.data(),1001);
    b=a;
    assert(ll_taste_step(a.data(),&tape,&shore)&&tape.scope.complete&&shore.scope.complete);
    assert(tape.meals==shore.meals&&tape.meals>=1&&tape.scope.tick==1002);
    const auto& meal=tape.meal[0];
    assert(meal.id==32&&meal.food.slot==162&&meal.food.born==872&&meal.food.generation==2);
    assert(meal.food.profile==LL_TASTE_GRAIN&&meal.food.source==LL_TASTE_EAST&&meal.food.partA==100);
    assert(meal.units==-1&&meal.ordinary<meal.offered&&meal.offered==meal.absorbed);
    assert(meal.after==meal.before+meal.absorbed&&meal.absorbed==shore.meal[0].absorbed);
    LLTasteTick alone{};
    assert(ll_taste_step(b.data(),&alone,nullptr)&&a==b&&!std::memcmp(&tape,&alone,sizeof tape));
    std::printf("PASS C++ frame, 17 disabled rules, #32 tick 1002 %.9g -> %.9g\n",meal.ordinary,meal.absorbed);
}
