// Solo contact experiment. Build only through PreparePressure.cjs.
#include <assert.h>
#include <stdio.h>
#ifdef NDEBUG
#error Pressure requires active assertions
#endif
static float contactInput;
#define LL_LAB 1
#include "../../LumenCore/LumenCore.c"
#include "Courses.h"

_Static_assert(PALM_INPUTS==23&&PALM_AXES==3&&CHOICES==16,"Check the scratch hand");
enum { ZERO_INPUT, CONTACT, NUISANCE, LATE, FIXED_HAND, BIRTH_HAND, MODES };
static const char *names[]={"original","contact","nuisance","lateShuffle","frozen","reset"};

// Rule 100 has a kinematic contact, no reaction force. Project the local
// velocity of the shaft onto the incoming normal at the solved fraction.
// Discard ambiguous normals. No displacement outcome or meal is an input.
static float approach(const LLShoreHaul *h,const LLShoreEffect *e){
    if(h->release!=LL_SHORE_HELD)return 0;
    float nx=e->fromX-e->contactX,ny=e->fromY-e->contactY;
    float length=root(sq(nx)+sq(ny));
    if(length<.0001f)return 0;
    float dx=h->after.x-h->before.x,dy=h->after.y-h->before.y;
    float rx=e->contactX-h->before.x-e->fraction*dx;
    float ry=e->contactY-h->before.y-e->fraction*dy;
    float turn=diff(h->after.angle-h->before.angle);
    return limit(((dx-turn*ry)*nx+(dy+turn*rx)*ny)/(2*length),0,1);
}
static float fade(float prior,float pulse){
    return mx(.890898718f*prior,pulse);
}
// Use a completed block only. Decisions 5,6,7 receive 4,2,3. The final
// three observations fall beyond the course. There is also a delay.
static float shuffled(const float *samples,int k){
    static const int order[]={2,0,1};
    if(k<4)return 0;
    int first=1+3*((k-4)/3);
    int from=first+order[(k-4)%3];
    assert(from<k);
    return samples[from];
}
static float nuisance(int id,int block,int tick){
    uint draw=hash(hash((uint)id)^hash((uint)(block*WINDOW+tick)*0x9e3779b9u));
    return (draw&15)?0:(draw>>8)*(1.f/16777216.f);
}
typedef struct {
    int mode,block,firstPulse,firstRead,reads,meal,feedback;
    float trace,samples[CHOICES],priorEligibility;
} Signal;
static Signal signalState;
static LLContext off;

static void observe_step(LLContext *ctx,LLShoreTick *out){
    assert(ctx==&world&&out==&frame&&s.n==1&&!watch6);
    Signal *q=&signalState;
    Mote *a=s.life;
    int t=s.tick+1-START_TICK;
    assert(t>=1&&t<=WINDOW);
    if(a->think==s.tick+1){
        int k=(t-1)/6;
        q->samples[k]=q->trace;
        contactInput=q->mode==ZERO_INPUT?0:q->mode==LATE?shuffled(q->samples,k):q->trace;
        assert(contactInput>=0&&contactInput<=1&&(t>1||!contactInput));
        if(contactInput>0){
            if(!q->firstRead)q->firstRead=t;
            q->reads++;
        }
        if(q->meal&&!q->feedback){
            q->feedback=t;
            for(int j=0;j<PALM_AXES;j++)q->priorEligibility+=fabsf(a->palm.elig[j][22]);
        }
    }
    advance_course(ctx,out);
    if(out->meals)q->meal=t;
    float pulse=0;
    if(out->effects){
        assert(out->effect->pair==out->haul->pair&&out->effect->reed.slot==out->haul->reed.slot);
        pulse=approach(out->haul,out->effect);
        if(pulse>0&&!q->firstPulse)q->firstPulse=t;
    }
    if(q->mode==NUISANCE)pulse=nuisance(a->id,q->block,t);
    q->trace=fade(q->trace,pulse);
}

// Reuse the same enrolment, effort accounting, full freeze and per-tick
// energy and draw checks. Only this executable supplies an extra sample.
#define advance_course observe_step
#include "History.h"
#undef advance_course

