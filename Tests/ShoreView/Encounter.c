// Test-only displacement-off copy. Check the frozen identity before undoing
// just the two coordinates written by the resolver, as in ShoreCore/Compare.
#include <assert.h>
#include "../../LumenCore/LumenCore.c"

int observer_rebind(void *copy,int id,int pair,LLShoreGrip *out)
{
    LLContext *ctx=(LLContext*)copy;
    for(int i=0;i<ctx->state.n;i++)if(ctx->state.life[i].id==id){
        ctx->shore.pair[i]=(unsigned char)pair;
        return ll_valid(copy)&&ll_shore_grip(copy,id,out);
    }
    return 0;
}

int observer_single(const void *source,LLShoreLight id,float *x,float *y)
{
    const LLContext *ctx=(const LLContext*)source;
    const int i=id.slot-1;
    if(i<0||i>=FOOD)return 0;
    const Light *p=&ctx->state.lights[i];
    if(p->type!=1||p->birth!=id.born||ctx->shore.generation[i]!=id.generation)return 0;
    *x=p->x;*y=p->y;
    return 1;
}

void observer_without(void *copy,const void *source,const LLShoreEffect *effect)
{
    assert(source!=copy&&ll_rules(source)==LL_RULE_WORKING_SHORE_V1);
    LLContext *ctx=(LLContext*)copy;
    memcpy(ctx,source,sizeof *ctx);
    const int i=effect->light.slot-1;
    assert(i>=0&&i<FOOD);
    Light *p=&ctx->state.lights[i];
    assert(p->type==1&&p->birth==effect->light.born&&ctx->shore.generation[i]==effect->light.generation);
    assert(p->x==effect->toX&&p->y==effect->toY);
    p->x=effect->fromX;p->y=effect->fromY;
}
