#ifndef LL_TASTE_H
#define LL_TASTE_H

// Internal to the desktop engine after wild.h. The controller receives
// the original light signal. Composition affects only the solitary offer.
_Static_assert(FOOD==LL_FOOD_SLOTS && MAX==256 && LL_TASTE_UNITS==8 && LL_FOOD_UNITS==8,
               "Check the food frame and allocation range");
static const LLFoodCatalogue tasteMixed={
    LL_FOOD_VERSION,0,2,2,
    {{LL_TASTE_FLECK,900,1},{LL_TASTE_GRAIN,100,1}},
    {{LL_TASTE_WEST,500,500,1,{{LL_TASTE_FLECK,1000}}},
     {LL_TASTE_EAST,500,500,1,{{LL_TASTE_GRAIN,1000}}}}
};

// One optional observation on a disposable tick. Never part of a stamp.
static LLTasteTick *tasteRecord;

static void taste_init(LLContext *ctx){
    TasteState *state=&ctx->social.taste;
    if(ll_food_open(&state->book,ctx->seed,LL_RULE_TASTE,&tasteMixed))
        state->version=LL_TASTE_ABI;
}

static void taste_birth(Mote *a,Mote *parent){
    TasteState *state=&activeContext->social.taste;
    int inherited=parent?state->actors[slot(parent)].units:0;
    LLFoodAllocation gene;
    if(!ll_food_birth(&gene,LL_FOOD_YIELD_VERSION,activeContext->seed,s.epoch,
                      a->parent,a->id,inherited,0)){
        state->version=0;
        return;
    }
    state->actors[slot(a)]=(LLTasteActor){a->id,a->birth,gene.units,inherited,0,0,0,0};
}
static void taste_remove(int index,int last){
    LLTasteActor *actors=activeContext->social.taste.actors;
    if(index!=last)actors[index]=actors[last];
    actors[last]=(LLTasteActor){0};
}

static void taste_clear(int index){
    activeContext->social.taste.tags[index]=(LLFoodTag){0};
}
static void taste_arrive(int index){
    const Light *p=s.lights+index;
    TasteState *state=&activeContext->social.taste;
    if(p->type==2){
        state->tags[index]=(LLFoodTag){s.epoch,0,0};
        return;
    }
    LLFoodItem item;
    if(!ll_food_assign(&state->book,s.epoch,index+1,p->birth,
                       activeContext->shore.generation[index],p->x,p->y,&item)){
        state->version=0;
        return;
    }
    state->tags[index]=item.tag;
}

static LLTasteFood taste_food(const LLContext *ctx,int index){
    const TasteState *state=&ctx->social.taste;
    LLFoodTag tag=state->tags[index];
    const LLFoodProfile *profile=ll_food_profile(&state->book.table,tag.profile);
    return (LLTasteFood){index+1,ctx->state.lights[index].birth,ctx->shore.generation[index],
                         (int)tag.era,tag.profile,tag.source,profile?profile->partA:0};
}

// Ordinary is the actual tide_nutrition result. Recompute only its
// habitat-adjusted base for the ceiling, in native multiplication order.
static float taste_offer(Mote *a,int index,float gross,float ordinary){
    const Light *p=s.lights+index;
    TasteState *state=&activeContext->social.taste;
    LLTasteFood food=taste_food(activeContext,index);
    int units=state->actors[slot(a)].units;
    float h=elevation(p->x,p->y)-coast();
    float habitat=h< -24?1+.24f*night:h<=8?1.16f:h<=32?1.09f:.94f;
    float offered;
    if(!ll_food_offer(&offered,LL_FOOD_YIELD_VERSION,gross*habitat,ordinary,food.partA,units,.5f)){
        state->version=0;
        return 0;
    }
    if(tasteRecord){
        tasteRecord->meal[tasteRecord->meals]=(LLTasteMeal){
            food,a->id,a->birth,units,p->x,p->y,a->energy,ordinary,offered,0,0};
    }
    return offered;
}
static void taste_paid(Mote *a,int index,float value){
    TasteState *state=&activeContext->social.taste;
    LLTasteActor *actor=state->actors+slot(a);
    if(state->tags[index].profile==LL_TASTE_FLECK){
        actor->flecks++;
        actor->fleckEnergy+=value;
    }else{
        actor->grains++;
        actor->grainEnergy+=value;
    }
    if(tasteRecord){
        LLTasteMeal *meal=tasteRecord->meal+tasteRecord->meals++;
        meal->absorbed=value;
        meal->after=a->energy;
    }
    taste_clear(index);
}

