// One native 5.0 context holds the animal policies, physiology and materials.
#include "../Source/ThirdParty/Lumen/LumenCore.h"
#ifdef _WIN32
#include <xmmintrin.h>
// Some rendering threads flush subnormals. Match WebAssembly for fading
// signals and neural traces. Restore the caller's control word on exit.
static unsigned int ll_fp_begin(void){
    unsigned int saved=_mm_getcsr();
    _mm_setcsr((saved&~0xe040u)|0x1f80u);
    return saved;
}
static void ll_fp_end(unsigned int saved){_mm_setcsr(saved);}
#else
static unsigned int ll_fp_begin(void){return 0;}
static void ll_fp_end(unsigned int saved){(void)saved;}
#endif
#define LL_DESKTOP 1
#include "../Source/ThirdParty/Lumen/LumeInquiry.h"
#include "../Source/ThirdParty/Lumen/LumeSocial.h"
#include "../Source/ThirdParty/Lumen/LumeShore.h"
#include "../Source/ThirdParty/Lumen/LumeBlueprint.h"
#include "../Source/ThirdParty/Lumen/LumeFlow.h"
#include "../Source/ThirdParty/Lumen/LumeFooting.h"
#include "../Source/ThirdParty/Lumen/LumeRenewal.h"
#include "../Source/ThirdParty/Lumen/LumeFaces.h"
static LL6Trial *watch6;
// Set only while advancing a private observer copy. No observer pointers
// or encounter records are stored in a world or any rewind checkpoint.
static LLFaceHistory *watchFaces;
static LLFootingTick *footingRecord;
static const LLFootingOmit *footingOmit;
static LLRenewalTick *renewalRecord;
static int renewalBypass;
static void ll_face_event(int kind,int actor,int peer,float one,float two);
#include "Core/engine.c"
_Static_assert(sizeof(World)<3000000,"5.0 replay footprint");
_Static_assert(sizeof(Mote)<11000,"5.0 per-body footprint");
unsigned int ll_size(void){return (unsigned int)sizeof(LLContext);}
unsigned int ll_state_size(void){return (unsigned int)sizeof(World);}
static void ll_begin(void *ctx,unsigned int seed,int wild,uint rules){
    activeContext=(LLContext*)ctx;
    // init clears World. Clear the rest in one pass, including the alignment
    // gap after terrain, so recycled and fresh checkpoint storage agree.
    memset((byte*)ctx+sizeof(World),0,sizeof(LLContext)-sizeof(World));
    activeContext->tide.wild=wild;
    activeContext->shore.rules=rules;
    activeContext->seed=seed;
    if(rules==LL_RULE_TASTE)taste_init(activeContext);
    if(blueprint_rule(rules)){
        activeContext->blueprint.version=LL_BLUEPRINT_ABI;
        activeContext->blueprint.rules=rules;
    }
    unsigned int saved=ll_fp_begin();init(seed,30);ll_fp_end(saved);
}
void ll_init(void *ctx,unsigned int seed){ll_begin(ctx,seed,0,0);}
void ll_init_shore(void *ctx,unsigned int seed){ll_begin(ctx,seed,0,0);activeContext->livingShore=1;}
void ll_init_wild(void *ctx,unsigned int seed){ll_begin(ctx,seed,1,0);activeContext->livingShore=1;}
void ll_init_social(void *ctx,unsigned int seed){
    ll_init_wild(ctx,seed);
    // Founders have neither prior encounters nor any learned response to
    // recognition. The world and its random streams start exactly as before.
    activeContext->social.enabled=1;
}
int ll_init_rules(void *ctx,unsigned int seed,unsigned int rules){
    if(!ctx)return 0;
    switch(rules){
        case LL_RULE_REFERENCE: ll_init(ctx,seed);break;
        case LL_RULE_SHORE: ll_init_shore(ctx,seed);break;
        case LL_RULE_WILD: ll_init_wild(ctx,seed);break;
        case LL_RULE_SOCIAL: ll_init_social(ctx,seed);break;
        case LL_RULE_WORKING_SHORE_V1:
        case LL_RULE_WORKING_SHORE_V2:
        case LL_RULE_SHORE_FIXED:
        case LL_RULE_SHORE_MARKER:
        case LL_RULE_FLOW:
        case LL_RULE_FOOTING:
        case LL_RULE_FOOTING_FLOW:
        case LL_RULE_FLOW_UNTOUCHED:
        case LL_RULE_FLOW_CURRENT:
        case LL_RULE_RENEWAL:
        case LL_RULE_BLUEPRINT:
        case LL_RULE_BLUEPRINT_FIXED:
        case LL_RULE_BLUEPRINT_MARKER:
        case LL_RULE_TASTE:
            ll_begin(ctx,seed,1,rules);activeContext->livingShore=1;break;
        default: return 0;
    }
    return 1;
}
unsigned int ll_rules(const void *ctx){
    const LLContext *c=ctx;
    if(!c||c->state.epoch<1||!blueprint_valid(c)||!taste_valid(c,0))return LL_RULE_UNKNOWN;
    if(shore_rule(c->shore.rules)&&c->livingShore==1&&
       c->tide.wild==1&&!c->social.enabled)return c->shore.rules;
    if(!shore_disabled(&c->shore))return LL_RULE_UNKNOWN;
    // Each legacy option requires the preceding one.
    int shore=c->livingShore,wild=c->tide.wild,social=c->social.enabled;
    if(social<0||social>wild||wild>shore||shore>1)return LL_RULE_UNKNOWN;
    if(social)return LL_RULE_SOCIAL;
    if(wild)return LL_RULE_WILD;
    return shore?LL_RULE_SHORE:LL_RULE_REFERENCE;
}
static uint shore_hash_add(uint h,const void *data,usize size){
    const byte *p=data;
    for(usize i=0;i<size;i++)h=(h^p[i])*16777619u;
    return h;
}
static uint shore_hash(const void *data,usize size){
    return shore_hash_add(2166136261u,data,size);
}
int ll_taste_hash(const void *ctx,unsigned int *out){
    if(!out)return 0;
    *out=0;
    const LLContext *c=ctx;
    uint rules=ll_rules(c);
    if(!rules||!taste_valid(c,1))return 0;
    if(rules==LL_RULE_TASTE)*out=shore_hash(&c->social.taste,sizeof(TasteState));
    return 1;
}
int ll_taste_frame(const void *ctx,LLTasteFrame *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    const LLContext *c=ctx;
    if(ll_rules(c)!=LL_RULE_TASTE)return 0;
    out->version=LL_TASTE_ABI;
    out->seed=c->seed;
    out->rules=LL_RULE_TASTE;
    out->tick=c->state.tick;
    out->epoch=c->state.epoch;
    out->count=c->state.n;
    memcpy(out->actors,c->social.taste.actors,out->count*sizeof(LLTasteActor));
    for(int i=0;i<FOOD;i++)if(c->state.lights[i].type)
        out->food[out->numFood++]=taste_food(c,i);
    return 1;
}
int ll_blueprint_hash(const void *ctx,unsigned int *out){
    if(!out)return 0;
    *out=0;
    uint rules=ll_rules(ctx);
    if(blueprint_rule(rules)){
        const BlueprintState *b=&((const LLContext*)ctx)->blueprint;
        *out=shore_hash(b,sizeof *b);
    }
    return rules!=LL_RULE_UNKNOWN;
}
int ll_blueprint_birth(const void *ctx,int id,LLBlueprintBirth *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    uint rules=ll_rules(ctx);
    if(id<1||!blueprint_rule(rules))return 0;
    const LLContext *c=ctx;
    for(int i=0;i<c->state.n;i++){
        const Mote *a=c->state.life+i;
        if(a->id!=id)continue;
        const BlueprintGene *g=c->blueprint.gene+i;
        int operation=!a->parent?LL_BLUEPRINT_FOUNDER:g->delta?LL_BLUEPRINT_CHANGE:LL_BLUEPRINT_COPY;
        *out=(LLBlueprintBirth){LL_BLUEPRINT_ABI,rules,c->seed,c->state.epoch,id,a->birth,a->parent,
            g->origin,g->parentOrigin,operation,blueprint_key(c,a),
            g->inherited,g->delta,g->units,blueprint_applied(c,i)};
        return 1;
    }
    return 0;
}
int ll_shore_hashes(const void *ctx,LLShoreHashes *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    uint rules=ll_rules(ctx);
    if(shore_rule(rules)){
        const ShoreState *state=&((const LLContext*)ctx)->shore;
        out->rules=shore_hash(&state->rules,sizeof state->rules);
        out->body=shore_hash(state->pair,sizeof state->pair);
        if(shore_v2(rules))out->body=shore_hash_add(out->body,state->bias,sizeof state->bias);
        out->lights=shore_hash(state->generation,sizeof state->generation);
    }
    return rules!=LL_RULE_UNKNOWN;
}
static void shore_clear_record(LLShoreTick *out){
    out->scope=(LLShoreScope){0};
    out->mouths=out->meals=out->hauls=out->effects=out->blocked=out->unresolved=out->efforts=0;
}
// Check a new world's native bindings and geometry before stepping, even
// on the raw path. A bad instruction must never fall back to a v1 hand.
static int ll_advance_checked(void *ctx,uint rules,int ticks){
    if(!rules)return 0;
    activeContext=ctx;
    uint fp=ll_fp_begin();
    int ok=!blueprint_rule(rules)||(ticks<=2000000000-s.tick&&materials_valid()&&shore_valid());
    if(ok&&rules==LL_RULE_TASTE)ok=taste_lights_valid(activeContext,1);
    if(ok)advance(ticks);
    ll_fp_end(fp);
    return ok;
}
int ll_shore_step(void *ctx,LLShoreTick *out){
    if(!out||shoreRecord)return 0;
    shore_clear_record(out);
    uint rules=ll_rules(ctx);
    if(!shore_rule(rules))return 0;
    shoreRecord=out;
    out->scope.complete=1;
    int advanced=ll_advance_checked(ctx,rules,1);
    shoreRecord=NULL;
    if(!advanced){shore_clear_record(out);return 0;}
    out->scope=(LLShoreScope){LL_SHORE_ABI,rules,activeContext->seed,
        s.epoch,s.tick,out->scope.complete};
    return 1;
}
int ll_taste_step(void *copy,LLTasteTick *out,LLShoreTick *shore){
    if(!out||tasteRecord||shoreRecord||blueprintProbe||flowRecord||footingRecord||
       renewalRecord||watch6||watchFaces)return 0;
    out->scope=(LLShoreScope){0};
    out->meals=0;
    if(shore)shore_clear_record(shore);
    if(ll_rules(copy)!=LL_RULE_TASTE)return 0;
    LLContext *previous=activeContext;
    tasteRecord=out;
    int ok=shore?ll_shore_step(copy,shore):ll_advance_checked(copy,LL_RULE_TASTE,1);
    tasteRecord=NULL;
    if(ok){
        int complete=activeContext->social.taste.version==LL_TASTE_ABI&&
                     (!shore||(shore->scope.complete&&shore->meals==out->meals));
        out->scope=(LLShoreScope){LL_TASTE_ABI,LL_RULE_TASTE,activeContext->seed,s.epoch,s.tick,complete};
    }
    activeContext=previous;
    return ok;
}
static int flow_begin(void *ctx,LLFlowTick *out,LLShoreTick *shore){
    if(flowRecord||shoreRecord)return 0;
    if(shore)shore_clear_record(shore);
    if(!out)return 0;
    memset(out,0,offsetof(LLFlowTick,move));
    return flow_rule(ll_rules(ctx));
}
static int flow_advance(void *ctx,const LLFlowOmit *omit,LLFlowTick *out,LLShoreTick *shore){
    flowRecord=out;
    flowOmit=omit;
    if(shore)ll_shore_step(ctx,shore);
    else ll_step(ctx,1);
    flowOmit=NULL;
    flowRecord=NULL;
    return 1;
}
int ll_flow_step(void *ctx,LLFlowTick *out,LLShoreTick *shore){
    if(!flow_begin(ctx,out,shore))return 0;
    return flow_advance(ctx,NULL,out,shore);
}
int ll_flow_masked_step(void *copy,const LLFlowOmit *omit,LLFlowTick *out,LLShoreTick *shore){
    if(!flow_begin(copy,out,shore)||!omit)return 0;
    const LLContext *c=copy;
    const LLShoreScope *scope=&omit->scope;
    if(c->shore.rules!=LL_RULE_FLOW||scope->rules!=LL_RULE_FLOW||scope->version!=LL_FLOW_ABI||
       scope->complete!=1||scope->seed!=c->seed||scope->epoch!=c->state.epoch||
       scope->tick<1||scope->tick>2000000000||scope->tick-1>c->state.tick||
       omit->light.slot<1||omit->light.slot>FOOD||!omit->light.generation||
       omit->light.born<0||omit->light.born>scope->tick||omit->reed.slot<1||omit->reed.slot>MAT_MAX||
       omit->reed.born<0||omit->reed.born>scope->tick||omit->revision<0||omit->grabTick<0||
       omit->grabTick>scope->tick)return 0;
    return flow_advance(copy,omit,out,shore);
}
static int footing_advance(void *ctx,const LLFootingOmit *omit,int masked,
                           LLFootingTick *out,LLShoreTick *shore){
    if(footingRecord||flowRecord||shoreRecord)return 0;
    if(shore)shore_clear_record(shore);
    if(!out)return 0;
    memset(out,0,offsetof(LLFootingTick,actor));
    uint rules=ll_rules(ctx);
    if(!footing_rule(rules))return 0;
    const LLContext *c=ctx;
    if(masked){
        if(!omit||omit->id<1)return 0;
        const LLShoreScope *scope=&omit->scope;
        if(scope->version!=LL_FOOTING_ABI||scope->complete!=1||scope->rules!=rules||
           scope->seed!=c->seed||scope->epoch!=c->state.epoch||scope->tick<1||
           scope->tick>2000000000||scope->tick-1>c->state.tick||
           omit->birth< -24*HZ||omit->birth>scope->tick)return 0;
    }
    footingRecord=out;
    footingOmit=omit;
    if(shore)ll_shore_step(ctx,shore);
    else ll_step(ctx,1);
    footingOmit=NULL;
    footingRecord=NULL;
    return 1;
}
int ll_footing_step(void *ctx,LLFootingTick *out,LLShoreTick *shore){
    return footing_advance(ctx,NULL,0,out,shore);
}
int ll_footing_masked_step(void *copy,const LLFootingOmit *omit,LLFootingTick *out,LLShoreTick *shore){
    return footing_advance(copy,omit,1,out,shore);
}
static int renewal_advance(void *ctx,LLRenewalTick *out,int bypass){
    if(!out||renewalRecord||footingRecord||flowRecord||shoreRecord)return 0;
    memset(out,0,offsetof(LLRenewalTick,release));
    uint rules=ll_rules(ctx);
    if(rules!=LL_RULE_WILD&&rules!=LL_RULE_SOCIAL&&!shore_rule(rules))return 0;
    if(bypass&&rules!=LL_RULE_RENEWAL)return 0;
    renewalRecord=out;
    renewalBypass=bypass;
    out->scope.complete=1;
    int advanced=ll_advance_checked(ctx,rules,1);
    renewalBypass=0;
    renewalRecord=NULL;
    if(!advanced){out->scope.complete=0;return 0;}
    out->scope=(LLShoreScope){LL_RENEWAL_ABI,rules,activeContext->seed,s.epoch,s.tick,out->scope.complete};
    return 1;
}
int ll_renewal_step(void *ctx,LLRenewalTick *out){
    return renewal_advance(ctx,out,0);
}
int ll_renewal_bypass_step(void *copy,LLRenewalTick *out){
    return renewal_advance(copy,out,1);
}
// Reach and power are the child's actual, immutable palm traits. The
// origin fields instead describe the parent and cannot stand in for them.
static LLShoreBirth shore_entry(const LLContext *c,int i){
    const Mote *a=c->state.life+i;
    LLShoreBirth entry={LL_SHORE_BODY_ABI,a->reach,a->power};
    if(shore_v2(c->shore.rules)){
        entry.hasBias=1;
        entry.bias=c->shore.bias[i];
        if(c->shore.rules!=LL_RULE_SHORE_FIXED){
            entry.mutationKey=shore_birth_key(c,a);
            entry.mutation=shore_mutation(entry.mutationKey,a->parent);
        }
    }
    return entry;
}
// Re-evaluate the completed pose for observation. Movement used the same
// model at the beginning of the step, before separation and the haul.
static int shore_project(Mote *a,const ShoreLoadBody *model,LLShoreBody *out){
    ShoreLoadPose pose;
    if(!mat_balance(a,model,&pose))return 0;
    out->appliedBias=mat_bias(a);
    out->supportCount=pose.supportPairs;
    out->support=pose.support;out->slip=pose.slip;out->tilt=pose.tilt;
    out->load=pose.load;out->propulsion=a->holding?pose.propulsion:1.f;
    for(int i=0;i<model->pairs;i++){
        const ShoreLoadPair *hand=model->pair+i;
        const ShoreLoadFoot *foot=pose.foot+i;
        LLShorePair *p=out->pair+i;
        p->capacity=hand->share;p->span=hand->span;p->power=hand->strength;
        p->targetX=hand->targetX;p->targetY=hand->targetY;p->pickupRadius=hand->pickupRadius;
        for(int j=0;j<2;j++){
            if(i+1==out->grip.activePair){
                p->contact[j]=LL_SHORE_GRASP;
                p->x[j]=out->grip.loadedX;p->y[j]=out->grip.loadedY;
                continue;
            }
            float side=j?-foot->side:foot->side;
            p->x[j]=model->x+model->radius*(foot->forward*model->fx-side*model->fy);
            p->y[j]=model->y+model->radius*(foot->forward*model->fy+side*model->fx);
            p->support[j]=.5f*foot->support;p->stroke[j]=.5f*foot->stroke;
            p->contact[j]=foot->support>=foot->stroke?LL_SHORE_FOOT:LL_SHORE_PADDLE;
        }
    }
    out->poseValid=1;
    return 1;
}
static int shore_read(void *ctx,int id,LLShoreGrip *out,LLShoreBody *body){
    LLContext *c=ctx;
    uint rules=ll_rules(c);
    if(!shore_rule(rules)||id<=0||c->state.n<1||c->state.n>MAX)return 0;
    LLContext *saved=activeContext;
    activeContext=ctx;
    uint fp=ll_fp_begin();
    for(int i=0;i<s.n;i++)if(s.life[i].id==id){
        ShoreBodyPose p;
        Mote *a=s.life+i;
        int key=c->shore.pair[i];
        if(!key&&(a->holding||!shore_v2(rules)))break;
        if(!(c->shore.bias[i]>=-1&&c->shore.bias[i]<=1)||
           !shore_body_pose(a,key?key:SHORE_FRONT_PAIR,&p))break;
        ShoreLoadBody model;
        float hx=p.map.targetX,hy=p.map.targetY;
        if(shore_v2(rules)){
            if(!mat_body(a,&model))break;
            hx=key?model.pair[key-1].targetX:0;
            hy=key?model.pair[key-1].targetY:0;
        }
        *out=(LLShoreGrip){id,a->birth,p.map.pairs,key,p.activePair,
            {p.piece,p.born},hx,hy,p.x,p.y,p.offset,p.slipX,p.slipY};
        if(body){
            body->scope=(LLShoreScope){LL_SHORE_BODY_ABI,rules,c->seed,s.epoch,s.tick,1};
            body->birth=shore_entry(c,i);
            body->radius=p.map.radius;
            body->x=a->x;body->y=a->y;body->angle=a->angle;
            body->growth=mn(1,(float)(s.tick-a->birth)/maturity(a));
            if(shore_v2(rules)&&!shore_project(a,&model,body))memset(body,0,sizeof *body);
        }
        break;
    }
    ll_fp_end(fp);
    activeContext=saved;
    return out->id==id;
}
int ll_shore_grip(void *ctx,int id,LLShoreGrip *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    return shore_read(ctx,id,out,NULL);
}
int ll_shore_body(void *ctx,int id,LLShoreBody *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    return shore_read(ctx,id,&out->grip,out);
}

