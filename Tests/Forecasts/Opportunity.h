// Only in the ecology executable. Match external rain to the reference run.
// Placement, consumption, scavenging, reseeding and unused lights remain endogenous.
enum { UNCHANGED, COMBINED, FLAT, COVER, MAX_RAIN=8192 };
static int fromRain,types[MAX_RAIN],arrival[MAX_RAIN],drops,referenceDrops,extraLights,rainPearls,moves;
static int shallow,seen,offshore,visibleElse;
static double combinedCost,flatRate,totalCharge,product,inShallows;
static int rain_type(int type){
    assert(drops<MAX_RAIN);
    if(variant==UNCHANGED){types[drops]=type;arrival[drops]=s.tick;}
    if(variant==COVER){
        assert(drops<referenceDrops&&arrival[drops]==s.tick);
        type=types[drops];
    }
    rainPearls+=type==2;
    drops++;
    return type;
}
static float upkeep(float fang,float plate){
    return .24f*sq(fang*plate)/HZ;
}
static void check_cost(void){
    assert(!upkeep(1,0)&&!upkeep(0,1)&&upkeep(1,1)==.24f/HZ);
    assert(upkeep(.5f,.5f)==upkeep(1,.25f));
}
static void charge(const Mote *a,float *cost){
    TideBody *v=activeContext->tide.bodies+(a-s.life);
    float f=v->genes[TIDE_FANG],p=v->genes[TIDE_PLATE],offer=upkeep(f,p);
    float extra=variant==COMBINED?offer:variant==FLAT?(float)flatRate:0;
    if(extra)*cost+=extra;
    moves++;combinedCost+=offer;totalCharge+=extra;product+=f*p;
    float height=elevation(a->x,a->y)-coast();
    inShallows+=height>=-24&&height<=8;
}
static float cover_bonus(void){
    return variant==COVER&&frontier()?.32f:.16f;
}
static int visibility(float height,float distance2,float range){
    int shown=distance2<sq(range);
    if(height>=-24&&height<=8){shallow++;seen+=shown;}
    else{offshore++;visibleElse+=shown;}
    return shown;
}
