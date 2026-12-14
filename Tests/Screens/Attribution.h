#pragma once
// Test-only bookkeeping on copies. No state, event or control is added
// to the game. Clear the release history at the start of each run.
typedef struct {
    int epoch,tick,piece,born,revision,grab,holder,cause;
    LLShorePose lift,loose;
} ScreenRelease;
typedef struct {
    unsigned seed,rules;
    int epoch,first,expires;
    LLFlowMask key;
    LLShorePose loose;
} ScreenPair;
enum {
    SCREEN_ACTIVE, SCREEN_HORIZON, SCREEN_GAP, SCREEN_ERA, SCREEN_EXPIRY,
    SCREEN_LIGHT, SCREEN_REGRIP, SCREEN_MATERIAL, SCREEN_EATEN
};
typedef struct {
    int masked,stop,reason; // stop is the first tick with no intervention
} ScreenWindow;
typedef struct {
    int tick,eater,expiry,lost,sweep;
    float x,y,absorbed;
} ScreenIntake;

static int screen_same_pose(LLShorePose a,LLShorePose b){
    return a.x==b.x&&a.y==b.y&&a.angle==b.angle;
}
static int screen_same_light(LLShoreLight l,const LLFlowMask *key){
    return l.slot==key->light&&l.born==key->birth&&l.generation==key->generation;
}
static int screen_live(const LLContext *ctx,const LLFlowMask *key){
    if(key->light<1||key->light>FOOD||!key->generation)return 0;
    const Light *p=ctx->state.lights+key->light-1;
    return p->type==1&&p->birth==key->birth&&ctx->shore.generation[key->light-1]==key->generation;
}

// Capture the last release, even for a grip too short to increment the
// placement revision. A previous maker is not necessarily the last mover.
static void screen_releases(ScreenRelease *history,const LLContext *ctx,const LLShoreTick *tick){
    const LLShoreScope *scope=&tick->scope;
    assert(scope->complete&&scope->tick==ctx->state.tick&&scope->epoch==ctx->state.epoch);
    assert(scope->seed==ctx->seed&&scope->rules==ll_rules(ctx));
    for(int i=0;i<tick->hauls;i++){
        const LLShoreHaul *h=tick->haul+i;
        if(h->release==LL_SHORE_HELD)continue;
        int piece=h->reed.slot;
        assert(piece>=1&&piece<=ctx->state.materials.count);
        const LLFrond *p=ctx->state.materials.pieces+piece-1;
        assert(!p->owner&&p->born==h->reed.born&&p->revision==h->revision);
        assert(p->grabTick>0&&p->grabTick<=scope->tick&&h->holder>0);
        history[piece-1]=(ScreenRelease){scope->epoch,scope->tick,piece,p->born,p->revision,
            p->grabTick,h->holder,h->release,{p->liftX,p->liftY,p->liftAngle},h->after};
    }
}
static int screen_mover(const ScreenPair *pair,const ScreenRelease *r){
    const LLFlowMask *key=&pair->key;
    if(r->epoch!=pair->epoch||r->piece!=key->piece||r->born!=key->born||
       r->revision!=key->revision||r->grab!=key->grabTick||r->tick<r->grab||
       r->tick>=pair->first||r->cause<LL_SHORE_RELEASE_GRIP||r->cause>LL_SHORE_RELEASE_DISABLED||
       !screen_same_pose(r->loose,pair->loose)||screen_same_pose(r->lift,r->loose))return 0;
    return r->holder;
}

static int screen_material(const LLContext *ctx,const ScreenPair *pair){
    const LLFlowMask *key=&pair->key;
    if(key->piece<1||key->piece>ctx->state.materials.count)return SCREEN_MATERIAL;
    const LLFrond *p=ctx->state.materials.pieces+key->piece-1;
    if(p->born!=key->born)return SCREEN_MATERIAL;
    if(p->owner||p->grabTick!=key->grabTick)return SCREEN_REGRIP;
    if(p->revision!=key->revision||p->wear>=1||
       !screen_same_pose(pair->loose,(LLShorePose){p->x,p->y,p->angle}))return SCREEN_MATERIAL;
    return SCREEN_ACTIVE;
}

// Call immediately before stepping the comparison copy. Conditions use
// only this arm's past. A post-drift meal or regrip ends the mask on the
// NEXT tick. Never restart on a later release or slot reuse.
static int screen_mask(const ScreenPair *pair,const LLContext *ctx,const ScreenIntake *intake,
                       ScreenWindow *w){
    if(w->reason)return 0;
    const LLFlowMask *key=&pair->key;
    int t=ctx->state.tick+1;
    if(intake->lost||t!=pair->first+w->masked||ctx->seed!=pair->seed||ll_rules(ctx)!=pair->rules)
        w->reason=SCREEN_GAP;
    else if(w->masked==LL_SHORE_OUTCOME_TICKS)w->reason=SCREEN_HORIZON;
    else if(ctx->state.epoch!=pair->epoch)w->reason=SCREEN_ERA;
    else if(intake->tick)w->reason=SCREEN_EATEN;
    else if(t>=pair->expires)w->reason=SCREEN_EXPIRY;
    else if(!screen_live(ctx,key))w->reason=SCREEN_LIGHT;
    else w->reason=screen_material(ctx,pair);
    if(w->reason){w->stop=t;return 0;}
    w->masked++;
    return 1;
}

// Observe terminal status separately from mask eligibility. A later
// sweep flags interrupted attribution but does not erase an actual meal.
static void screen_intake(ScreenIntake *out,const ScreenPair *pair,const LLContext *ctx,
                          const LLShoreTick *tick){
    if(out->tick||out->expiry||out->lost)return;
    int t=ctx->state.tick;
    const LLFlowMask *key=&pair->key;
    if(!tick->scope.complete||tick->scope.epoch!=pair->epoch||tick->scope.tick!=t||
       tick->scope.seed!=pair->seed||tick->scope.rules!=pair->rules){out->lost=t;return;}
    for(int i=0;i<tick->meals;i++){
        const LLShoreMeal *m=tick->meal+i;
        if(!screen_same_light(m->light,key))continue;
        assert(t<pair->expires&&m->eater>0&&m->absorbed>=0);
        out->tick=t;out->eater=m->eater;out->absorbed=m->absorbed;out->x=m->x;out->y=m->y;
        return;
    }
    if(t==pair->expires){out->expiry=t;return;}
    if(!screen_live(ctx,key)){out->lost=t;return;}
    for(int i=0;i<tick->effects;i++){
        if(!out->sweep&&screen_same_light(tick->effect[i].light,key))out->sweep=t;
    }
}
static int screen_guest(const ScreenIntake *out,int mover){
    return mover>0&&out->tick&&out->eater>0&&out->eater!=mover&&out->absorbed>0;
}
