#include "Model.h"
enum { ONLINE, POOLED, PERMUTED, NEUTRAL, LOCKED_MODEL, PERSIST, MODELS };
enum { LIMIT=4096, HISTORY=16, FEATURES=HORIZONS*TARGETS, HEADS=3 };
static const int delay[]={6,24};
static void survey(unsigned seed,int social);
static FILE *output(const char *name);
typedef struct {
    int ordinal,tick;
    float cue,energy,turn,pace;
    double food;
    Bins placement[HORIZONS];
#ifdef SCORE
    Bins neutral[HORIZONS];
    Estimate guess[HORIZONS][MODELS];
    int situation[HORIZONS];
    float simple[HORIZONS];
#endif
} Ticket;
typedef struct {
    int epoch,count,lastTouch,lastFit;
    Predictor model;
    Ticket queue[4];
#ifdef SCORE
    Predictor fixed,neutral;
    Estimate recent[HISTORY][HORIZONS];
    Average simple[HORIZONS][4];
#else
    float weights[HEADS][FEATURES],trace[HEADS][FEATURES],inputs[HEADS][FEATURES],recent[HISTORY][FEATURES];
#endif
} Personal;
static Personal records[LIMIT],scratch;
static int candidate,testing,branchId;
static int old_index(int n){
    // One prior forecast from the same body. Independent of the world RNG.
    assert(n>0);
    return (n-1-hash((uint)n*0x92847u)%(n<HISTORY?n:HISTORY))%HISTORY;
}
static Personal *owner(int id){
    assert(id>0&&id<LIMIT);
    Personal *p=testing?&scratch:records+id;
    if(!p->epoch)p->epoch=s.epoch;
    assert(p->epoch==s.epoch);
    return p;
}
#ifdef SCORE
#include "Scoring.h"
static float extra_turn(Mote *a,float step,float direction,float eps){return 0;}
#else
#include "Steering.h"
#endif
static void touch(const Mote *a,const Mote *b){
    if(testing)return;
    owner(a->id)->lastTouch=owner(b->id)->lastTouch=s.tick;
}
static void settle(const Mote *a,Personal *p,const float *sensors,int h,int ago){
    const Ticket *t=p->queue+(p->count-ago)%4;
    assert(t->ordinal==p->count-ago+1);
    int died=!sensors;
    if(died)assert(s.tick>=t->tick&&s.tick<t->tick+delay[h]);
    else assert(t->tick==s.tick-delay[h]);
    float vision=132+165*a->gene[1];
    double meal=lab.byId[a->id]-t->food;
    assert(meal>=0);
    Estimate actual={{died?0:(t->cue-sensors[2])*vision,p->lastTouch>=t->tick,
        meal>0,(float)meal,(died?0:a->energy)-t->energy}};
#ifdef SCORE
    score_transition(t,h,died,actual);
    example(t,h,died,actual,a->id);
    contact_result(t,h,actual,a->id,died);
#endif
    if(died)return;
    update_model(&p->model,h,t->placement[h],actual);
    p->lastFit=s.tick;
#ifdef SCORE
    Average *stratum=&p->simple[h][t->situation[h]];
    stratum->n++;stratum->sum+=actual.y[CONTACT];
    update_model(&p->neutral,h,t->neutral[h],actual);
    if(p->count<WARMUP)update_model(&p->fixed,h,t->placement[h],actual);
#endif
}
static void terminal(const Mote *a){
#ifdef SCORE
    Personal *p=owner(a->id);
    if(p->count)settle(a,p,NULL,SOON,1);
    for(int j=1;j<=4&&j<=p->count;j++)settle(a,p,NULL,LATER,j);
#endif
}
static void upcoming(Mote *a,const float *sensors){
    if(testing&&(a->id!=branchId||candidate))return;
    Personal *p=owner(a->id);
    assert((int)a->neural[0]==p->count);
    if(p->count)settle(a,p,sensors,SOON,1);
    if(p->count>=4)settle(a,p,sensors,LATER,4);
    assert(p->lastFit<=s.tick);
    assert(p->model.at[SOON].all.n==p->count);
    assert(p->model.at[LATER].all.n==(p->count>3?p->count-3:0));
#ifdef STEER
    prepare_inputs(a,p,sensors);
#endif
}
static void issue(Mote *a){
    if(testing&&(a->id!=branchId||candidate))return;
    Personal *p=owner(a->id);
#ifdef STEER
    apply_cue(a,p);
    if(testing){candidate=1;return;}
#endif
    const float *sensed=a->input[0];
    Ticket *t=p->queue+p->count%4;
    *t=(Ticket){p->count+1,s.tick,sensed[2],a->energy,a->motor[0],a->motor[1],lab.byId[a->id]};
    for(int h=0;h<HORIZONS;h++){
        float vision=132+165*a->gene[1];
        Bins b=t->placement[h]=local_bins(sensed,vision,t->turn,t->pace,h);
#ifdef SCORE
        pending[h]+=t->tick+delay[h]>DURATION;
        Bins z=t->neutral[h]=local_bins(sensed,vision,0,0,h);
        Estimate *g=t->guess[h];
        g[ONLINE]=predict(&p->model,h,b,0);
        g[POOLED]=predict(&p->model,h,b,1);
        g[NEUTRAL]=predict(&p->neutral,h,z,0);
        g[LOCKED_MODEL]=predict(&p->fixed,h,b,0);
        g[PERMUTED]=p->count?p->recent[old_index(p->count)][h]:g[POOLED];
        p->recent[p->count%HISTORY][h]=g[ONLINE];
        contact_issue(a->id,p,t,h,sensed[26]>0);
        assert(p->fixed.at[h].all.n<=WARMUP-(h?4:1));
        if(p->count<WARMUP)assert(!memcmp(g+ONLINE,g+LOCKED_MODEL,sizeof *g));
#endif
    }
    p->count++;
}
#ifdef SCORE
#define EXTRA_FIELDS "variant,shortDone,longDone,shortDead,longDead,shortPending,longPending"
static void study_begin(unsigned seed,int social){
    memset(records,0,sizeof records);
    memset(errors,0,sizeof errors);
    memset(bins,0,sizeof bins);
    memset(examples,0,sizeof examples);
    memset(contactTotals,0,sizeof contactTotals);
    memset(resolved,0,sizeof resolved);
    memset(losses,0,sizeof losses);
    memset(pending,0,sizeof pending);
}
static void study_before(void){}
static void study_after(void){}
static void study_row(void){
    fprintf(worlds,",0,%d,%d,%d,%d,%d,%d\n",resolved[0],resolved[1],losses[0],losses[1],pending[0],pending[1]);
    if(s.tick==DURATION){
        write_scores(activeContext->seed,activeContext->social.enabled);
        write_contacts(activeContext->seed,activeContext->social.enabled);
    }
}
static void check_709(int social){
    configure("active");study_begin(709,social);begin(709,social);
    ll_history_step(&sea,&observer,9600);
    assert(ll_hash(&sea)==(social?2582052840u:3312381551u));
    assert(ll_tide_hash(&sea)==(social?2560111041u:3506400662u));
    assert(ll_social_hash(&sea)==(social?1353585997u:0));
}
// Two copies of the same short history. Perturb only a later measurement.
// The six-tick model must react before the four-decision model can.
static void check_disclosure(int social){
    Ticket original;
    Predictor first,source;
    for(int change=0;change<=1;change++){
        configure("active");study_begin(709,social);begin(709,social);
        while(!records[1].count)ll_step(&sea,1);
        Personal *p=&records[1];
        if(!change)original=p->queue[0];
        else assert(!memcmp(&original,p->queue,sizeof original));
        lab.byId[1]+=10*change;
        ll_step(&sea,5);
        assert(!memcmp(&original,p->queue,sizeof original)&&!p->lastFit);
        ll_step(&sea,1);
        if(!change)first=p->model;
        else assert(p->model.at[SOON].all.food==first.at[SOON].all.food+10);
        ll_step(&sea,17);
        assert(!memcmp(&original,p->queue,sizeof original)&&!p->model.at[LATER].all.n);
        ll_step(&sea,1);
        if(!change)source=p->model;
        else assert(p->model.at[LATER].all.food==source.at[LATER].all.food+10);
    }
}
static void prediction_study(int smoke){
    check_disclosure(0);check_disclosure(1);
    open_contacts();
    scores=output("Scores.csv");calibration=output("Bins.csv");fixtures=output("Examples.csv");
    fprintf(scores,"seed,social,warm,ticks,target,model,n,truth,estimate,absolute,squared\n");
    fprintf(calibration,"seed,social,warm,ticks,target,bucket,n,truth,estimate\n");
    fprintf(fixtures,"run,seed,social,epoch,id,ordinal,issue,ticks,revealed,died,kind,turn,pace,startEnergy,range,actualRange,contact,actualContact,hit,actualHit,food,actualFood,energy,actualEnergy\n");
    check_709(0);check_709(1);
    printf("Checked Sea 709. Predictor %zu bytes, lab record %zu bytes\n",sizeof(Predictor),sizeof(Personal));
    for(int seed=71001;seed<=(smoke?71001:71024);seed++){
        for(int social=0;social<2;social++)survey(seed,social);
        printf("Scored %d\n",seed);fflush(stdout);
    }
    assert(!fclose(scores)&&!fclose(calibration)&&!fclose(fixtures));
    close_contacts();
}
#else
#include "Branches.h"
#endif
