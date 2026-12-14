// Attach the same incoming position and completed cost observations to
// rule 100 and rule 103, without sampling hypothetical support in either.
#pragma once
static void capture_control(void){
    taps.rng=s.rng;
    if(footing_rule(activeContext->shore.rules)||!footingRecord)return;
    LLFootingTick *out=footingRecord;
    out->scope=(LLShoreScope){LL_FOOTING_ABI,activeContext->shore.rules,activeContext->seed,s.epoch,s.tick,1};
    out->count=s.n;out->pieces=0;out->level=coast();out->masked=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        LLFootingActor *v=out->actor+i;
        *v=(LLFootingActor){a->id,a->birth,legs(a)};
        if(a->holding){
            v->heldPair=activeContext->shore.pair[i];
            v->held=(LLShoreReed){a->holding,s.materials.pieces[a->holding-1].born};
        }
        v->x0=a->x;v->y0=a->y;v->angle=a->angle;v->radius=rBody(a);v->energy0=a->energy;
        v->dry=frontier()?dryArea(a):(float)land(a->x,a->y);
        v->edge=.57f*(4*v->dry*(1-v->dry))*shoreBlend();
    }
}
