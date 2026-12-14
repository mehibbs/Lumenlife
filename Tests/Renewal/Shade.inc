// One fixed guest step at a time. Reconstruct the unshaded debit from
// the recorded movement cost, effort and discount on a byte-checked copy.
// Compute cover from every eligible reed, independently of the spatial grid.
static LLContext testStep,passive;
static LLMaterials prior;
static LLFootingTick motion;
static LLShoreTick charges;
static FILE *shade;
typedef struct {float value;int piece;} Winner;
static float cover(const LLFrond *p,float x,float y){
    if(p->owner||d2(x,y,p->x,p->y)>sq(72.f))return 0;
    return mat_shade(mat_separation(x,y,p),p->width,p->wet,mat_degree(p),p->wear);
}
static float discount(float cost,float fraction){return cost-cost*(1-fraction);}
static void fixed_step(int id,int piece,int peer,int gap){
    activeContext=&testStep;
    Mote *who=actor(id);
    assert(who);
    const int index=slot(who);
    const int n=s.n;
    prior=s.materials;
    memset(&motion,0,sizeof motion);
    shore_clear_record(&charges);
    footingRecord=&motion;
    shoreRecord=&charges;
    ll_step(&testStep,1);
    footingRecord=NULL;
    shoreRecord=NULL;
    assert(!memcmp(&sea,&testStep,sizeof sea));
    assert(charges.efforts==n&&charges.effort[index].id==id);
    const LLFootingActor *step=motion.actor+index;
    const LLShoreEffort *effort=charges.effort+index;
    const float cost=step->cost-(effort->grip+effort->carry)+step->shade;
    assert(step->shadeKnown&&cost>0&&!step->died);
    // Movement follows weather, then each actor can grip before paying.
    // Haul, release and breaks happen later and must not affect this cost.
    s.materials=prior;
    materials_begin();
    for(int i=0;i<=index;i++){
        const LLShoreEffort *a=charges.effort+i;
        if(a->piece)s.materials.pieces[a->piece-1].owner=a->id;
    }
    Winner all={0},off={0},old={0};
    const LLFrond *q=passive.state.materials.pieces+peer-1;
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        const float high=cover(p,step->x1,step->y1);
        if(high>all.value)all=(Winner){high,i+1};
        if(i+1==piece)continue;
        if(high>off.value)off=(Winner){high,i+1};
        const float priorHigh=!gap&&i+1==peer?cover(q,step->x1,step->y1):high;
        if(priorHigh>old.value)old=(Winner){priorHigh,i+1};
    }
    assert(fabsf(discount(cost,all.value)-step->shade)<1.e-7f);
    const LLRenewalShade *b=benefit(id,piece);
    const LLFrond *p=s.materials.pieces+piece-1;
    if(gap){
        assert(p->owner==id&&!link_to(p,peer)&&!b);
        assert(all.piece==peer&&step->shade>0);
    }else{
        assert(b&&b->raw==step->shade&&b->x==step->x1&&b->y==step->y1&&all.piece==piece);
        // At its actual pre-pull centre the released piece would be
        // outside the native shade search, even before checking its pose.
        assert(d2(step->x1,step->y1,p->priorX,p->priorY)>sq(72.f));
        assert(!q->owner&&!link_to(q,piece)&&q->born==s.materials.pieces[peer-1].born);
        if(sea.seed==71012)assert(off.value==0&&old.value==0);
        if(sea.seed==71003)assert(off.piece==8&&old.piece==8);
    }
    const float disabled=discount(cost,off.value),earlier=discount(cost,old.value);
    fprintf(shade,"%u,%d,%d,%d,%d,%.9g,%.9g,%d,%.9g,%.9g,%.9g,%d,%.9g,%d,%.9g,%.9g,%.9g\n",
        sea.seed,s.tick,id,piece,peer,step->x1,step->y1,all.piece,cost,step->shade,b?b->increment:0,
        off.piece,disabled,old.piece,earlier,step->shade-disabled,step->shade-earlier);
    activeContext=&sea;
}

// Allow weather to act on the standing partner without the new link or
// its wear reduction. No alternative decisions or supply are simulated.
static void age_partner(int peer,int release){
    int tick=s.tick;
    if(tick<release)return;
    const LLFrond *actual=s.materials.pieces+peer-1;
    activeContext=&passive;
    s.tick=tick;
    if(!((tick+peer-1)%HZ))materials_begin();
    const LLFrond *q=s.materials.pieces+peer-1;
    assert(q->born==actual->born&&q->revision==actual->revision&&q->x==actual->x&&q->y==actual->y);
    assert(actual->grabTick<release&&actual->fixed==release&&mat_degree(q)+1==mat_degree(actual));
    activeContext=&sea;
}
