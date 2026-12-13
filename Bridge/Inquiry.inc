// Observations are scoped to one tick on the supplied copy. The pointer is
// never stored in a checkpoint and is cleared before returning to the caller.
LL6Layout ll6_layout(void){
    return (LL6Layout){LL6_ABI,sizeof(LL6Layout),sizeof(LLContext),sizeof(LL6Trial),
        IN,HID,(1<<HID)-1,MOT,PALM_INPUTS,PALM_AXES,HZ,6};
}
int ll6_start(const void *ctx,const LLHistory *h,LL6Trial *out,LL6Key key,int omit){
    const LLContext *c=ctx;
    if(!c||!h||!out||omit<0||omit>LL6_BOTH||key.seed!=c->seed||key.shore!=c->livingShore||
       key.epoch<=0||key.pupil<1||key.teacher<1||key.pupil==key.teacher||
       h->tick!=c->state.tick||h->tick>=key.tick||h->epoch!=c->state.epoch||
       key.sequence<=h->total||key.tick>2000000000-LL6_POST)return 0;
    memset(out,0,sizeof *out);
    out->key=key;out->omit=omit;
    return 1;
}
int ll6_step(void *copy,LLHistory *h,LL6Trial *q){
    LLContext *c=copy;
    if(!c||!h||!q||watch6||c->seed!=q->key.seed||c->livingShore!=q->key.shore||
       c->state.tick!=h->tick||h->epoch!=c->state.epoch||
       (q->moment.tick&&q->moment.tick!=h->tick)||h->tick>=q->key.tick+LL6_POST)return 0;
    int start=c->state.logN,old=h->total;
    watch6=q;
    ll_history_step(copy,h,1);
    watch6=NULL;
    const World *w=&c->state;
    LL6Moment *m=&q->moment;
    m->tick=w->tick;m->alive=m->teacherAlive=0;m->rng=w->rng;
    m->count=0;m->level=level();
    int id=q->key.pupil,teacher=q->key.teacher;
    if(w->logN-start>LOG||h->total-old>LL_HISTORY_CAP){q->overflow=1;return 0;}
    if(w->tick==q->key.tick){
        if(q->matched!=1||q->key.sequence<=old||q->key.sequence>h->total)return 0;
        LLMemory e=h->events[(q->key.sequence-1)%LL_HISTORY_CAP];
        if(e.type!=LL_TAUGHT||e.a!=id||e.b!=teacher||e.tick!=q->key.tick)return 0;
        q->decision.root=e.root;q->decision.teacherRoot=e.otherRoot;
    }
    if(w->tick>=q->key.tick)for(int j=start;j<w->logN;j++){
        const Event *e=w->events+j%LOG;
        if(e->type==DIED&&e->a==id)m->death=w->tick;
        if(e->type==DIED&&e->a==teacher)m->teacherDeath=w->tick;
        if(e->type==GIFT){m->giftsOut+=e->a==id;m->giftsIn+=e->b==id;}
        if(e->type==DRAIN){m->drainsOut+=e->a==id;m->drainsIn+=e->b==id;}
        if(e->type==TAUGHT&&w->tick>q->key.tick){
            if(e->a==id){m->further++;m->latestTeacher=e->b;}
            if(e->b==id)m->demonstrated++;
        }
    }
    for(int i=0;i<w->n;i++){
        const Mote *a=w->life+i;
        if(a->id==id){
            m->alive=1;m->x=a->x;m->y=a->y;m->angle=a->angle;m->energy=a->energy;
            m->turn=a->motor[0];m->pace=a->motor[1];m->call=a->calls[3];
        }
        if(a->id==teacher){m->teacherAlive=1;m->tx=a->x;m->ty=a->y;m->heading=a->angle;}
    }
    // A bounded visual sample only. Measurements above cover every encounter.
    if(m->alive){
        for(int i=0;i<w->n&&m->count<24;i++){
            const Mote *a=w->life+i;
            if(a->id!=id&&a->id!=teacher&&d2(m->x,m->y,a->x,a->y)<sq(205))
                m->nearby[m->count++]=(LL6Point){a->x,a->y,3};
        }
        for(int i=0;i<FOOD&&m->count<24;i++){
            const Light *p=w->lights+i;
            if(p->type&&d2(m->x,m->y,p->x,p->y)<sq(205))
                m->nearby[m->count++]=(LL6Point){p->x,p->y,p->type};
        }
        for(int i=0;i<w->materials.count&&m->count<24;i++){
            const LLFrond *p=w->materials.pieces+i;
            if(d2(m->x,m->y,p->x,p->y)<sq(205))
                m->nearby[m->count++]=(LL6Point){p->x,p->y,4};
        }
    }
    return 1;
}
