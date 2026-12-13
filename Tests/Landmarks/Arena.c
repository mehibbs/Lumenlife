// Repeated one-animal courses on copies, using the native actor, movement,
// local receptors and energy updates. No hooks or new inputs in a live world.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#include "LumenCore.c"
#include "Trace.h"
#ifdef NDEBUG
#error Assertions must be enabled
#endif

enum { PATCH, COVER };
enum { RELIABLE, DEPLETED, STANDING, MOVED, REMOVED };
enum { INTACT, CLEARED, ROTATED, PRECISE, DRIFT, ARMS };
enum { FOUNDERS=30, PRACTICE=4, OUTBOUND=18*HZ, FOLLOW=24*HZ, BASE=6000 };
enum { X=W/2, Y=H/2, SHIFT=210 };
_Static_assert(LL_SOCIAL_INPUTS==4,"Four native readout columns required");
static LLContext founders,course,forkPoint,emptySite;
static int terrain,side,sign;
static FILE *departures,*results,*misses;

typedef struct {
    Trace ordinary,precise,drift;
    // Only the scorer has access to ground truth.
    float observedX,observedY;
} Track;
static Track emptyTrace;
static int emptyTick;
typedef struct {
    float sensors[IN],hand[8],body[6];
    uint draws;
} Local;
typedef struct {
    int first,again,late,loop,benefit,settled,alive;
    double distance,efficiency,gain;
    float turn,energy;
} Scorecard;

// In a single-body course the four social columns are unused. Supply the
// relative trace there, with the usual zero initial weights and TD updates.
// The 32 ordinary senses, networks, motor noise and hand code are unchanged.
static void decide_here(Mote *a,const Trace *m,Local *check){
    float inputs[IN]={0};
    Mote *teacher=sense(a,inputs);
    assert(!teacher&&!social_body(a)->neighbour&&s.n==1);
    evidence(m,social_body(a)->input);
    respond(a,inputs,NULL);
    if(terrain==COVER)palm_decide(a,0);
    if(check){
        memcpy(check->sensors,inputs,sizeof inputs);
        memcpy(check->hand,a->palm.local,sizeof check->hand);
        check->draws=s.rng;
        check->body[0]=a->x;check->body[1]=a->y;check->body[2]=a->angle;
        check->body[3]=a->energy;check->body[4]=a->vx;check->body[5]=a->vy;
        assert(!inputs[2]&&!inputs[5]&&!inputs[8]&&!check->hand[0]&&!check->hand[5]);
    }
}

// Physical shade fraction only. No maker or synthetic placement credit.
// Without grip the sole change in the movement debit is its factor (1-high).
static float shade(const Mote *a){
    float high=0;
    for(int i=0;i<s.materials.count;i++){
        LLFrond *p=s.materials.pieces+i;
        if(d2(a->x,a->y,p->x,p->y)<=sq(72))
            high=mx(high,mat_shade(mat_separation(a->x,a->y,p),p->width,p->wet,mat_degree(p),p->wear));
    }
    return high;
}

static float advance_course(Track *t,int arm,Local *check){
    Mote *a=s.life;
    s.tick++;
    night=darkness();
    senseGrid();signals_step(a);traces_step();
    if(s.materials.count)materials_begin();
    if(a->think<=s.tick)decide_here(a,&t->ordinary,check);
    else assert(!check);
    float angle=a->angle,before=a->energy;
    assert(a->think>s.tick);
    move(a);
    float high=shade(a);
    float saved=(before-a->energy)*high/(1.f-high);
    float total=tide_body(a)->gathered;
    if(a->energy>0)contact(a);
    float meal=tide_body(a)->gathered-total;
    assert(!a->holding&&s.tick-a->birth<a->ageLimit);
    // The velocity sensors lack collision corrections and wall clamps.
    float c=cosf(a->angle),v=sinf(a->angle),turn=diff(a->angle-angle);
    float u=(c*a->vx+v*a->vy)/HZ,w=(c*a->vy-v*a->vx)/HZ;
    float bias=arm==PRECISE?0.f:arm==DRIFT?4.f*sign:(float)sign;
    integrate(&t->ordinary,turn,u,w,bias);
    integrate(&t->precise,turn,u,w,0);
    integrate(&t->drift,turn,u,w,4.f*sign);
    if(meal>0||saved>.005f){
        // Replace on personal benefit only. No signal when a site vanishes.
        t->ordinary=(Trace){.value=mn(1.f,meal>0?meal/12.f:saved/.02f)};
        t->precise=t->drift=t->ordinary;
        t->observedX=a->x;t->observedY=a->y;
    }
    return meal+saved;
}