static int blueprint_readable(uint rules){
    return rules==LL_RULE_WORKING_SHORE_V1||blueprint_rule(rules);
}
static LLShoreScope blueprint_scope(void){
    return (LLShoreScope){LL_BLUEPRINT_ABI,activeContext->shore.rules,activeContext->seed,s.epoch,s.tick,1};
}
// Use the native heading approximation for both attachments and shaft axes.
// Never install a hypothetical reach or instruction on the live actor.
static int blueprint_pose(const Mote *a,const ShoreBodyMap *map,const LLBlueprintSwap *swap,
                          LLBlueprintBody *out){
    float reach=swap&&swap->kind==LL_BLUEPRINT_REACH?swap->value:a->reach;
    float d=swap&&swap->kind==LL_BLUEPRINT_GROWTH?swap->value:blueprint_d(a);
    LLGrowthTip tip;
    if(!blueprint_tip(a,map,reach,d,&tip))return 0;
    float fx=cs(a->angle),fy=sn(a->angle),hip=map->hip[0].forward;
    *out=(LLBlueprintBody){blueprint_scope(),a->id,a->birth,maturity((Mote*)a),map->pairs,1,1,
        a->x,a->y,a->angle,fx,fy,map->radius,blueprint_stage(a),hip,
        a->x+map->radius*hip*fx,a->y+map->radius*hip*fy,reach,a->power,d,
        tip.scale,tip.extension,tip.pickupRadius,tip.targetX,tip.targetY};
    return 1;
}
int ll_blueprint_body(void *ctx,int id,LLBlueprintBody *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    const LLContext *c=ctx;
    if(id<1||!blueprint_readable(ll_rules(c))||c->state.n<1||c->state.n>MAX)return 0;
    LLContext *saved=activeContext;
    activeContext=ctx;
    uint fp=ll_fp_begin();
    for(int i=0;i<s.n;i++)if(s.life[i].id==id){
        ShoreBodyPose pose;
        if(c->shore.pair[i]==1&&shore_body_pose(s.life+i,1,&pose))
            blueprint_pose(s.life+i,&pose.map,NULL,out);
        break;
    }
    ll_fp_end(fp);
    activeContext=saved;
    return out->id==id;
}