static FILE *records;
static void run_lane(int id,Weights *w,int mode,Lane lane,const char *phase,int testing){
    signalState=(Signal){mode,lane.block};
    Attempt a=attempt(id,w,lane,phase,names[mode],testing,testing||mode==FIXED_HAND,NULL);
    Signal q=signalState;
    assert(q.meal==a.meal&&(!q.firstPulse||q.firstPulse>=a.firstPush));
    if(mode!=NUISANCE&&q.firstRead)assert(q.firstPulse&&q.firstPulse<q.firstRead);
    if(q.priorEligibility>0)assert(q.firstRead&&q.firstRead<q.feedback);
    float magnitude=0;
    for(int j=0;j<PALM_AXES;j++){
        assert(!s.life->palm.origin[j][22]);
        magnitude+=fabsf(s.life->palm.policy[j][22]);
    }
    if(mode==ZERO_INPUT||mode==FIXED_HAND||mode==BIRTH_HAND)assert(!magnitude);
    if(!testing)*w=weights(s.life);
    fprintf(records,"%d,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%d,%d,%d,%d,%.9g,%.9g,%u\n",
        id,phase,names[mode],routeName[lane.route],lane.side,lane.rotated,lane.block,
        a.firstHeld,a.firstPush,a.pushes,a.meal,a.absorbed,a.effort,a.net,q.firstPulse,q.firstRead,
        q.reads,q.feedback,q.priorEligibility,magnitude,s.rng);
}
static void test_routes(int id,Weights *arms,const char *phase,int rot){
    arms[BIRTH_HAND]=arms[CONTACT];
    memcpy(arms[BIRTH_HAND].hand,founders.state.life[id-1].palm.origin,sizeof(Hand));
    for(int r=INWARD;r<=DIRECT;r++)for(int side=-1;side<=1;side+=2)
        for(int j=0;j<MODES;j++)
            run_lane(id,arms+j,j,(Lane){r,side,rot,10+r},phase,1);
}
static void exercise(int id){
    Weights arms[MODES];
    for(int j=0;j<BIRTH_HAND;j++)arms[j]=weights(founders.state.life+id-1);
    int block=0;
    for(int reverse=0;reverse<=1;reverse++){
        for(int i=0;i<4;i++,block++)for(int j=0;j<BIRTH_HAND;j++)
            run_lane(id,arms+j,j,(Lane){reverse?OUTWARD:INWARD,i%2?1:-1,0,block},"practice",0);
        test_routes(id,arms,reverse?"reversed":"immediate",0);
        for(int j=0;j<BIRTH_HAND;j++)
            run_lane(id,arms+j,j,(Lane){DISTRACTION,1,0,block},"distract",0);
        block++;
        for(int rot=0;rot<=1;rot++)test_routes(id,arms,reverse?"reversedDelay":"delay",rot);
    }
    assert(block==10&&courseTicks==id*266*WINDOW);
}
static void check_signal(void){
    LLShoreHaul h={0};h.release=LL_SHORE_HELD;
    LLShoreEffect e={0};e.contactX=2;e.fromX=6;e.fraction=.5f;
    assert(!approach(&h,&e));
    h.after.x=-1;assert(!approach(&h,&e));
    h.after.x=1;assert(approach(&h,&e)==.5f);
    h.after.x=3;assert(approach(&h,&e)==1);
    h.release=LL_SHORE_RELEASE_GRIP;assert(!approach(&h,&e));
    h.release=LL_SHORE_HELD;h.after.x=0;h.after.angle=.1f;
    e.contactX=e.fromX=10;e.fromY=4;
    assert(approach(&h,&e)==.5f);
    e.fromY=-4;assert(!approach(&h,&e));
    e.fromY=0;assert(!approach(&h,&e));
    float p=fade(0,1),samples[CHOICES];
    for(int k=0;k<6;k++)p=fade(p,0);
    assert(fabsf(p-.5f)<.000001f&&fade(p,.8f)==.8f);
    for(int k=0;k<CHOICES;k++)samples[k]=(float)k;
    for(int k=0;k<4;k++)assert(!shuffled(samples,k));
    for(int k=4;k<CHOICES;k+=3)
        assert(shuffled(samples,k)==k-1&&shuffled(samples,k+1)==k-3&&shuffled(samples,k+2)==k-2);
    puts("PASS local projection, release, decay and causal shuffle");
}
int main(void){
    check_signal();prepare();
    records=fopen("Pressure.csv","w");assert(records);
    fputs("id,phase,arm,route,side,rotated,block,firstHeld,firstPush,pushes,mealTick,absorbed,effort,net,firstPulse,firstRead,reads,feedbackTick,priorEligibility,weightL1,rng\n",records);
    for(int id=1;id<=4;id++)exercise(id);
    assert(!fclose(records)&&courseTicks==102144);
    printf("PASS rule 100 contact fixture, %d ticks, %d starts\n",courseTicks,courseTicks/WINDOW);
    return 0;
}
