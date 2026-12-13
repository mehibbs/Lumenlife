#ifdef ECOLOGY
#define EXTRA_FIELDS "variant,landing,rain,pearlsInRain,otherLights,checks,seen,otherChecks,otherSeen,shallowTicks,bodyCosts,meanProduct,combinedCost,totalCharge"
static int landing;
static void study_begin(unsigned seed,int social){
    assert(!social);
    moves=drops=rainPearls=fromRain=extraLights=shallow=seen=offshore=visibleElse=0;
    combinedCost=totalCharge=product=inShallows=0;
}
static void study_before(void){}
static void study_after(void){}
static void study_row(void){
    assert(moves>0);
    if(variant==UNCHANGED&&s.tick==DURATION){
        referenceDrops=drops;landing=s.firstLand;flatRate=combinedCost/moves;
    }
    if(variant==COVER){
        assert(s.firstLand==landing||s.tick<landing);
        if(s.tick==DURATION)assert(drops==referenceDrops);
    }
    fprintf(worlds,",%d,%d,%d,%d,%d,%d,%d,%d,%d,%.0f,%d,%.10g,%.10g,%.10g\n",
        variant,s.firstLand,drops,rainPearls,extraLights,shallow,seen,offshore,visibleElse,
        inShallows,moves,product/moves,combinedCost,totalCharge);
}
#else
#include "Results.h"
#endif
