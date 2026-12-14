#include <stdio.h>
#pragma warning(push,0)
#include "../../Bridge/LumenCore.c"
#pragma warning(pop)
#include "Banks.h"
#include "Journey.h"
#ifdef NDEBUG
#error Assertions required
#endif
static unsigned char height[BANK_N];
static BankMap map;
static LLFootingTick frame;
static Departure release[192];

static void channel(int join){
    for(int i=0;i<BANK_N;i++){
        int x=i%BANK_COLS;
        height[i]=(unsigned char)((x<89||x>91||(join&&i<BANK_COLS))?150:130);
    }
    bank_build(&map,height,140);
}
static void terrain_tests(void){
    channel(0);
    int west=bank_at(&map,880,500),east=bank_at(&map,920,500);
    assert(west>0&&east>0&&west!=east&&west==bank_at(&map,0,0)&&east==bank_at(&map,1800,1170));
    assert(!bank_at(&map,885,500)&&!bank_at(&map,915,500));
    assert(bank_at(&map,884.99f,500)==west&&bank_at(&map,915.01f,500)==east);
    assert(!bank_firm(&map,880,500,.73999f)&&bank_firm(&map,880,500,.74f)==west);
    assert(!bank_firm(&map,900,500,.95f));
    assert(bank_at(&map,-1,400)<0&&bank_at(&map,NAN,400)<0&&bank_firm(&map,900,500,NAN)<0);
    memset(height,255,sizeof height);
    assert(!bank_at(&map,900,500)); // still the frozen terrain
    channel(1);
    assert(bank_at(&map,880,500)==bank_at(&map,920,500)&&!bank_at(&map,900,500));
    channel(0);
    bank_build(&map,height,129);
    assert(bank_at(&map,880,500)==bank_at(&map,920,500));
    bank_build(&map,height,256);
    assert(!bank_at(&map,880,500));
    // A four-neighbour raster misses a dry saddle. An eight-neighbour
    // raster falsely joins a submerged saddle. Test both diagonals.
    for(int flip=0;flip<2;flip++)for(int delta=-1;delta<=1;delta++){
        memset(height,0,sizeof height);
        int a=30*BANK_COLS+20;
        height[a+flip]=144;height[a+BANK_COLS+1-flip]=(unsigned char)(146+delta);
        height[a+1-flip]=137;height[a+BANK_COLS+flip]=132;
        bank_build(&map,height,140);
        int one=bank_at(&map,(float)(200+10*flip),300);
        int two=bank_at(&map,(float)(210-10*flip),310);
        assert(one>0&&two>0&&((one==two)==(delta>0)));
    }
    puts("PASS fixed bank geography, dry threshold, waterline ties, connected bay and both saddle orientations");
}
// Scripted observations test the classifier. They provide no evidence of
// a naturally chosen path or a physical change in speed.
enum Scenario { INTACT, MASKED, RETREAT, BREAK, GAP, LOST_ACTOR, CHANGED_TIDE, CHANGED_LOAD,
    REGRIP, UNKNOWN, SHADE_MISSING, SELF, DEATH_RELEASE, LATE, WRONG_ERA, REUSED, END_OF_RUN };