static int taste_totals(int count,float energy){
    return count>=0 && energy>=0 && energy<=23.f*count && (count||!signbit(energy));
}
static int taste_actors_valid(const LLContext *ctx){
    const World *w=&ctx->state;
    const LLTasteActor *actors=ctx->social.taste.actors;
    static const LLTasteActor empty[MAX]={0};
    if(w->n<0||w->n>MAX||memcmp(actors+w->n,empty,(MAX-w->n)*sizeof *actors))return 0;
    for(int i=0;i<w->n;i++){
        const Mote *a=w->life+i;
        const LLTasteActor *row=actors+i;
        LLFoodAllocation expected;
        if(row->id!=a->id||row->birth!=a->birth||
           !ll_food_birth(&expected,LL_FOOD_YIELD_VERSION,ctx->seed,w->epoch,a->parent,a->id,
                          row->parentUnits,0)||row->units!=expected.units)return 0;
        if(!taste_totals(row->flecks,row->fleckEnergy)||!taste_totals(row->grains,row->grainEnergy)||
           row->flecks>a->meals||row->grains!=a->meals-row->flecks)return 0;
        if(a->parent)for(int j=0;j<w->n;j++){
            if(actors[j].id==a->parent&&actors[j].units!=row->parentUnits)return 0;
        }
    }
    return 1;
}

static int taste_lights_valid(const LLContext *ctx,int deep){
    const TasteState *state=&ctx->social.taste;
    const World *w=&ctx->state;
    for(int i=0;i<FOOD;i++){
        const Light *p=w->lights+i;
        LLFoodTag tag=state->tags[i];
        if(!p->type){
            if(tag.era||tag.source||tag.profile)return 0;
            continue;
        }
        if(tag.era>(uint)w->epoch||
           !ll_food_placement(tag.era,i+1,p->birth,ctx->shore.generation[i],p->x,p->y))return 0;
        if(p->type==2){
            if(tag.source||tag.profile)return 0;
            continue;
        }
        if(p->type!=1||!((tag.source==LL_TASTE_WEST&&tag.profile==LL_TASTE_FLECK)||
                         (tag.source==LL_TASTE_EAST&&tag.profile==LL_TASTE_GRAIN)))return 0;
        if(deep){
            // Both regional weights are identical for this immutable rule.
            // Check the key without substituting a moved light's position
            // for its origin. Validation never updates an allocation.
            LLFoodItem expected;
            if(!ll_food_assign(&state->book,tag.era,i+1,p->birth,ctx->shore.generation[i],0,0,&expected)||
               memcmp(&expected.tag,&tag,sizeof tag))return 0;
        }
    }
    return 1;
}

static int taste_valid(const LLContext *ctx,int deep){
    // Inspect disabled storage as bytes. Never access the inactive union
    // member. The social interpreter validates its own active bodies.
    static const byte zero[sizeof(SocialBody)*MAX]={0};
    const byte *storage=(const byte*)&ctx->social+offsetof(SocialState,bodies);
    if(ctx->social.enabled)return !ctx->shore.rules;
    if(ctx->shore.rules!=LL_RULE_TASTE)
        return !memcmp(storage,zero,deep?sizeof zero:sizeof(TasteState));
    const TasteState *state=&ctx->social.taste;
    if(state->version!=LL_TASTE_ABI||state->book.world.seed!=ctx->seed||
       state->book.world.version!=LL_FOOD_VERSION||state->book.world.rules!=LL_RULE_TASTE||
       memcmp(&state->book.table,&tasteMixed,sizeof tasteMixed))return 0;
    if(deep){
        LLFoodBook expected;
        if(!ll_food_open(&expected,ctx->seed,LL_RULE_TASTE,&tasteMixed)||
           memcmp(&expected,&state->book,sizeof expected)||
           memcmp(storage+sizeof *state,zero,sizeof zero-sizeof *state))return 0;
    }
    return taste_actors_valid(ctx)&&taste_lights_valid(ctx,deep);
}

#endif
