#ifndef LL_FOOD_YIELD_H
#define LL_FOOD_YIELD_H

// Value-only meal experiment. Catalogue identity and conversion have
// independent versions. No context, drawing, sensing or ordinary RNG.
#include "food_catalogue.h"

enum { LL_FOOD_YIELD_VERSION=112001, LL_FOOD_UNITS=8 };
typedef struct {
    uint32_t version,draw;
    int8_t inherited,step,units,reflected;
} LLFoodAllocation;

// DIG/1, operation zero. A parent is a serial in the current era, never
// a slot. Standing variation applies only to founders, including resets.
// Keep the same draw for the marker and the expressed copy.
static inline int ll_food_birth(LLFoodAllocation *out,uint32_t version,uint32_t seed,
                               uint32_t era,uint32_t parent,uint32_t child,int inherited,int standing){
    if(!out||version!=LL_FOOD_YIELD_VERSION||!era||parent>=child||
       inherited< -LL_FOOD_UNITS||inherited>LL_FOOD_UNITS||(!parent&&inherited)||
       (standing!=0&&standing!=1))return 0;
    uint32_t key=ll_food_mix(seed^0x44494701u);
    key=ll_food_mix(key^era);
    key=ll_food_mix(key^parent);
    uint32_t draw=ll_food_mix(ll_food_mix(key^child));
    int step=0,units=0,reflected=0;
    if(parent){
        step=(draw&15u)==0?-1:(draw&15u)==1?1:0;
        units=inherited+step;
        if(units< -LL_FOOD_UNITS||units>LL_FOOD_UNITS){
            units=inherited-step;
            reflected=1;
        }
    }else if(standing){
        int magnitude=(int)(((uint64_t)(draw>>1)*(LL_FOOD_UNITS+1))>>31);
        units=(draw&1u)?magnitude:-magnitude;
    }
    LLFoodAllocation result={version,draw,(int8_t)inherited,(int8_t)step,(int8_t)units,(int8_t)reflected};
    *out=result;
    return 1;
}

// Supply the habitat-adjusted base and the exact native tide_nutrition
// result for this solitary contact. The only food input is composition
// in thousandths. The caller still runs gain once and records its return
// with ll_food_account. Invalid inputs leave the destination untouched.
static inline int ll_food_offer(float *out,uint32_t version,float base,float ordinary,
                               uint32_t partA,int units,float strength){
    if(!out||version!=LL_FOOD_YIELD_VERSION||partA>LL_FOOD_ONE||
       units< -LL_FOOD_UNITS||units>LL_FOOD_UNITS||
       !(base>0&&base<=15*1.24f&&strength>=0&&strength<=1))return 0;
    const float ceiling=base*1.21f;
    if(!(ordinary>=0&&ordinary<=ceiling))return 0;
    if(!units||!strength||partA==LL_FOOD_ONE/2||ordinary==ceiling||!ordinary){
        *out=ordinary;
        return 1;
    }
    const float room=ordinary<ceiling-ordinary?ordinary:ceiling-ordinary;
    const float allocation=units/(float)LL_FOOD_UNITS;
    // Centre in integer units so exchanging complementary profiles and
    // exchanging the sign of the allocation give exactly the same offer.
    const float contrast=(2*(int)partA-LL_FOOD_ONE)/(float)LL_FOOD_ONE;
    const float offered=ordinary+strength*room*allocation*contrast;
    *out=offered<0?0:offered>ceiling?ceiling:offered;
    return 1;
}
#endif
