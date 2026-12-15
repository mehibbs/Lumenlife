// First contact per material placement/grab and single-light instance.
// Keep an unobserved trajectory exactly one tick behind the reader.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#include "Trace.h"
#include "Opening.h"
#ifdef NDEBUG
#error The comparison requires assertions
#endif

enum { END_TICK=28800 };
static LLContext observed,prior,on,off;
static ScreenSample sample,left,right;
static ScreenRelease releases[MAT_MAX];
static LLFlowMask previous[MAT_MAX][FOOD];
static LLFrond loose[MAT_MAX];
static FILE *rows;
typedef struct {
    ScreenIntake meal;
    int contacts,pass,interrupt,changed;
    float x,y;
} Route;
typedef struct {double dx,dy,far;} Gate;

static void advance_copy(LLContext *ctx,ScreenSample *dst,const LLFlowOmit *omit){
    int t=ctx->state.tick+1;
    int ok=omit?ll_flow_masked_step(ctx,omit,&dst->flow,&dst->shore):
                ll_flow_step(ctx,&dst->flow,&dst->shore);
    assert(ok&&ctx->state.tick==t&&dst->flow.masked==!!omit);
    screen_check_sample(ctx,dst);
}
static Gate gate_at(const LLFlowPath *m){
    double dx=(double)m->freeX-m->x0,dy=(double)m->freeY-m->y0;
    double speed=hypot(dx,dy);
    assert(speed>0);
    dx/=speed;dy/=speed;
    // Far support line of the frozen capsule along the incoming direction.
    double extent=m->half*fabs(dx*cos(m->pose.angle)+dy*sin(m->pose.angle))+m->radius;
    return (Gate){dx,dy,dx*m->pose.x+dy*m->pose.y+extent};
}
static int track(Route *r,const ScreenPair *pair,const LLContext *ctx,const ScreenSample *step,Gate gate){
    if(r->meal.tick||r->meal.expiry||r->meal.lost)return 0;
    int t=ctx->state.tick;
    const LLFlowMask *key=&pair->key;
    const LLFlowPath *m=screen_path(&step->flow,key->light);
    screen_intake(&r->meal,pair,ctx,&step->shore);
    if(r->meal.lost||r->meal.expiry)return 0;
    if(m){
        assert(screen_same_light(m->light,key));
        if(m->reed.slot){
            if(m->reed.slot==key->piece&&m->reed.born==key->born&&
               m->revision==key->revision&&m->grabTick==key->grabTick)r->contacts++;
            else if(!r->interrupt)r->interrupt=t;
            if((m->limit||m->contenders!=1)&&!r->interrupt)r->interrupt=t;
        }
    }
    if(!r->changed&&screen_material(ctx,pair))r->changed=t;
    // Slot XY is retained through an ordinary meal. A sweep after feeding
    // interrupts the comparison and cannot itself count as passage.
    const Light *l=ctx->state.lights+key->light-1;
    r->x=l->x;r->y=l->y;
    if(r->meal.tick)assert(r->x==r->meal.x&&r->y==r->meal.y);
    if(!r->pass&&!r->meal.sweep&&gate.dx*r->x+gate.dy*r->y>gate.far)r->pass=t;
    return 1;
}
static void route_row(const Route *r){
    const ScreenIntake *m=&r->meal;
    fprintf(rows,",%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%.9g,%.9g",
        r->contacts,m->tick,m->eater,m->absorbed,m->expiry,m->lost,m->sweep,
        r->interrupt,r->changed,r->pass,r->x,r->y);
}
static void compare(const LLFlowPath *m,const ScreenPair *pair){
    const LLFlowMask *key=&pair->key;
    const ScreenRelease *release=releases+key->piece-1;
    int mover=screen_mover(pair,release);
    const LLFrond *reed=prior.state.materials.pieces+key->piece-1;
    LLFlowOmit omit={sample.flow.scope,m->light,m->reed,m->revision,m->grabTick};
    ScreenWindow window={0};
    Route a={0},b={0};
    ScreenOpening opening={0};
    Gate gate=gate_at(m);
    double maxGap=0;
    int gapTick=0,supply=0,rng=0;
    on=prior;off=prior;
    for(int dt=0;dt<LL_SHORE_OUTCOME_TICKS;dt++){
        int mask=screen_mask(pair,&off,&b.meal,&window);
        int count=on.state.materials.count;
        memcpy(loose,on.state.materials.pieces,count*sizeof *loose);
        advance_copy(&on,&left,NULL);
        const LLFlowPath *move=screen_path(&left.flow,key->light);
        if(move&&screen_same_light(move->light,key)&&!a.changed&&!a.meal.sweep)
            screen_opening(&opening,loose,count,key->piece,move->x0,move->y0,move->x1,move->y1);
        advance_copy(&off,&right,mask?&omit:NULL);
        int t=on.state.tick;
        assert(t==off.state.tick&&t==pair->first+dt);
        if(!dt){
            assert(mask&&!memcmp(&observed,&on,sizeof on));
            const LLFlowPath *alt=screen_path(&right.flow,key->light);
            assert(alt&&screen_same_light(alt->light,key)&&alt->x0==m->x0&&alt->y0==m->y0);
            assert(alt->freeX==m->freeX&&alt->freeY==m->freeY&&alt->reed.slot!=key->piece);
            assert(left.flow.count==right.flow.count);
            for(int j=0;j<left.flow.count;j++)if(left.flow.move[j].light.slot!=key->light)
                assert(!memcmp(left.flow.move+j,right.flow.move+j,sizeof *m));
        }
        if(!supply&&!screen_supply_matches(&on,&left,&off,&right))supply=t;
        if(!rng&&on.state.rng!=off.state.rng)rng=t;
        int active=track(&a,pair,&on,&left,gate);
        int alternate=track(&b,pair,&off,&right,gate);
        if(active&&alternate){
            double distance=hypot((double)a.x-b.x,(double)a.y-b.y);
            if(distance>maxGap){maxGap=distance;gapTick=t;}
        }
    }
    assert(ll_valid(&on)&&ll_valid(&off));
    assert(!screen_mask(pair,&off,&b.meal,&window));
    fprintf(rows,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d",
        pair->seed,pair->epoch,pair->first,key->piece,key->born,key->revision,key->grabTick,
        mover?release->tick:0,mover,mover?release->cause:0,key->light,key->generation,
        ll_hash(&observed),ll_tide_hash(&observed),key->birth,m->kind,m->maker,m->placed,
        m->contenders,m->limit);
    fprintf(rows,",%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
        m->x0,m->y0,m->freeX,m->freeY,m->x1,m->y1,m->fraction,m->contactX,m->contactY);
    fprintf(rows,",%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
        reed->originX,reed->originY,reed->originAngle,mover?release->lift.x:0,
        mover?release->lift.y:0,mover?release->lift.angle:0,m->pose.x,m->pose.y,m->pose.angle,
        m->half,m->radius);
    fprintf(rows,",%d,%d,%d,%d,%d,%.9g,%d,%d,%d",window.masked,window.reason,window.stop,supply,rng,
        maxGap,gapTick,screen_guest(&a.meal,mover),screen_guest(&b.meal,mover));
    route_row(&a);route_row(&b);
    fprintf(rows,",%.9g,%d,%d,%d,%.9g,%.9g\n",(double)a.meal.absorbed-b.meal.absorbed,
            opening.tick,opening.neighbour,opening.born,opening.width,opening.clearance);
    assert(!fflush(rows));
}
int main(int argc,char **argv){
    assert(argc==3);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed==709||(seed>=71001&&seed<=71004));
    assert(!fopen_s(&rows,argv[2],"w")&&rows);
    fputs("seed,epoch,tick,piece,born,revision,grab,release,mover,cause,light,generation,world,tide,"
          "birth,kind,maker,placed,contenders,limit,x0,y0,freeX,freeY,x1,y1,fraction,contactX,contactY,"
          "originX,originY,originAngle,liftX,liftY,liftAngle,reedX,reedY,angle,half,radius,"
          "masked,reason,stop,supply,draw,maxGap,gapTick,guest,otherGuest,"
          "contacts,meal,eater,absorbed,expired,lost,sweep,interrupt,changed,pass,x,y,"
          "altContacts,altMeal,altEater,altAbsorbed,altExpired,altLost,altSweep,altInterrupt,"
          "altChanged,altPass,altX,altY,delta,between,neighbour,neighbourBorn,width,clearance\n",rows);
    assert(ll_init_rules(&observed,seed,LL_RULE_FLOW));
    prior=observed;
    int contacts=0,repeated=0,missing=0,censored=0,compared=0;
    for(int t=1;t<=END_TICK;t++){
        advance_copy(&observed,&sample,NULL);
        for(int i=0;i<sample.flow.count;i++){
            const LLFlowPath *m=sample.flow.move+i;
            if(!m->reed.slot)continue;
            contacts++;
            LLFlowMask key={m->light.slot,m->light.born,m->light.generation,
                            m->reed.slot,m->reed.born,m->revision,m->grabTick};
            LLFlowMask *prev=&previous[key.piece-1][key.light-1];
            if(!memcmp(prev,&key,sizeof key)){repeated++;continue;}
            *prev=key;
            ScreenPair pair={seed,LL_RULE_FLOW,observed.state.epoch,t,m->expires,key,m->pose};
            if(!screen_live(&prior,&key)||prior.state.epoch!=pair.epoch){missing++;continue;}
            if(t+LL_SHORE_OUTCOME_TICKS-1>END_TICK){censored++;continue;}
            assert(!screen_material(&prior,&pair));
            compare(m,&pair);compared++;
        }
        screen_releases(releases,&observed,&sample.shore);
        ll_step(&prior,1);
        if(!(t%160))assert(ll_valid(&observed)&&!memcmp(&observed,&prior,sizeof prior));
    }
    assert(!fclose(rows)&&contacts==repeated+missing+censored+compared);
    printf("PASS %u through %d world %u tide %u contacts %d repeats %d missing %d censored %d paired %d\n",
           seed,END_TICK,ll_hash(&observed),ll_tide_hash(&observed),contacts,repeated,missing,censored,compared);
    return 0;
}