static void begin_round(int idx,int round){
    // Carry learned weights between exercises, but no prior body's pose,
    // eligibility traces, energy, decision state, private history or trail.
    Mote prior=course.state.life[0];
    SocialBody columns=course.social.bodies[0];
    uint stream=course.state.rng;
    course=founders;activeContext=&course;
    s.n=1;s.tick=BASE;s.firstLand=3500;
    s.life[0]=founders.state.life[idx];
    course.tide.bodies[0]=founders.tide.bodies[idx];
    course.social.enabled=1;
    Mote *a=s.life;
    SocialBody *b=social_body(a);
    if(round){
        memcpy(a->brain,prior.brain,sizeof a->brain);memcpy(a->hidden,prior.hidden,sizeof a->hidden);
        memcpy(a->value,prior.value,sizeof a->value);memcpy(a->palm.policy,prior.palm.policy,sizeof a->palm.policy);
        memcpy(b->brain,columns.brain,sizeof b->brain);memcpy(b->value,columns.value,sizeof b->value);
        s.rng=stream;
    }else{
        s.rng=hash(s.rng^hash((unsigned)a->id));
        for(int k=0;k<MOT;k++)for(int j=0;j<4;j++)assert(!b->brain[k][j]);
    }
    a->x=X;a->y=Y;a->birth=BASE-36*HZ;a->think=BASE+1;a->energy=60;
    a->angle=diff(a->angle+(round-PRACTICE)*(TAU/PRACTICE));
    a->walking=dryArea(a)>=.74f;a->stance=(float)a->walking;
    memset(s.lights,0,sizeof s.lights);
    if(terrain==PATCH){
        s.lights[0]=(Light){X,Y,1,BASE};
    }else{
        LLMaterials *m=&s.materials;
        m->count=3;m->links=2;m->controls=MAT_NO_GRIP;
        for(int i=0;i<3;i++){
            LLFrond *p=m->pieces+i;
            p->x=X+30.f*(i-1);p->y=Y;p->half=18;p->width=8;p->wet=.9f;p->born=BASE;
            if(i)p->links[0]=i;
            if(i<2)p->links[1]=i+2;
        }
    }
}

static int outside(const Mote *a){
    if(s.tick+1<a->think)return 0;
    float radius=terrain==PATCH?132+165*a->gene[1]:180.f;
    if(d2(a->x,a->y,X,Y)<=sq(radius))return 0;
    return terrain==PATCH||d2(a->x,a->y,X,Y+side*SHIFT)>sq(radius);
}

static float error_at_fork(const Track *t,const Trace *m){
    Mote *a=s.life;
    float x=t->observedX-a->x,y=t->observedY-a->y;
    float c=cosf(a->angle),v=sinf(a->angle);
    return root(sq(m->forward-c*x-v*y)+sq(m->lateral-c*y+v*x));
}

static Scorecard follow(Track t,int task,int arm,Local *check){
    course=forkPoint;activeContext=&course;
    Mote *a=s.life;
    // Only these copies can acquire, lose or relocate an object.
    if(task==RELIABLE)s.lights[0]=(Light){X,Y,1,s.tick};
    if(task==MOVED)for(int i=0;i<3;i++)s.materials.pieces[i].y+=side*SHIFT;
    if(task==REMOVED)memset(&s.materials,0,sizeof s.materials);
    Trace *m=&t.ordinary;
    if(arm==CLEARED)*m=(Trace){0};
    if(arm==ROTATED){m->forward=-m->forward;m->lateral=-m->lateral;}
    if(arm==PRECISE)*m=t.precise;
    if(arm==DRIFT)*m=t.drift;
    Scorecard r={0};
    float start=root(d2(a->x,a->y,X,Y));
    int outside72=1,streak=0,prev=0,beyond=0;
    for(int i=1;i<=FOLLOW;i++){
        float x=a->x,y=a->y;
        if(arm==INTACT&&(task==DEPLETED||task==REMOVED)&&!emptyTick&&
           d2(x,y,X,Y)<=sq(48)&&a->think==s.tick+1){
            emptyTick=i;emptySite=course;emptyTrace=t;
        }
        r.gain+=advance_course(&t,arm,i==1?check:NULL);
        assert(a->energy>0);
        if(i==1)r.turn=a->motor[0];
        r.distance+=root(d2(x,y,a->x,a->y));
        float d=root(d2(a->x,a->y,X,Y));
        if(d>72)outside72=1;
        if(d<=48&&outside72){
            if(!r.first){
                r.first=i;r.efficiency=(start-48)/r.distance;
                assert(r.efficiency<=1.0001&&r.efficiency>0);
            }else if(i-r.first>6*HZ)r.again=1;
            outside72=0;
        }
        if(i>FOLLOW-8*HZ&&d<=72)r.late++;
        beyond=d>150?beyond+1:0;
        int direction=(a->motor[0]>.7f)-(a->motor[0]<-.7f);
        streak=direction?(direction==prev?streak+1:1):0;
        prev=direction;
        if(streak>=6*HZ&&d<=150)r.loop++;
    }
    r.energy=a->energy;
    r.alive=a->energy>0;
    r.settled=beyond>=6*HZ;
    r.benefit=r.gain>=.056;
    if(task==DEPLETED||task==REMOVED)assert(!r.gain);
    return r;
}

