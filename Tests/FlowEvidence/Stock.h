// Reconstruct the pool at each boundary. All comparisons concern the same
// instance. Scheduled deaths and consumed slots are distinct accounting events.
#pragma once
typedef struct {
    int initial,initialPearls,arrivals,pearlsIn,offered,rejected;
    int expired,expiredPearls,remaining,remainingPearls,singles,pearls;
    int lightTicks,shallow,proposals,vetoed,contacts,stalls,jams,kind[5];
    int moves,blocked,unresolved,depletedCells,footprints,clipped;
    double depletion,pearlDebit,grip,carry;
    Light prior[FOOD];
    unsigned generation[FOOD];
} Stock;
static int footprint(float x,float y){
    int col=(int)limit(x*(HAB_COLS/(float)W)-.5f,0,HAB_COLS-2);
    int row=(int)limit(y*(HAB_ROWS/(float)H)-.5f,0,HAB_ROWS-2);
    return row*HAB_COLS+col;
}
static void open_stock(Stock *v){
    memset(v,0,sizeof *v);
    for(int i=0;i<FOOD;i++){
        v->initial+=s.lights[i].type==1;
        v->initialPearls+=s.lights[i].type==2;
    }
    memcpy(v->prior,s.lights,sizeof v->prior);
    memcpy(v->generation,activeContext->shore.generation,sizeof v->generation);
}
static void close_stock(Stock *v,const LLFlowTick *flow,const LLShoreTick *shore){
    assert(audit.tick==s.tick&&audit.epoch==s.epoch&&shore->scope.complete&&shore->scope.tick==s.tick);
    assert(audit.offered>=audit.arrived);
    v->offered+=audit.offered;v->rejected+=audit.offered-audit.arrived;
    for(int j=0;j<audit.arrived;j++){
        const Arrival *a=audit.arrivals+j;
        int i=a->slot-1;
        const Light *p=audit.incoming+i;
        assert(!v->prior[i].type&&p->type==a->type&&p->birth==s.tick&&a->birth==s.tick);
        assert(p->x==a->x&&p->y==a->y&&audit.generations[i]==a->generation&&a->generation==v->generation[i]+1);
        v->arrivals+=p->type==1;v->pearlsIn+=p->type==2;
    }
    Light expected[FOOD];
    memcpy(expected,audit.incoming,sizeof expected);
    int live=0;
    for(int i=0;i<FOOD;i++){
        const Light *a=v->prior+i,*p=expected+i;
        if(a->type){
            int expires=(s.tick%HZ==0&&s.tick-a->birth>HZ*(a->type==2?112:86));
            assert(p->type==(expires?0:a->type)&&p->x==a->x&&p->y==a->y&&p->birth==a->birth);
            assert(audit.generations[i]==v->generation[i]);
            v->expired+=expires&&a->type==1;v->expiredPearls+=expires&&a->type==2;
        }
        live+=p->type==1;
    }
    v->lightTicks+=live;
    if(flow){
        assert(flow->scope.complete&&flow->scope.tick==s.tick&&flow->scope.rules==shore->scope.rules);
        assert(flow->singles==live&&flow->count<=flow->shallow&&flow->shallow<=live);
        v->shallow+=flow->shallow;v->proposals+=flow->count;v->vetoed+=flow->vetoed;
        int contacts=0,stalls=0,jams=0,last=0;
        for(int j=0;j<flow->count;j++){
            const LLFlowPath *m=flow->move+j;
            int i=m->light.slot-1;
            assert(i>=last&&i<FOOD);last=i+1;
            Light *p=expected+i;
            assert(p->type==1&&p->birth==m->light.born&&audit.generations[i]==m->light.generation);
            assert(p->x==m->x0&&p->y==m->y0&&m->expires==(p->birth/HZ+87)*HZ);
            double freeLength=hypot((double)m->freeX-p->x,(double)m->freeY-p->y);
            double length=hypot((double)m->x1-p->x,(double)m->y1-p->y);
            assert(freeLength>0&&freeLength<=3./HZ+1e-7&&length<=freeLength+1e-7);
            if(m->reed.slot){
                assert(m->kind>=LL_FLOW_UNTOUCHED&&m->kind<=LL_FLOW_PLACED&&m->contenders>0);
                if(flow->scope.rules==LL_RULE_FLOW_UNTOUCHED)assert(m->kind==LL_FLOW_UNTOUCHED);
                v->kind[m->kind]++;contacts++;
                stalls+=!length;jams+=m->limit==LL_FLOW_JAM;
            }else assert(m->freeX==m->x1&&m->freeY==m->y1);
            v->footprints+=footprint(p->x,p->y)!=footprint(m->x1,m->y1);
            p->x=m->x1;p->y=m->y1;
        }
        assert(contacts==flow->contacts&&stalls==flow->stalled&&jams==flow->jams);
        v->contacts+=contacts;v->stalls+=stalls;v->jams+=jams;
    }
    int meals=0;
    for(int j=0;j<audit.charged;j++){
        const Depletion *d=audit.charges+j;
        v->depletion+=d->debit;v->depletedCells+=d->cells;
        v->clipped+=d->debit+1e-6<(d->type==1?.12:.28);
        int i=-1;
        if(d->type==1){
            assert(meals<shore->meals);
            const LLShoreMeal *m=shore->meal+meals++;
            i=m->light.slot-1;
            assert(i>=0&&i<FOOD&&m->x==d->x&&m->y==d->y&&m->absorbed>=0);
            assert(expected[i].birth==m->light.born&&audit.generations[i]==m->light.generation);
            v->singles++;
        }else{
            for(int k=0;k<FOOD;k++)if(expected[k].type==2&&!s.lights[k].type&&expected[k].x==d->x&&expected[k].y==d->y){
                i=k;break;
            }
            assert(i>=0);
            v->pearls++;v->pearlDebit+=d->debit;
        }
        assert(expected[i].type==d->type&&expected[i].x==d->x&&expected[i].y==d->y);
        expected[i].type=0;
    }
    assert(meals==shore->meals);
    for(int j=0;j<shore->effects;j++){
        const LLShoreEffect *e=shore->effect+j;
        int i=e->light.slot-1;
        assert(i>=0&&i<FOOD&&expected[i].type==1&&audit.generations[i]==e->light.generation);
        assert(expected[i].birth==e->light.born&&expected[i].x==e->fromX&&expected[i].y==e->fromY);
        expected[i].x=e->toX;expected[i].y=e->toY;
    }
    for(int j=0;j<shore->efforts;j++){
        v->grip+=shore->effort[j].grip;v->carry+=shore->effort[j].carry;
    }
    v->moves+=shore->effects;v->blocked+=shore->blocked;v->unresolved+=shore->unresolved;
    assert(!memcmp(expected,s.lights,sizeof expected));
    assert(!memcmp(audit.generations,activeContext->shore.generation,sizeof audit.generations));
    v->remaining=v->remainingPearls=0;
    for(int i=0;i<FOOD;i++){
        v->remaining+=expected[i].type==1;v->remainingPearls+=expected[i].type==2;
    }
    assert(v->initial+v->arrivals==v->remaining+v->expired+v->singles);
    assert(v->initialPearls+v->pearlsIn==v->remainingPearls+v->expiredPearls+v->pearls);
    memcpy(v->prior,expected,sizeof expected);
    memcpy(v->generation,audit.generations,sizeof v->generation);
}
