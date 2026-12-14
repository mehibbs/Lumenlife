// A primary comparison is always made from the exact observed state
// immediately before drift. Copies never become the travelling sea.
#pragma once
static LLContext priorWorld,together,without;
static LLShoreTick taken[2];
static LLFlowTick movement[2];
static TickAudit receipt[2],savedReceipt;
static byte savedLab[sizeof lab];
static FILE *trace;

static void freeze_prior(void){
    // Keep unused slots zero while avoiding a full capacity copy per tick.
    const int n=sea.state.n,old=priorWorld.state.n;
    if(old>n)memset(priorWorld.state.life+n,0,(old-n)*sizeof(Mote));
    memcpy(&priorWorld,&sea,offsetof(World,life)+n*sizeof(Mote));
    size_t offset=offsetof(World,lights);
    memcpy((byte*)&priorWorld+offset,(const byte*)&sea+offset,sizeof sea-offset);
}
static int same_light(LLShoreLight a,LLShoreLight b){
    return a.slot==b.slot&&a.born==b.born&&a.generation==b.generation;
}
static int in_prior(int id){
    for(int i=0;i<priorWorld.state.n;i++)if(priorWorld.state.life[i].id==id)return 1;
    return 0;
}
static void record_target(int arm,const LLFlowOmit *mask){
    const TickAudit *r=receipt+arm;
    const LLFlowTick *frame=movement+arm;
    const LLShoreTick *shore=taken+arm;
    const LLContext *ctx=arm?&without:&together;
    int i=mask->light.slot-1,expiry=(mask->light.born/HZ+87)*HZ;
    const Light *l=r->incoming+i;
    int present=l->type==1&&r->generations[i]==mask->light.generation&&l->birth==mask->light.born;
    int expired=!present&&r->tick==expiry,issue=r->epoch!=mask->scope.epoch?1:0;
    float x=present?l->x:0,y=present?l->y:0;
    int other=0;
    for(int j=0;j<frame->count;j++){
        const LLFlowPath *p=frame->move+j;
        if(!same_light(p->light,mask->light))continue;
        assert(present);
        x=p->x1;y=p->y1;
        other=p->reed.slot&&p->reed.slot!=mask->reed.slot?p->reed.slot:0;
        if(other)issue|=2;
        if(p->contenders>1||p->limit)issue|=4;
    }
    int eater=0;
    float energy=0;
    for(int j=0;j<shore->meals;j++){
        const LLShoreMeal *m=shore->meal+j;
        if(!same_light(m->light,mask->light))continue;
        assert(!eater&&m->x==x&&m->y==y);
        eater=m->eater;energy=m->absorbed;
    }
    // An event after feeding cannot have prevented that tick's intake.
    if(!eater&&present){
        for(int j=0;j<shore->effects;j++)if(same_light(shore->effect[j].light,mask->light))issue|=8;
        const LLFrond *p=ctx->state.materials.pieces+mask->reed.slot-1;
        if(p->owner||p->born!=mask->reed.born||p->revision!=mask->revision||p->grabTick!=mask->grabTick)issue|=16;
    }
    if(!present&&!expired)issue|=32;
    fprintf(trace,",%.9g,%.9g,%d,%.9g,%d,%d,%d,%d,%d",x,y,eater,energy,eater&&in_prior(eater),
        expired,!present&&!expired,issue,other);
}
static void replay_target(const LLFlowTick *observed,const LLFlowPath *p,int once){
    const LLFlowOmit omit={observed->scope,p->light,p->reed,p->revision,p->grabTick};
    int begin=omit.scope.tick;
    assert(priorWorld.state.tick==begin-1&&priorWorld.state.epoch==omit.scope.epoch);
    memcpy(savedLab,&lab,sizeof lab);savedReceipt=audit;
    float savedNight=night;
    together=without=priorWorld;
    int active=1;
    for(int dt=0;dt<96&&begin+dt<=DURATION;dt++){
        reset_audit();
        assert(ll_flow_step(&together,movement,taken));
        receipt[0]=audit;
        reset_audit();
        if(active)assert(ll_flow_masked_step(&without,&omit,movement+1,taken+1));
        else assert(ll_flow_step(&without,movement+1,taken+1));
        receipt[1]=audit;
        for(int k=0;k<2;k++)assert(movement[k].scope.complete&&taken[k].scope.complete&&
            movement[k].scope.tick==begin+dt&&taken[k].scope.tick==begin+dt);
        if(!dt){
            assert(movement[1].masked&&same_supply(receipt,receipt+1));
            assert(!memcmp(&together,&sea,sizeof sea)&&receipt[0].rng==receipt[1].rng);
            assert(!memcmp(receipt[0].incoming,receipt[1].incoming,sizeof audit.incoming));
            assert(!memcmp(receipt[0].generations,receipt[1].generations,sizeof audit.generations));
            assert(movement[0].count==movement[1].count);
            int selected=0;
            for(int j=0;j<movement[0].count;j++){
                const LLFlowPath *a=movement[0].move+j,*b=movement[1].move+j;
                if(!same_light(a->light,p->light))assert(!memcmp(a,b,sizeof *a));
                else{
                    assert(!memcmp(a,p,sizeof *a)&&same_light(b->light,p->light)&&b->reed.slot!=p->reed.slot);
                    assert(a->freeX==b->freeX&&a->freeY==b->freeY&&a->x0==b->x0&&a->y0==b->y0);
                    selected++;
                }
            }
            assert(selected==1);
        }
        fprintf(trace,"%d,%d,%u,%d,%d,%d,%d,%d",begin,p->light.slot,p->light.generation,once,
            begin+dt,movement[1].masked,same_supply(receipt,receipt+1),together.state.rng==without.state.rng);
        record_target(0,&omit);record_target(1,&omit);fputc('\n',trace);
        // A released binding cannot become the original obstacle again.
        const LLFrond *q=without.state.materials.pieces+omit.reed.slot-1;
        const int i=omit.light.slot-1;
        active=active&&!once&&movement[1].masked&&without.state.epoch==omit.scope.epoch&&
            q->born==omit.reed.born&&!q->owner&&q->revision==omit.revision&&q->grabTick==omit.grabTick&&
            without.state.lights[i].type==1&&without.shore.generation[i]==omit.light.generation;
    }
    assert(ll_valid(&together)&&ll_valid(&without));
    memcpy(&lab,savedLab,sizeof lab);audit=savedReceipt;night=savedNight;activeContext=&sea;
}
