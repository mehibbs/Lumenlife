// Compile the same consumer as C11 and C++17.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../../LumenCore/Core/food_yield.h"
#ifdef NDEBUG
#error The meal contract requires assertions
#endif

static const uint32_t version=LL_FOOD_YIELD_VERSION;
static float offer(float base,float ordinary,unsigned partA,int units,float strength){
    float result=-1;
    assert(ll_food_offer(&result,version,base,ordinary,partA,units,strength));
    assert(result>=0&&result<=base*1.21f);
    return result;
}
static void inputs(void){
    float out=-1;
    assert(!ll_food_offer(NULL,version,10,10,900,1,1));
    assert(!ll_food_offer(&out,0,10,10,900,1,1));
    assert(!ll_food_offer(&out,version,0,0,500,0,0));
    assert(!ll_food_offer(&out,version,19,10,900,1,1));
    assert(!ll_food_offer(&out,version,10,13,900,1,1));
    assert(!ll_food_offer(&out,version,10,-1,900,1,1));
    assert(!ll_food_offer(&out,version,10,10,1001,0,0));
    assert(!ll_food_offer(&out,version,10,10,900,-9,1));
    assert(!ll_food_offer(&out,version,10,10,900,9,1));
    assert(!ll_food_offer(&out,version,10,10,900,1,-.1f));
    assert(!ll_food_offer(&out,version,10,10,900,1,1.1f));
    assert(!ll_food_offer(&out,version,NAN,10,900,1,1));
    assert(!ll_food_offer(&out,version,10,INFINITY,900,1,1));
    assert(!ll_food_offer(&out,version,10,10,900,1,NAN));
    assert(out==-1);
    LLFoodAllocation gene={0,0,0,0,0,0},empty=gene;
    assert(!ll_food_birth(NULL,version,71001,1,0,1,0,0));
    assert(!ll_food_birth(&gene,0,71001,1,0,1,0,0));
    assert(!ll_food_birth(&gene,version,71001,0,0,1,0,0));
    assert(!ll_food_birth(&gene,version,71001,1,1,1,0,0));
    assert(!ll_food_birth(&gene,version,71001,1,0,0,0,0));
    assert(!ll_food_birth(&gene,version,71001,1,0,1,1,0));
    assert(!ll_food_birth(&gene,version,71001,1,1,2,-9,0));
    assert(!ll_food_birth(&gene,version,71001,1,1,2,9,0));
    assert(!ll_food_birth(&gene,version,71001,1,0,1,0,2));
    assert(!memcmp(&gene,&empty,sizeof gene));
}
static void inheritance(void){
    unsigned founders=0,proposals=0;
    int reflected=0;
    for(unsigned id=2;id<=512;id++){
        LLFoodAllocation zero,varied;
        assert(ll_food_birth(&zero,version,71013,2,0,id,0,0));
        assert(ll_food_birth(&varied,version,71013,2,0,id,0,1));
        assert(!zero.units&&!zero.inherited&&!zero.step&&!zero.reflected);
        assert(varied.draw==zero.draw&&!varied.inherited&&!varied.step&&!varied.reflected);
        assert(varied.units>=-8&&varied.units<=8);
        founders|=1u<<(varied.units+8);
        for(int units=-8;units<=8;units++){
            LLFoodAllocation a,b;
            assert(ll_food_birth(&a,version,71013,2,1,id,units,0));
            assert(ll_food_birth(&b,version,71013,2,1,id,units,1));
            assert(!memcmp(&a,&b,sizeof a)&&a.version==version);
            assert(a.step>=-1&&a.step<=1&&a.inherited==units);
            proposals|=1u<<(a.step+1);
            int next=units+a.step;
            assert(a.units==(next>8?16-next:next< -8?-16-next:next));
            assert(a.reflected==(a.units!=next));
            reflected+=a.reflected;
        }
    }
    assert(founders==131071u&&proposals==7u&&reflected);
}
static void grid(void){
    const float bases[]={9.4f,10,11.6f,15*1.24f};
    int cases=0;
    for(int j=0;j<4;j++){
        float base=bases[j],cap=base*1.21f;
        const float values[]={0,cap*.25f,cap*.5f,base*.817f,base,nextafterf(cap,0),cap};
        for(int k=0;k<7;k++)for(int units=-8;units<=8;units++)
        for(unsigned p=0;p<=1000;p++)for(int half=0;half<=2;half++){
            float ordinary=values[k],strength=half*.5f;
            float actual=offer(base,ordinary,p,units,strength);
            float other=offer(base,ordinary,1000-p,units,strength);
            assert(other==offer(base,ordinary,p,-units,strength));
            double room=fmin(ordinary,(double)cap-ordinary);
            double ideal=ordinary+strength*room*(units/8.)*(2.*p/1000.-1);
            assert(fabs(ideal-actual)<.00001&&fabs((double)actual+other-2.*ordinary)<.00001);
            if(!units||!half||p==500||!room)assert(!memcmp(&ordinary,&actual,sizeof ordinary));
            cases++;
        }
    }
    float ordinary=10*(1.21f-.31f*.5f-.083f*.5f);
    assert(fabs(ordinary-10.135)<.00001);
    assert(fabs(offer(10,ordinary,900,8,.5f)-10.921)<.00001);
    assert(fabs(offer(10,ordinary,100,8,.5f)-9.349)<.00001);
    printf("PASS %d offers, all compositions, allocations, neutral bits and reflected births\n",cases);
}
int main(void){
    inputs();
    inheritance();
    grid();
    return 0;
}
