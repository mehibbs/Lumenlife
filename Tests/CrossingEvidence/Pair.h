// Replay from one pre-entry state, retaining the traveller's pressure
// and removing only that actor's edge relief and share of use wear.
#pragma once
static LLContext bookmark,pathWorld[2];
static LLFootingTick stepFrame[2];
static LLShoreTick sideShore;
static TickInputs stepInputs[2],savedInputs;
static byte savedLab[sizeof lab];
static int matched,verified;
static Journey expected[MAX_IDS];
static int slot_of(const LLFootingTick *f,int id,int birth){
    for(int i=0;i<f->count;i++)if(f->actor[i].id==id&&f->actor[i].birth==birth)return i;
    return -1;
}
static int common_supplies(void){
    const TickInputs *a=stepInputs,*b=a+1;
    return a->n==b->n&&a->offers==b->offers&&
        !memcmp(a->arrival,b->arrival,a->n*sizeof a->arrival[0]);
}
static void check_entry(int index){
    const LLFootingTick *a=stepFrame,*b=a+1;
    assert(a->count==b->count&&a->pieces==b->pieces&&a->level==b->level);
    assert(stepInputs[0].rng==stepInputs[1].rng&&common_supplies());
    for(int i=0;i<a->pieces;i++)
        assert(!memcmp(a->bearing+i,b->bearing+i,offsetof(LLFootingBearing,wearDemand)));
    for(int i=0;i<a->count;i++){
        const LLFootingActor *p=a->actor+i,*q=b->actor+i;
        assert(!memcmp(p,q,offsetof(LLFootingActor,relief))&&!memcmp(p->foot,q->foot,sizeof p->foot));
        if(i!=index){assert(p->relief==q->relief);continue;}
        assert(p->relief>0&&p->baseSpeed==q->baseSpeed&&p->speed>q->speed);
        assert(!q->relief&&!q->wear&&q->baseSpeed==q->speed);
        assert(!memcmp(stepInputs[0].motor+i,stepInputs[1].motor+i,sizeof stepInputs[0].motor[0]));
    }
}
static int changed_surface(void){
    const LLFootingTick *a=stepFrame,*b=a+1;
    if(a->level!=b->level||a->pieces!=b->pieces)return 1;
    for(int i=0;i<a->pieces;i++)
        if(memcmp(a->bearing+i,b->bearing+i,offsetof(LLFootingBearing,strength)))return 1;
    return 0;
}
static void pair_trial(const Journey *observed,const BankMap *map,const LLFootingActor *a,
                       const Departure *history,FILE *out){
    assert(!expected[a->id].id&&matched<TRIP_SAMPLE);
    const LLFootingOmit omit={observed->scope,a->id,a->birth};
    const int t=omit.scope.tick;
    int priorSteps=t-1-bookmark.state.tick;
    assert(priorSteps>=0&&priorSteps<TRIP_LIMIT);
    memcpy(savedLab,&lab,sizeof lab);savedInputs=taps;float savedNight=night;
    pathWorld[0]=bookmark;
    if(priorSteps)ll_step(pathWorld,priorSteps);
    pathWorld[1]=pathWorld[0];
    assert(pathWorld[0].state.tick==t-1&&pathWorld[0].state.epoch==omit.scope.epoch);
    uint prior=ll_hash(pathWorld),priorTide=ll_tide_hash(pathWorld);
    Journey trip[2]={0};
    int motor=0,surface=0,supply=0,rng=0;
    double signal[2]={0};
    for(int j=0;j<TRIP_LIMIT&&t+j<=DURATION;j++){
        int index[2];
        for(int k=0;k<2;k++){
            LLFootingTick *f=stepFrame+k;
            LLContext *ctx=pathWorld+k;
            if(k&&ctx->state.epoch==omit.scope.epoch)
                assert(ll_footing_masked_step(ctx,&omit,f,&sideShore));
            else assert(ll_footing_step(ctx,f,&sideShore));
            assert(f->scope.complete&&sideShore.scope.complete&&f->scope.tick==t+j);
            double debit;
            assert(audit_use(f,f->masked?omit.id:0,&debit));
            stepInputs[k]=taps;
            index[k]=slot_of(f,omit.id,omit.birth);
            if(!j){
                assert(index[k]>=0&&f->masked==k);
                begin_trip(trip+k,f,f->actor+index[k],observed->start);
                if(!k)assert(!memcmp(ctx,&sea,sizeof sea));
            }
            if(trip[k].end)continue;
            const LLFootingActor *row=index[k]<0?NULL:f->actor+index[k];
            if(row&&k)assert(f->masked);
            int old=trip[k].steps;
            trip_step(trip+k,map,f,row,history,t+j==DURATION);
            if(trip[k].steps!=old)signal[k]+=taps.signal[index[k]];
        }
        if(!j)check_entry(index[0]);
        if(!supply&&!common_supplies())supply=t+j;
        if(!rng&&pathWorld[0].state.rng!=pathWorld[1].state.rng)rng=t+j;
        if(!surface&&changed_surface())surface=t+j;
        if(!motor&&index[0]>=0&&index[1]>=0&&memcmp(stepInputs[0].motor+index[0],
            stepInputs[1].motor+index[1],sizeof stepInputs[0].motor[0]))motor=t+j;
        if(trip[0].end&&trip[1].end)break;
    }
    assert(trip[0].end&&trip[1].end&&ll_valid(pathWorld)&&ll_valid(pathWorld+1));
    memcpy(&lab,savedLab,sizeof lab);taps=savedInputs;night=savedNight;activeContext=&sea;
    expected[a->id]=trip[0];
    matched++;
    const Journey *on=trip,*off=trip+1;
    int first=0;
    for(int i=0;i<LL_FOOTING_FEET;i++)if(a->foot[i].piece){first=i;break;}
    const LLFootingFoot *f=a->foot+first;
    const LLFootingBearing *b=sample.bearing+f->piece-1,*q=sample.bearing+f->peer-1;
    fprintf(out,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%.9g,%.9g,%d,%d,%.9g,%.9g,%.9g,",
        sea.seed,sea.shore.rules,omit.scope.epoch,t,a->id,a->birth,on->start.tick,on->start.bank,on->start.level,
        prior,priorTide,ll_hash(&sea),ll_tide_hash(&sea),a->x0,a->y0,a->held.slot,a->held.born,f->x,f->y,f->load);
    fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,",
        b->reed.slot,b->reed.born,b->revision,b->grabTick,b->joined,b->maker,
        q->reed.slot,q->reed.born,q->revision,q->grabTick,q->joined,q->maker,
        a->contact,a->baseSpeed,a->speed,a->relief);
    for(int k=0;k<2;k++){
        const Journey *p=trip+k;
        fprintf(out,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.9g,%.9g,",
            p->end,p->exitBank,p->flags,p->turned,p->steps,p->wet,p->wetRelief,p->bearing,p->span,p->guest,
            p->cost,signal[k],p->shade,p->wear,p->distance,p->slip,p->energy0,p->energy1);
    }
    fprintf(out,"%d,%d,%d,%d,%d\n",motor,surface,rng,supply,guest_benefit(on,off,!supply));
}