// A separate matched question, enrolled on the intact trajectory only. Let a
// guest actually reach the old place. Compare the very same decision there.
// A death is a failure to be alive and away. Keep it in the denominator.
static void after_miss(int task){
    Local baseline={0};
    for(int arm=INTACT;arm<=ROTATED;arm++){
        course=emptySite;activeContext=&course;
        Track t=emptyTrace;
        Mote *a=s.life;
        assert(t.ordinary.value>0&&a->think==s.tick+1);
        if(arm==CLEARED)t.ordinary=(Trace){0};
        if(arm==ROTATED){t.ordinary.forward*=-1;t.ordinary.lateral*=-1;}
        Local local={0};
        int escaped=0,back=0,beyond=0,late=0,nearby=0,alive=1,expired=LIFETIME-emptyTrace.ordinary.age;
        for(int i=1;i<=LIFETIME;i++){
            float benefit=advance_course(&t,arm,i==1?&local:NULL);
            assert(!benefit);
            if(a->energy<=0){alive=0;break;}
            if(i>=expired)assert(!t.ordinary.value);
            float d=root(d2(a->x,a->y,X,Y));
            if(!escaped&&d>150)escaped=i;
            if(escaped&&d<=48&&!back)back=i;
            beyond=d>150?beyond+1:0;
            if(d<=72){nearby++;if(i>LIFETIME-8*HZ)late++;}
        }
        if(arm==INTACT)baseline=local;
        else assert(!memcmp(&baseline,&local,sizeof baseline));
        fprintf(misses,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",course.seed,task,a->id,emptyTick,expired,
            arm,escaped,back,nearby,late,alive,alive&&beyond>=6*HZ);
    }
}

static void examine(int idx){
    Mote *subject=founders.state.life+idx;
    uint seed=founders.seed;
    sign=(seed+subject->id)%2?1:-1;
    side=(seed+subject->id/2)%2?1:-1;
    for(int round=0;round<PRACTICE;round++){
        begin_round(idx,round);
        Track t={0};
        for(int i=0;i<OUTBOUND;i++){
            if(terrain==PATCH&&i==3*HZ)s.lights[0]=(Light){X,Y,1,s.tick};
            advance_course(&t,INTACT,NULL);
            assert(s.life->energy>0);
        }
    }
    begin_round(idx,PRACTICE);
    Track history={0};
    int fork=0;
    for(int i=1;i<=OUTBOUND;i++){
        advance_course(&history,INTACT,NULL);
        assert(s.life->energy>0);
        if(history.ordinary.value&&history.ordinary.age>6*HZ&&outside(s.life)){fork=i;break;}
    }
    fprintf(departures,"%u,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g\n",seed,terrain,subject->id,sign,side,fork,
        history.ordinary.age,history.ordinary.travel,root(d2(s.life->x,s.life->y,X,Y)),error_at_fork(&history,&history.ordinary),
        error_at_fork(&history,&history.precise),error_at_fork(&history,&history.drift));
    if(!fork)return;
    forkPoint=course;
    Local first={0};
    for(int task=terrain==PATCH?RELIABLE:STANDING;task<=(terrain==PATCH?DEPLETED:REMOVED);task++){
        emptyTick=0;
        for(int arm=0;arm<ARMS;arm++){
            Local local={0};
            Scorecard scorecard=follow(history,task,arm,&local);
            if(task==(terrain==PATCH?RELIABLE:STANDING)&&arm==INTACT)first=local;
            assert(!memcmp(&first,&local,sizeof local));
            fprintf(results,"%u,%d,%d,%d,%.9g,%d,%d,%d,%.9g,%.9g,%d,%d,%d,%.9g,%.9g,%d\n",
                seed,subject->id,task,arm,scorecard.turn,scorecard.first,scorecard.again,scorecard.benefit,scorecard.gain,
                scorecard.efficiency,scorecard.late,scorecard.loop,scorecard.settled,scorecard.energy,scorecard.distance,scorecard.alive);
        }
        if(emptyTick)after_miss(task);
    }
}

int main(void){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    unsigned saved=ll_fp_begin();
    test_trace();
    assert(HZ==16&&!fopen_s(&departures,"Departures.csv","w")&&!fopen_s(&results,"Results.csv","w")&&
           !fopen_s(&misses,"Misses.csv","w"));
    fprintf(misses,"seed,task,id,decision,expiry,arm,escaped,back,nearby,late,alive,away\n");
    fprintf(departures,"seed,terrain,id,sign,side,fork,age,travel,range,error,precise,drift\n");
    fprintf(results,"seed,id,task,arm,turn,first,again,benefit,gain,efficiency,late,loop,away,energy,distance,alive\n");
    for(unsigned seed=71001;seed<=71048;seed++){
        ll_init_wild(&founders,seed);
        assert(founders.state.n==FOUNDERS&&!founders.social.enabled);
        for(terrain=PATCH;terrain<=COVER;terrain++)for(int i=0;i<FOUNDERS;i++)examine(i);
        if(seed%4==0){printf("Checked through %u\n",seed);fflush(stdout);}
    }
    assert(!fclose(departures)&&!fclose(results)&&!fclose(misses));
    ll_fp_end(saved);
    return 0;
}
