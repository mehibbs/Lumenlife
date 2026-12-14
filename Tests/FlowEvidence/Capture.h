// Included only by the private test build, after LLContext is defined.
// Reset counts before each step. No counters are inputs to a sea.
#pragma once
typedef struct {
    int slot,type,birth;
    unsigned generation;
    float x,y;
} Arrival;
typedef struct { int type,cells; float x,y; double debit; } Depletion;
typedef struct {
    int offered,arrived,charged,tick,epoch;
    unsigned rng;
    Arrival arrivals[FOOD];
    Depletion charges[FOOD];
    Light incoming[FOOD];
    unsigned generations[FOOD];
} TickAudit;
static TickAudit audit;
static void reset_audit(void){
    audit.offered=audit.arrived=audit.charged=audit.tick=0;
}
static void supply_added(int i){
    const Light *p=s.lights+i;
    assert(audit.arrived<FOOD);
    audit.arrivals[audit.arrived++]=(Arrival){i+1,p->type,p->birth,
        activeContext->shore.generation[i],p->x,p->y};
}
static int same_supply(const TickAudit *a,const TickAudit *b){
    if(a->tick!=b->tick||a->offered!=b->offered||a->arrived!=b->arrived)return 0;
    for(int i=0;i<a->arrived;i++){
        const Arrival *x=a->arrivals+i,*y=b->arrivals+i;
        if(x->slot!=y->slot||x->type!=y->type||x->birth!=y->birth||
           x->generation!=y->generation||x->x!=y->x||x->y!=y->y)return 0;
    }
    return 1;
}
static void before_flow(void){
    assert(!audit.tick);
    audit.tick=s.tick;audit.epoch=s.epoch;audit.rng=s.rng;
    memcpy(audit.incoming,s.lights,sizeof s.lights);
    memcpy(audit.generations,activeContext->shore.generation,sizeof audit.generations);
}
static void feeding_cost(float x,float y,int type,const float *before){
    int cells=0;
    double debit=0;
    for(int i=0;i<sizeof s.fertility/sizeof *s.fertility;i++){
        assert(before[i]>=s.fertility[i]);
        cells+=before[i]>s.fertility[i];
        debit+=(double)before[i]-s.fertility[i];
    }
    assert(audit.charged<FOOD&&(type==1||type==2)&&debit>=0&&debit<=(type==1?.120001:.280001));
    assert(cells<=4);
    audit.charges[audit.charged++]=(Depletion){type,cells,x,y,debit};
}
