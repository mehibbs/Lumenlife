// Include after the unmodified bridge. The two binaries use distinct builds.
#pragma once
#ifdef NDEBUG
#error Native field checks require assertions
#endif

enum { PEOPLE=4096, LAST_TICK=28800 };
static const int fixture[][2]={{71001,4800},{71013,7900},{71038,9600}};
static int checkpoint(int t){
    return t==1920 || t==9600 || t==11520 || t==LAST_TICK;
}
static int pin(unsigned seed,int t,int last){
    if(t==last || checkpoint(t))return 1;
    if(seed==71013)return t==7863 || t==7864;
    if(seed!=71038)return 0;
    const int grips[]={3854,3992,4665,5303,5505};
    for(int i=0;i<5;i++)if(t==grips[i]-1 || t==grips[i])return 1;
    return 0;
}
static FILE *table(const char *name,const char *header){
    FILE *file=NULL;
    assert(!fopen_s(&file,name,"wb") && file);
    assert(fprintf(file,"%s\n",header)>0);
    return file;
}
static void finish(FILE *file){
    assert(!ferror(file) && !fclose(file));
}
#define PIN_KEYS "seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,births,deaths,serial,grips"
static void hashes(FILE *out,LLContext *ctx){
    LLShoreHashes h;
    const World *w=&ctx->state;
    assert(ll_valid(ctx) && ll_shore_hashes(ctx,&h) && w->serial==w->n+w->deaths);
    assert(!w->handControl && !w->materials.controls);
    fprintf(out,"%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d",
        ctx->seed,ll_rules(ctx),w->tick,ll_hash(ctx),ll_tide_hash(ctx),ll_social_hash(ctx),
        h.rules,h.body,h.lights,w->rng,w->epoch,w->n,w->births,w->deaths,w->serial,w->materials.grips);
}

static int same_physics(const LLContext *left,const LLContext *right){
    return !memcmp(&left->state,&right->state,sizeof(World)) &&
           !memcmp(&left->tide,&right->tide,sizeof(Tide));
}
static int same_receipts(const LLShoreTick *a,const LLShoreTick *b){
    if(a->scope.seed!=b->scope.seed || a->scope.epoch!=b->scope.epoch ||
       a->scope.version!=LL_SHORE_ABI || b->scope.version!=LL_SHORE_ABI ||
       a->scope.tick!=b->scope.tick || !a->scope.complete || !b->scope.complete ||
       a->blocked!=b->blocked || a->unresolved!=b->unresolved)return 0;
#define SAME(count,values) (a->count==b->count && !memcmp(a->values,b->values,a->count*sizeof *a->values))
    return SAME(mouths,mouth) && SAME(meals,meal) && SAME(hauls,haul) &&
           SAME(effects,effect) && SAME(efforts,effort);
#undef SAME
}