static Journey observations(enum Scenario scenario,int loaded){
    channel(0);
    frame=(LLFootingTick){0};
    frame.scope=(LLShoreScope){LL_FOOTING_ABI,104,709,1,200,1};
    frame.level=140;frame.count=1;frame.pieces=loaded?3:2;
    for(int i=0;i<2;i++){
        LLFootingBearing *b=frame.bearing+i;
        b->reed=(LLShoreReed){i+1,11};
        b->revision=1;b->grabTick=80;b->maker=i+2;b->placed=b->joined=100;
        b->peer=b->links[0]=2-i;
        b->pose.x=i?920.f:880.f;b->pose.y=500;b->width=8;b->half=20;
        b->wet=1;b->strength=1;b->demand=3;
        release[i]=(Departure){1,b->maker,11,1,80,100,LL_SHORE_RELEASE_GRIP};
    }
    if(scenario==SELF)release[0].id=frame.bearing[0].maker=11;
    if(scenario==UNKNOWN)release[1].id=0;
    if(scenario==DEATH_RELEASE)release[0].reason=LL_SHORE_RELEASE_DEATH;
    if(scenario==GAP)frame.bearing[1].pose.x+=9;
    LLFootingActor *a=frame.actor;
    a->id=11;a->birth=99;a->radius=8;a->pairs=3;
    if(loaded){a->heldPair=1;a->held=(LLShoreReed){3,24};}
    BankAnchor start={199,bank_firm(&map,880,500,.85f),map.level,880,500};
    if(scenario==LATE)start.tick=80;
    Journey v;
    begin_trip(&v,&frame,a,start);
    const int off=scenario==MASKED;
    const int n=off?12:10;
    for(int j=0;j<=n;j++){
        frame.scope.tick=200+j;
        float x=885+30.f*j/n;
        if(scenario==RETREAT&&j>=6)x=915-30.f*(j-5)/5;
        a->x0=j<n?x:scenario==RETREAT?880.f:920.f;
        a->y0=a->y1=500;
        a->x1=x+30.f/n;a->dry=j<n?.3f:.9f;
        a->contact=.2f;a->slip=.25f;a->baseSpeed=30;a->speed=off?30.f:33.f;
        a->relief=off?0:.075f;a->wear=off?0:.000001f;
        a->shadeKnown=1;a->shade=.004f;a->cost=loaded?.025f:.02f;
        int slot=x<900?1:2;
        a->foot[2]=(LLFootingFoot){x,500,.2f,3,slot,3-slot};
        a->foot[3]=a->foot[2]; // repeated contact cannot multiply a trip
        if(j==4){
            if(scenario==BREAK)frame.bearing[0].links[0]=0;
            if(scenario==LOST_ACTOR)a->died=1;
            if(scenario==CHANGED_TIDE)frame.level--;
            if(scenario==CHANGED_LOAD)a->held=(LLShoreReed){0};
            if(scenario==REGRIP)frame.bearing[0].grabTick++;
            if(scenario==SHADE_MISSING)a->shadeKnown=0;
            if(scenario==WRONG_ERA)frame.scope.epoch++;
            if(scenario==REUSED)a->birth++;
        }
        if(trip_step(&v,&map,&frame,a,release,j==4&&scenario==END_OF_RUN))break;
    }
    return v;
}
static void route_tests(void){
    for(int loaded=0;loaded<=1;loaded++){
        Journey on=observations(INTACT,loaded),off=observations(MASKED,loaded);
        assert(on.guest&&on.span&&on.wet==10&&on.steps==10&&on.choices==1&&on.wear>0);
        assert(off.end==TRIP_PASS&&off.steps==12&&!off.span&&!off.wear&&off.shade>0);
        assert(guest_benefit(&on,&off,1)&&!guest_benefit(&on,&off,0));
        Journey expensive=on;expensive.cost=off.cost+.001;
        assert(!guest_benefit(&expensive,&off,1));
        Journey tied=on;tied.steps=off.steps;
        assert(!guest_benefit(&tied,&off,1));
        Journey back=observations(RETREAT,loaded);
        assert(back.end==TRIP_RETURN&&back.turned&&!back.span);
        Journey slack=observations(GAP,loaded);
        assert(slack.end==TRIP_PASS&&!slack.span&&slack.shade>0);
        for(int i=BREAK;i<=END_OF_RUN;i++){
            if(i==CHANGED_LOAD&&!loaded)continue;
            Journey v=observations((enum Scenario)i,loaded);
            assert(!guest_benefit(&v,&off,1));
            if(i==LOST_ACTOR)assert(v.end==TRIP_DEATH);
            if(i==REUSED||i==WRONG_ERA)assert(v.end==TRIP_MISSING);
            if(i==BREAK||i==REGRIP)assert(!v.span&&(v.flags&TRIP_LOST));
            if(i==SELF||i==UNKNOWN||i==DEATH_RELEASE)assert(v.span&&!v.guest);
            if(i==LATE)assert(v.end==TRIP_UNANCHORED);
            if(i==END_OF_RUN)assert(v.end==TRIP_CUTOFF);
        }
    }
    puts("PASS fabricated passages, load, first return, shade gap, broken or changed joint, death, replacement and cutoff");
}
int main(void){
    terrain_tests();
    route_tests();
    return 0;
}
