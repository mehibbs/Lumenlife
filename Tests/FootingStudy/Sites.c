#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../../Source/Lumenlife/CrossingBanks.h"

typedef struct {
    unsigned seed,rules;
    int id,birth,first,event,last,piece,peer;
    unsigned world,tide;
} Site;
static const Site examples[]={
#include "../../Source/Lumenlife/CrossingSites.inl"
};
static LLContext arm[2],plain;
static LLFootingTick step_[2];
static LLShoreTick shore[2];
static CrossingBanks banks;

typedef struct {
    CrossingTrack trip;
    double spent,shade,wear;
    int supports,charged,shaded,carrying,changes,held,uncovered,died;
} Summary;

static void position(const Site *c,LLContext *ctx,Summary *out){
    for(int i=0;i<ctx->state.n;i++){
        Mote *a=ctx->state.life+i;
        if(a->id!=c->id)continue;
        assert(a->birth==c->birth);
        assert(activeContext==ctx);
        CrossingPoint p={s.tick,s.epoch,a->id,a->birth,a->x,a->y,rBody(a),a->angle};
        if(s.tick==c->first)assert(crossing_banks(&banks,topo,CROSSING_MAP,coast(),a->x,a->y));
        if(banks.level!=coast())out->changes++;
        assert(crossing_sample(&banks,&out->trip,&p));
        return;
    }
    assert(0);
}
static const LLFootingActor *read_actor(const Site *c,int j){
    const LLFootingTick *r=step_+j;
    for(int i=0;i<r->count;i++){
        if(r->actor[i].id!=c->id)continue;
        assert(r->actor[i].birth==c->birth);
        return r->actor+i;
    }
    assert(0);
    return NULL;
}
static void check_site(const Site *c){
    assert(c->first<c->event&&c->last>=c->event&&c->last-c->first<=128);
    assert(ll_init_rules(&plain,c->seed,c->rules));
    ll_step(&plain,c->first);
    assert(ll_valid(&plain));
    Summary result[2]={0};
    position(c,&plain,result);
    arm[0]=arm[1]=plain;
    result[1]=result[0];
    LLFootingOmit omit={{LL_FOOTING_ABI,c->rules,c->seed,1,c->event,1},c->id,c->birth};
    for(int t=c->first+1;t<=c->last;t++){
        if(t==c->event)assert(!memcmp(arm,arm+1,sizeof *arm));
        for(int j=0;j<2;j++){
            LLContext *ctx=arm+j;
            LLFootingTick *r=step_+j;
            int mask=j&&t>=c->event;
            assert(mask?ll_footing_masked_step(ctx,&omit,r,shore+j):ll_footing_step(ctx,r,shore+j));
            assert(r->scope.complete&&r->scope.tick==t&&r->scope.rules==c->rules&&r->scope.epoch==1);
            assert(shore[j].scope.complete&&shore[j].scope.tick==t);
            Summary *v=result+j;
            if(v->died)continue;
            const LLFootingActor *a=read_actor(c,j);
            assert(r->masked==mask&&a->shadeKnown&&a->cost>=0&&a->shade>=0);
            if(mask)assert(!a->relief&&!a->wear);
            v->spent+=a->cost;v->shade+=a->shade;v->wear+=a->wear;
            v->supports+=a->speed>a->baseSpeed;v->charged+=a->wear>0;
            v->shaded+=a->shade>0;v->carrying+=a->held.slot>0;
            v->uncovered+=!a->shade&&!(a->speed>a->baseSpeed);
            if(t==c->event)v->held=a->held.slot;
            if(a->died)v->died=t;
            else position(c,ctx,v);
        }
        if(t==c->event){
            assert(ll_hash(arm)==c->world&&ll_tide_hash(arm)==c->tide);
            const LLFootingActor *a=read_actor(c,0),*b=read_actor(c,1);
            assert(a->x0==b->x0&&a->y0==b->y0&&a->energy0==b->energy0);
            assert(a->baseSpeed==b->baseSpeed&&a->held.slot==b->held.slot);
            int found=0;
            for(int i=0;i<LL_FOOTING_FEET;i++){
                assert(!memcmp(a->foot+i,b->foot+i,sizeof a->foot[i]));
                found+=a->foot[i].piece==c->piece&&a->foot[i].peer==c->peer;
            }
            if(a->relief>0)assert(found&&a->speed>b->speed);
        }
    }
    ll_step(&plain,c->last-c->first);
    assert(!memcmp(&plain,arm,sizeof plain)&&ll_valid(arm)&&ll_valid(arm+1));
    const Summary *on=result,*off=result+1;
    assert(!on->changes&&!off->changes&&!on->died&&!off->died);
    assert(on->supports>0&&on->charged>0&&!off->supports&&!off->wear);
    if(c->id==259){
        assert(on->trip.wet==91&&on->supports==18&&on->trip.outcome==CROSSING_OTHER_BANK);
        assert(on->trip.exit.tick==23781&&off->trip.exit.tick==23783&&on->spent<off->spent);
    }else if(c->id==114){
        assert(on->trip.outcome==CROSSING_SAME_BANK&&on->carrying==128&&off->carrying==128);
        assert(on->trip.exit.tick==10414&&off->trip.exit.tick==10414&&on->spent>off->spent);
    }else if(c->id==56){
        assert(on->trip.outcome==CROSSING_RETURN&&on->uncovered==10&&off->uncovered==12);
        assert(on->trip.exit.tick==7219&&off->trip.exit.tick==7220);
    }else if(c->id==242){
        assert(on->trip.exit.tick==26570&&off->trip.exit.tick==26570&&on->trip.wet==70);
    }else{
        assert(c->id==164&&on->trip.wet==20&&on->trip.exit.tick==17661&&off->trip.exit.tick==17662);
    }
    for(int j=0;j<2;j++){
        const Summary *v=result+j;
        printf("PASS sea %u rule %u step %d traveller %d arm %d carried %d (%d ticks) supported %d charged %d shade %d uncovered %d cost %.8f saved %.8f wear %.9f tideChanges %d wet %d banks %d/%d outcome %d at %d death %d\n",
            c->seed,c->rules,c->event,c->id,j,v->held,v->carrying,v->supports,v->charged,v->shaded,v->uncovered,
            v->spent,v->shade,v->wear,v->changes,v->trip.wet,v->trip.fromBank,v->trip.toBank,v->trip.outcome,
            v->trip.exit.tick,v->died);
    }
}
int main(void){
    for(int i=0;i<sizeof examples/sizeof *examples;i++)check_site(examples+i);
    return 0;
}
