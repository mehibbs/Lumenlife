// Headless constructed cases, separate from the study of wild seas.
#include <stdio.h>
#include <assert.h>
#ifdef NDEBUG
#error Practice requires active assertions
#endif
#define LL_LAB 1
#include "../../LumenCore/LumenCore.c"
#include "Courses.h"

_Static_assert(6*HZ==LL_SHORE_OUTCOME_TICKS&&CHOICES==16,"Check decision and feeding windows");
static LLContext off,plain;
static LLShoreTick counter;
#include "History.h"
#include "Teaching.h"

// Fixed-input calibration only. Compare with the same loaded movement while
// suppressing every displacement, and with legal empty-handed travel.
static void calibrate(Lane lane){
    Weights w=weights(founders.state.life);
    place(1,&w,lane);
    s.life->think=START_TICK+WINDOW+1;s.life->grip=.5f;
    off=plain=world;
    int moves=0,onMeal=0,offMeal=0,freeMeal=0;
    for(int t=1;t<=WINDOW;t++){
        advance_course(&world,&frame);
        advance_course(&off,&counter);
        advance_course(&plain,NULL);
        assert(!memcmp(&plain,&world,sizeof world));
        assert(frame.mouth->x==counter.mouth->x&&frame.mouth->y==counter.mouth->y);
        assert(world.state.rng==off.state.rng);
        if(t==1){
            assert(frame.hauls==1&&frame.effects==(lane.route!=DIRECT));
            assert(!memcmp(&off,&world,sizeof world));
        }
        if(counter.effects)assert(ll_shore_undo(&off,counter.effect,counter.scope.tick));
        moves+=frame.effects;
        if(frame.meals)onMeal=t;
        if(counter.meals)offMeal=t;
    }
    assert(ll_valid(&world)&&ll_valid(&off));
    float held=world.state.life->energy;
    place(1,&w,lane);
    s.life->think=START_TICK+WINDOW+1;s.life->grip=-.5f;
    for(int t=1;t<=WINDOW;t++){
        advance_course(&world,&frame);
        assert(!frame.hauls&&!frame.effects);
        if(frame.meals)freeMeal=t;
    }
    printf("fixed %s mirror %d rotated %d moves %d meal ticks %d/%d/%d held/free energy %.4f/%.4f\n",
        routeName[lane.route],lane.side,lane.rotated,moves,onMeal,offMeal,freeMeal,held,s.life->energy);
    assert(!!onMeal==(lane.route!=OUTWARD)&&!!offMeal==(lane.route!=INWARD));
    assert(!!freeMeal==!!offMeal);
    if(lane.route==DIRECT)assert(!moves&&freeMeal<onMeal&&held<s.life->energy);
}
int main(int argc,char **argv){
    setvbuf(stdout,NULL,_IONBF,0);
    prepare();
    if(argc==2&&!strcmp(argv[1],"teaching")){
        transmission();
        printf("Separate teaching fixture, %d ticks\n",courseTicks);
        return 0;
    }
    int pilot=argc==2&&!strcmp(argv[1],"pilot");
    assert(argc==1||pilot);
    for(int r=INWARD;r<=DIRECT;r++)for(int side=-1;side<=1;side+=2)for(int rot=0;rot<2;rot++)
        calibrate((Lane){r,side,rot,0});
    puts("PASS matched hauls, empty hands and observation parity");
    assert(courseTicks==4608);
    practice(pilot?4:1);
    return 0;
}
