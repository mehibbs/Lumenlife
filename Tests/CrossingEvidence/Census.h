// A serial traveller owns one track, independent of the incoming array
// slot. The caller keeps immutable terrain maps by successive waterline.
#pragma once
#include "Journey.h"
typedef struct {
    int id,birth,epoch,last,active,waitForBank,shaded;
    BankAnchor anchor;
    Journey route;
} Traveller;
typedef struct {
    int actorTicks,loaded,openWater,edge,bearing,recovered,loadedBearing;
    int shadeMissing,shadeTravel,shadeRuns,wetShade,firmShade;
    int entries,unanchored,eligible,closed,passes,returns,unassisted,partial,spans,guests;
    int reversed,changedLoad,censored,deaths,interrupted,limits;
    double shade,wear,distance,slip,debit;
} Census;
enum { TRIP_STARTED=1, TRIP_MATCHABLE=2, TRIP_FINISHED=4 };

static void record_trip(Census *v,const Journey *j){
    assert(j->end);
    v->closed++;
    v->reversed+=!!j->turned;v->changedLoad+=!!(j->flags&TRIP_LOAD);
    v->censored+=j->end==TRIP_CUTOFF;v->limits+=j->end==TRIP_LIMITED;
    v->deaths+=j->end==TRIP_DEATH;v->interrupted+=j->end==TRIP_MISSING||j->flags!=0;
    v->returns+=j->end==TRIP_RETURN;
    if(j->end!=TRIP_PASS)return;
    v->passes++;v->spans+=j->span;v->guests+=j->guest;
    v->unassisted+=!j->wetRelief;
    v->partial+=j->wetRelief&&!j->span;
    assert(v->passes==v->unassisted+v->partial+v->spans);
}
static int observe(Traveller *who,Census *v,const BankMap *current,const BankMap *frozen,
                   const LLFootingTick *tick,const LLFootingActor *a,const Departure *release,int finalTick){
    const LLShoreScope *scope=&tick->scope;
    assert(a&&scope->complete&&scope->version==LL_FOOTING_ABI&&current->level==tick->level);
    assert(scope->rules==LL_RULE_FOOTING||scope->rules==LL_RULE_FOOTING_FLOW||
           scope->rules==LL_RULE_WORKING_SHORE_V1||scope->rules==LL_RULE_FLOW);
    assert(a->id>0&&a->dry>=0&&a->dry<=1&&a->radius>0&&a->cost>=0&&a->wear>=0);
    assert(a->relief>=0&&a->relief<=.5f&&a->speed>=a->baseSpeed&&a->baseSpeed>=0);
    if(!who->id){
        who->id=a->id;who->birth=a->birth;who->epoch=scope->epoch;
    }else{
        assert(who->id==a->id&&who->birth==a->birth&&who->epoch==scope->epoch);
        assert(who->last+1==scope->tick);
    }
    who->last=scope->tick;
    const int bank=bank_at(current,a->x0,a->y0);
    const int firm=bank_firm(current,a->x0,a->y0,a->dry);
    const int bearing=a->contact>0,loaded=!!a->held.slot;
    const int relieved=bearing&&a->relief>0&&a->speed>a->baseSpeed;
    const double distance=hypot(a->x1-a->x0,a->y1-a->y0);
    assert(isfinite(distance)&&(!a->shadeKnown||a->shade>=0));
    v->actorTicks++;v->loaded+=loaded;v->openWater+=a->dry==0;
    v->edge+=a->edge>0;v->bearing+=bearing;v->loadedBearing+=bearing&&loaded;
    v->recovered+=relieved;v->distance+=distance;v->debit+=a->cost;v->wear+=a->wear;
    if(bearing)v->slip+=a->slip;
    if(a->shadeKnown)v->shade+=a->shade;
    else v->shadeMissing++;
    const int shaded=a->shadeKnown&&a->shade>0&&!bearing&&distance>0;
    v->shadeTravel+=shaded;v->shadeRuns+=shaded&&!who->shaded;
    v->wetShade+=shaded&&bank==0;v->firmShade+=shaded&&firm>0;
    who->shaded=shaded;

    int events=0;
    // The first wet sample consumes the departure, even if the entire
    // following window is inconclusive. Re-arm only on a new firm sample.
    if(!who->active&&!who->waitForBank&&bank==0){
        BankAnchor start=who->anchor;
        if(!start.bank)start.level=current->level;
        begin_trip(&who->route,tick,a,start);
        events|=TRIP_STARTED;who->active=1;v->entries++;
        if(!who->route.start.bank)v->unanchored++;
        else if(relieved){v->eligible++;events|=TRIP_MATCHABLE;}
    }
    if(who->active){
        const BankMap *map=who->route.start.level==current->level?current:frozen;
        assert(map&&map->level==who->route.start.level);
        if(trip_step(&who->route,map,tick,a,release,finalTick)){
            events|=TRIP_FINISHED;
            record_trip(v,&who->route);
            who->active=0;who->waitForBank=1;
        }
    }
    if(!who->active&&firm>0){
        who->anchor=(BankAnchor){scope->tick,firm,current->level,a->x0,a->y0};
        who->waitForBank=0;
    }
    return events;
}