static int blueprint_candidate(const Mote *a,const ShoreBodyMap *map,const LLBlueprintSwap *swap,
                               LLBlueprintTest *test){
    LLBlueprintBody *b=&test->body;
    if(!blueprint_pose(a,map,swap,b))return 0;
    if(!a->holding&&a->grip>.15f&&!(s.materials.controls&MAT_NO_GRIP)){
        float dx,dy;
        test->winner=1+mat_nearest_at(a,b->targetX,b->targetY,b->pickupRadius,&dx,&dy);
    }
    return 1;
}
static void blueprint_gap(LLBlueprintTest *test,const LLBlueprintPickup *p){
    const LLBlueprintShaft *shaft=&p->shaft;
    const LLBlueprintBody *body=&test->body;
    float dx=shaft->x-body->targetX,dy=shaft->y-body->targetY;
    float offset=limit(-dx*shaft->fx-dy*shaft->fy,-shaft->half,shaft->half);
    float distance2=sq(dx+offset*shaft->fx)+sq(dy+offset*shaft->fy);
    test->offset=offset;
    test->nearestX=shaft->x+offset*shaft->fx;
    test->nearestY=shaft->y+offset*shaft->fy;
    test->distance=root(distance2);
    test->gap=test->distance-body->pickupRadius;
    test->reachable=distance2<sq(body->pickupRadius);
    test->centreEligible=sq(dx)+sq(dy)<=sq(body->pickupRadius+shaft->half);
    test->eligible=test->reachable&&test->centreEligible&&!shaft->owner&&!p->holding&&!p->disabled&&p->grip>.15f;
}
// Called by materials_drag, after earlier actors have had their chance,
// before this hand can acquire ownership or move the centre of its body.
static void blueprint_measure(const Mote *a){
    LLBlueprintPickup *p=blueprintProbe->out;
    const LLBlueprintSwap *swap=blueprintProbe->swap;
    ShoreBodyMap map;
    if(activeContext->shore.pair[a-s.life]!=1||!shore_body_map(a,1,&map)||
       !blueprint_candidate(a,&map,NULL,&p->actual)||
       (swap&&!blueprint_candidate(a,&map,swap,&p->comparison))){
        p->scope.complete=0;
        return;
    }
    p->observed=1;p->compared=swap!=NULL;p->grip=a->grip;p->holding=a->holding;
    p->disabled=!!(s.materials.controls&MAT_NO_GRIP);
    int slotNumber=blueprintProbe->reed?blueprintProbe->reed:p->actual.winner;
    if(!slotNumber||slotNumber>s.materials.count)return;
    const LLFrond *r=s.materials.pieces+slotNumber-1;
    p->shaft=(LLBlueprintShaft){{slotNumber,r->born},r->revision,r->owner,r->grabTick,
        r->x,r->y,r->angle,cs(r->angle),sn(r->angle),r->half,r->width};
    blueprint_gap(&p->actual,p);
    if(swap)blueprint_gap(&p->comparison,p);
}
int ll_blueprint_step(void *copy,int id,int reed,const LLBlueprintSwap *swap,
                      LLBlueprintPickup *out,LLShoreTick *shore){
    if(blueprintProbe||shoreRecord||flowRecord||footingRecord||renewalRecord||watch6||watchFaces)return 0;
    if(shore)shore_clear_record(shore);
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(id<1||reed<0||reed>MAT_MAX||!blueprint_readable(ll_rules(copy)))return 0;
    if(swap&&!((swap->kind==LL_BLUEPRINT_REACH&&swap->value>=.03f&&swap->value<=.97f)||
               (swap->kind==LL_BLUEPRINT_GROWTH&&swap->value>=-.125f&&swap->value<=.125f)))return 0;
    LLContext *previous=activeContext;
    activeContext=copy;
    uint fp=ll_fp_begin();
    int accepted=s.tick<2000000000&&valid();
    if(accepted){
        BlueprintProbe probe={out,reed,swap};
        blueprintProbe=&probe;
        out->id=id;out->scope.complete=1;
        if(shore)accepted=ll_shore_step(copy,shore);
        else step();
        blueprintProbe=NULL;
        int complete=out->scope.complete&&(!shore||shore->scope.complete)&&out->picked==out->actual.winner;
        out->scope=blueprint_scope();
        out->scope.complete=complete;
    }
    ll_fp_end(fp);
    activeContext=previous;
    return accepted;
}
int ll_shore_light(const void *ctx,int slot,LLShoreLight *key,float *x,float *y){
    if(key)*key=(LLShoreLight){0};
    if(x)*x=0;
    if(y)*y=0;
    if(!key||!x||!y||slot<1||slot>FOOD||!shore_rule(ll_rules(ctx)))return 0;
    const LLContext *c=ctx;
    const Light *p=c->state.lights+slot-1;
    if(p->type!=1||!shore_light_valid(c,slot-1))return 0;
    *key=(LLShoreLight){slot,p->birth,c->shore.generation[slot-1]};
    *x=p->x;*y=p->y;
    return 1;
}
int ll_shore_undo(void *ctx,const LLShoreEffect *e,int tick){
    LLContext *c=ctx;
    LLShoreLight key;
    float x,y;
    if(!c||!e||tick<=0||tick!=c->state.tick||
       !ll_shore_light(c,e->light.slot,&key,&x,&y)||
       key.born!=e->light.born||key.generation!=e->light.generation||
       x!=e->toX||y!=e->toY||!(e->fromX>=0&&e->fromX<=W&&e->fromY>=0&&e->fromY<=H))return 0;
    double dx=(double)x-e->fromX,dy=(double)y-e->fromY;
    if((!dx&&!dy)||dx*dx+dy*dy>4.)return 0;
    LLShoreGrip grip;
    if(c->state.n<1||c->state.n>MAX||!ll_shore_grip(c,e->holder,&grip)||
       !grip.activePair||grip.activePair!=e->pair||grip.reed.slot!=e->reed.slot||
       grip.reed.born!=e->reed.born||c->state.materials.pieces[grip.reed.slot-1].revision!=e->revision)return 0;
    Light *p=c->state.lights+key.slot-1;
    p->x=e->fromX;p->y=e->fromY;
    return 1;
}
int ll_is_social(const void *ctx){
    const LLContext *c=ctx;
    return c&&!c->shore.rules&&c->social.enabled==1;
}
unsigned int ll_social_hash(const void *ctx){
    if(!ll_is_social(ctx))return 0;
    const byte *p=(const byte*)&((const LLContext*)ctx)->social;
    uint h=2166136261u;
    for(usize i=0;i<sizeof(SocialState);i++)h=(h^p[i])*16777619u;
    return h;
}
int ll_social(const void *ctx,int id,LLSocialView *out){
    if(!out)return 0;
    memset(out,0,sizeof *out);
    if(!ll_is_social(ctx)||id<1)return 0;
    const LLContext *c=ctx;
    for(int i=0;i<c->state.n;i++){
        const Mote *a=c->state.life+i;
        if(a->id!=id)continue;
        const SocialBody *b=c->social.bodies+i;
        out->version=LL_SOCIAL_ABI;out->seed=c->seed;
        out->epoch=c->state.epoch;out->tick=c->state.tick;out->id=id;
        out->decision=b->decision;out->neighbour=b->neighbour;
        memcpy(out->input,b->input,sizeof out->input);
        memcpy(out->drive,b->drive,sizeof out->drive);
        memcpy(out->preference,a->probs,sizeof out->preference);
        for(int k=0;k<LL_SOCIAL_SLOTS;k++)if(b->peers[k].id)out->peers[out->count++]=b->peers[k];
        return 1;
    }
    return 0;
}
void ll_step(void *ctx,int ticks){
    ll_advance_checked(ctx,ll_rules(ctx),ticks);
}
const LLMaterials *ll_materials(const void *ctx){return &((const LLContext*)ctx)->state.materials;}
int ll_tick(const void *ctx){return ((const LLContext*)ctx)->state.tick;}
int ll_nudge(void *ctx,int kind,float x,float y){
    if(!ll_rules(ctx))return 0;
    activeContext=(LLContext*)ctx;
    unsigned int saved=ll_fp_begin();
    int accepted=influence(kind,x,y);
    if(accepted&&kind==3&&activeContext->shore.rules==LL_RULE_TASTE)
        for(int i=0;i<FOOD;i++)if(!s.lights[i].type)taste_clear(i);
    ll_fp_end(saved);
    return accepted;
}
int ll_valid(void *ctx){if(!ctx)return 0;activeContext=(LLContext*)ctx;return valid();}
const unsigned char *ll_bytes(const void *ctx){return (const unsigned char*)&((const LLContext*)ctx)->state;}
unsigned int ll_hash(const void *ctx){
    const byte *p=ll_bytes(ctx); uint h=2166136261u;
    for(usize i=0;i<sizeof(World);i++)h=(h^p[i])*16777619u;
    return h;
}
void ll_map(const void *ctx,unsigned char *height){memcpy(height,((const LLContext*)ctx)->terrain,GW*GH);}
unsigned int ll_tide_hash(const void *ctx){
    const Tide *t=&((const LLContext*)ctx)->tide;
    if(!t->wild)return 0;
    const byte *p=(const byte*)t; uint h=2166136261u;
    for(usize i=0;i<sizeof(Tide);i++)h=(h^p[i])*16777619u;
    return h;
}
int ll_mind(const void *ctx,int id,LLMind *out){
    // Never run a second inference or switch the active simulation.
    const World *world=&((const LLContext*)ctx)->state;
    for(int i=0;i<world->n;i++){
        const Mote *a=&world->life[i];
        if(a->id!=id || !a->neural[0])continue;
        out->tick=a->think-6;
        memcpy(out->inputs,a->input[0],sizeof out->inputs);
        memcpy(out->previous,a->input[0]+IN,sizeof out->previous);
        memcpy(out->hidden,a->hidden,sizeof out->hidden);
        for(int j=0;j<MOT;j++)
            memcpy(out->motorWeights[j],a->brain[j]+IN,sizeof out->motorWeights[j]);
        out->error=a->probs[4];
        out->change=a->neural[2];
        return 1;
    }
    return 0;
}
// The first eight hand readings are stored by palm_decide. Its remaining
// inputs came from constants, fixed traits and that same decision's tape.
// Never resense the scene, sample the policy or use this tick's energy.
static void copy_hand_decision(const Mote *actor, LLDecision *out) {
    enum { bias = 8, energy, reach, power, memoryStart };
    const LLPalm *hand = &actor->palm;
    for (int axis = 0; axis < PALM_AXES; ++axis)
        memcpy(out->palm[axis], hand->policy[axis], sizeof out->palm[axis]);
    out->handDecisions = hand->decisions;
    if (!hand->decisions)
        return;

    memcpy(out->handInputs, hand->local, sizeof hand->local);
    out->handInputs[bias] = 1;
    out->handInputs[energy] = out->inputs[LL_SENSOR_ENERGY];
    out->handInputs[reach] = 2 * actor->reach - 1;
    out->handInputs[power] = 2 * actor->power - 1;
    memcpy(out->handInputs + memoryStart, actor->memory, sizeof actor->memory);
    out->grip = actor->grip;
    out->gripPreference = hand->now;
    out->gripPrior = hand->atBirth;
}

