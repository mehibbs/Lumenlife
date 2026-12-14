#ifndef LL_FOOTING_STEP_H
#define LL_FOOTING_STEP_H

// One pre-movement sample, after passive drying and regrowth. New pickups,
// releases and turns become part of the next sample. No support data survives
// the tick in the context. Decisions and movement keep their original order.
_Static_assert(SHORE_FEET==8&&LL_FOOTING_FEET==8&&MAX==256&&MAT_MAX==192,"Footing observer bounds");
typedef struct {
    float dry[MAX];
    ShoreFootprint feet[MAX];
    ShoreFooting use[MAX];
    ShoreBearing load[MAT_MAX];
    float wearDemand[MAT_MAX];
    int omit;
} FootingSample;

static int footing_sample(FootingSample *sample){
    const LLMaterials *m=&s.materials;
    const LLFootingOmit *omit=footingOmit;
    sample->omit=-1;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(omit&&omit->scope.epoch==s.epoch&&s.tick-omit->scope.tick<LL_FOOTING_TICKS&&
           a->id==omit->id&&a->birth==omit->birth)sample->omit=i;
        float dry=frontier()?dryArea(a):(float)land(a->x,a->y);
        sample->dry[i]=dry;
        if(dry==0||dry==1){
            sample->feet[i]=(ShoreFootprint){a->id};
            continue;
        }
        ShoreLoadBody model;
        ShoreLoadPose pose;
        const LLFrond *held=a->holding?m->pieces+a->holding-1:NULL;
        if(!mat_body(a,&model)||!mat_balance_at(a,&model,dry,&pose)||
           !shore_footprint(&model,&pose,held,dry,sample->feet+i))return 0;
    }
    if(!shore_footing(m,sample->feet,s.n,1,sample->use,sample->load))return 0;
    for(int j=0;j<m->count;j++)sample->wearDemand[j]=sample->load[j].demand;
    if(sample->omit>=0){
        ShoreFooting *selected=sample->use+sample->omit;
        selected->relief=0;
        if(selected->contact>0){
            // Keep the shared pressure and grip for everybody's relief.
            // Recompute only the payable wear in the same serial order,
            // including the remaining-life cap, with the focal feet absent.
            ShoreFootprint *foot=sample->feet+sample->omit,saved=*foot;
            ShoreBearing paid[MAT_MAX];
            ShoreFooting scratch[MAX];
            *foot=(ShoreFootprint){saved.id};
            int ok=shore_footing(m,sample->feet,s.n,1,scratch,paid);
            *foot=saved;
            if(!ok)return 0;
            for(int j=0;j<m->count;j++){
                sample->load[j].wear=paid[j].wear;
                sample->wearDemand[j]=paid[j].demand;
            }
        }
    }
    return 1;
}

static void footing_capture(const FootingSample *sample,LLFootingTick *out){
    out->scope=(LLShoreScope){LL_FOOTING_ABI,activeContext->shore.rules,activeContext->seed,s.epoch,s.tick,1};
    out->count=s.n;out->pieces=s.materials.count;out->level=coast();
    out->masked=sample->omit>=0;
    for(int j=0;j<out->pieces;j++){
        const LLFrond *p=s.materials.pieces+j;
        const ShoreBearing *b=sample->load+j;
        LLFootingBearing *v=out->bearing+j;
        *v=(LLFootingBearing){{j+1,p->born},p->revision,p->grabTick,p->maker,p->placed,
            p->joined,p->owner,{p->links[0],p->links[1],p->links[2]},b->peer,
            {p->x,p->y,p->angle},p->half,p->width,p->wet,p->wear,b->strength,b->demand,sample->wearDemand[j]};
    }
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        const ShoreFootprint *f=sample->feet+i;
        const ShoreFooting *r=sample->use+i;
        LLFootingActor *v=out->actor+i;
        *v=(LLFootingActor){a->id,a->birth,legs(a)};
        if(a->holding){
            v->heldPair=activeContext->shore.pair[i];
            v->held=(LLShoreReed){a->holding,s.materials.pieces[a->holding-1].born};
        }
        v->x0=a->x;v->y0=a->y;v->angle=a->angle;v->radius=rBody(a);v->energy0=a->energy;
        v->dry=sample->dry[i];v->edge=.57f*(4*v->dry*(1-v->dry))*shoreBlend();
        v->weight=f->weight;v->support=f->support;v->balanceSlip=f->slip;
        v->contact=r->contact;v->slip=r->slip;v->relief=r->relief;
        for(int k=0;k<SHORE_FEET;k++){
            const ShoreSole *sole=f->foot+k;
            if(!sole->support)continue;
            int piece=r->piece[k];
            v->foot[k]=(LLFootingFoot){sole->x,sole->y,sole->support,
                f->weight*(sole->support/f->support),piece,piece?sample->load[piece-1].peer:0};
        }
    }
}

static void footing_move(void){
    FootingSample sample;
    if(!footing_sample(&sample)){
        if(shoreRecord)shoreRecord->scope.complete=0;
        for(int i=0;i<s.n;i++)move(s.life+i);
        return;
    }
    if(footingRecord)footing_capture(&sample,footingRecord);
    for(int i=0;i<s.n;i++)move_sample(s.life+i,sample.dry[i],sample.use+i);
    // Every shade calculation has already used the same pre-debit wear.
    // Charge once per shaft, before the ordinary haul and joint checks.
    for(int j=0;j<s.materials.count;j++){
        float wear=sample.load[j].wear;
        if(!wear)continue;
        LLFrond *p=s.materials.pieces+j;
        float prior=p->wear;
        p->wear=mat_unit(prior+wear);
        if(footingRecord)footingRecord->bearing[j].wear=p->wear-prior;
    }
    if(!footingRecord)return;
    for(int i=0;i<s.n;i++)if(i!=sample.omit){
        LLFootingActor *v=footingRecord->actor+i;
        for(int k=0;k<SHORE_FEET;k++)if(v->foot[k].piece){
            const LLFootingBearing *b=footingRecord->bearing+v->foot[k].piece-1;
            if(b->wearDemand>0)v->wear+=b->wear*(v->foot[k].load/b->wearDemand);
        }
    }
}
#endif