// Check use once per bearing. Off comparisons retain demand for pressure
// and remove only the masked actor from the wear calculation.
static int audit_use(const LLFootingTick *tick,int omitted,double *wear){
    if(!tick||!tick->scope.complete||!wear||tick->pieces<0||tick->pieces>192||
       tick->count<0||tick->count>256||!!omitted!=!!tick->masked)return 0;
    double weight[192]={0},paying[192]={0},actual=0,assigned=0;
    int found=0;
    for(int i=0;i<tick->count;i++){
        const LLFootingActor *a=tick->actor+i;
        if(!(a->wear>=0))return 0;
        assigned+=a->wear;
        if(a->id==omitted){
            if(a->wear||a->relief||a->baseSpeed!=a->speed)return 0;
            found++;
        }
        for(int k=0;k<LL_FOOTING_FEET;k++){
            const LLFootingFoot *f=a->foot+k;
            if(!f->piece)continue;
            if(f->piece<1||f->piece>tick->pieces||f->peer<1||f->peer>tick->pieces||
               f->piece==f->peer||k/2+1==a->heldPair||!(f->support>0&&f->load>0))return 0;
            const LLFootingBearing *p=tick->bearing+f->piece-1,*q=tick->bearing+f->peer-1;
            if(p->peer!=f->peer||p->owner||q->owner||!linked(p,f->peer)||!linked(q,f->piece))return 0;
            weight[f->piece-1]+=f->load;
            if(a->id!=omitted)paying[f->piece-1]+=f->load;
        }
    }
    if(found!=!!omitted)return 0;
    for(int i=0;i<tick->pieces;i++){
        const LLFootingBearing *b=tick->bearing+i;
        if(b->reed.slot!=i+1||!(b->half>0&&b->width>0&&b->wear0>=0&&b->wear0<=1))return 0;
        if(!(fabs(b->demand-weight[i])<=2e-5*(1+weight[i])&&
             fabs(b->wearDemand-paying[i])<=2e-5*(1+paying[i])))return 0;
        // The reported debit is the change after float storage. A tiny
        // demand can round away completely on an already worn shaft.
        float target=.000018f*(b->wearDemand/(2.f*b->half*b->width));
        float stored=b->wear0+fminf(1.f-b->wear0,target);
        if(!(b->wear>=0&&b->wear<=1.-b->wear0&&b->wear==stored-b->wear0))return 0;
        actual+=b->wear;
    }
    if(!(fabs(assigned-actual)<=1e-9+2e-5*actual))return 0;
    *wear=actual;
    return 1;
}