int ll_decision(const void *ctx, int id, LLDecision *out) {
    const LLContext *context = ctx;
    if (!context || !out || id < 1 || !context->tide.wild || context->shore.rules ||
        context->social.enabled)
        return 0;
    const World *world = &context->state;
    for (int slot = 0; slot < world->n; ++slot) {
        const Mote *actor = &world->life[slot];
        if (actor->id != id)
            continue;
        memset(out, 0, sizeof *out);
        out->id = id;
        out->ordinal = (int)actor->neural[LL_NEURAL_DECISIONS];
        if (!out->ordinal)
            return 1;

        out->tick = actor->think - LL_BRAIN_DECISION_TICKS;
        const float *incoming = actor->input[LL_BRAIN_NEWEST];
        memcpy(out->inputs, incoming, sizeof out->inputs);
        memcpy(out->previous, incoming + IN, sizeof out->previous);
        memcpy(out->memory, actor->memory, sizeof out->memory);
        memcpy(out->hidden, actor->hidden, sizeof out->hidden);
        memcpy(out->motors, actor->brain, sizeof out->motors);
        memcpy(out->critic, actor->value, sizeof out->critic);
        memcpy(out->prior, actor->prior, sizeof out->prior);
        memcpy(out->preference, actor->probs, sizeof out->preference);
        memcpy(out->command, actor->motor, sizeof out->command);
        out->error = actor->probs[LL_BRAIN_ERROR];
        out->change = actor->neural[LL_NEURAL_HIDDEN_CHANGE];
        out->reward = actor->neural[LL_NEURAL_LAST_REWARD];
        out->baseline = actor->probs[LL_BRAIN_BASELINE];

        unsigned int saved = ll_fp_begin();
        for (int cell = 0; cell < HID; ++cell)
            out->leak[cell] = leak(cell);
        copy_hand_decision(actor, out);
        ll_fp_end(saved);
        return 1;
    }
    return 0;
}

void ll_view(void *ctx,LLPicture *out){
    activeContext=(LLContext*)ctx;
    out->materials=s.materials;
    const Tide *t=&activeContext->tide;
    out->wild=t->wild;out->numBeats=t->count;out->numRemains=t->falls;
    for(int i=0;i<t->count;i++)out->beats[i]=t->beats[(t->head+LL_BEATS-t->count+i)%LL_BEATS];
    for(int i=0;i<t->falls;i++)out->remains[i]=t->fall[i].body;
    out->tick=s.tick;out->count=s.n;out->firstLanding=s.firstLand;
    out->pioneer=activeContext->pioneer;out->seed=activeContext->seed;
    out->level=level();out->daylight=daylight();out->generation=s.record;
    out->births=s.births;out->deaths=s.deaths;out->lessons=s.lessons;out->epoch=s.epoch;
    for(int i=0;i<K;i++)out->lineage[i]=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        LLActor *b=out->actors+i;
        b->id=a->id;b->parent=a->parent;b->clan=a->clan;b->gen=a->gen;b->pairs=legs(a);
        b->decisions=(int)a->neural[0];b->walking=a->walking;b->birthTick=a->birth;
        b->children=a->kids;b->meals=a->meals;b->gifts=a->gifts;b->lessons=a->lessons;
        b->x=a->x;b->y=a->y;b->vx=a->vx;b->vy=a->vy;b->angle=a->angle;
        float age=(s.tick-a->birth)/16.f;
        b->radius=(11.25f+13.5f*a->gene[2])*(.65f+.35f*limit(age/(23+13*a->gene[2]),0,1));
        // Use the collision radius throughout this world, including before the
        // crossing. This keeps bodies from popping smaller at the first step.
        if(activeContext->livingShore)b->radius=rBody(a);
        b->holding=a->holding;b->handDecisions=a->palm.decisions;
        b->grip=a->grip;b->assist=a->assist;b->reach=a->reach;b->power=a->power;
        b->originReach=a->originReach;b->originPower=a->originPower;
        b->handLearn=a->palm.distance;b->handInherited=a->palm.retained;
        b->handNow=a->palm.now;b->handBirth=a->palm.atBirth;
        b->energy=a->energy;b->signal=a->calls[3];b->ground=a->stance;
        b->stride=a->walkCycle;b->flash=a->flash;b->hue=a->hue;
        memcpy(b->gene,a->gene,sizeof b->gene);memcpy(b->motor,a->motor,sizeof b->motor);
        memcpy(b->memory,a->memory,sizeof b->memory);memcpy(b->prob,a->probs,sizeof b->prob);
        memcpy(b->prior,a->prior,sizeof b->prior);
        b->trailCount=a->trailN<12?a->trailN:12;
        for(int j=0;j<b->trailCount;j++)memcpy(b->trail[j],a->trail[(a->trailN-1-j)%PATH],2*sizeof(float));
        out->lineage[b->clan]++;
        const TideBody *v=&t->bodies[i];
        b->fang=v->genes[TIDE_FANG];b->plate=v->genes[TIDE_PLATE];
        b->veil=v->genes[TIDE_VEIL];b->burst=v->genes[TIDE_BURST];b->rot=v->genes[TIDE_ROT];
        b->juvenile=tide_juvenile(a);
        b->raids=a->raids;b->pursuits=v->pursuits;b->scavenges=v->scavenges;
        b->gathered=v->gathered;b->stolen=v->stolen;b->recycled=v->recycled;
    }
    out->numFood=0;
    for(int i=0;i<FOOD;i++)if(s.lights[i].type){
        LLMote *p=&out->food[out->numFood++];p->x=s.lights[i].x;p->y=s.lights[i].y;p->kind=s.lights[i].type;
    }
}

#include "History.inc"
#include "Inquiry.inc"
#include "Faces.inc"
