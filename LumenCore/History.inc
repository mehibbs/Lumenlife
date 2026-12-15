// Observer only. The native integrator and random stream run unmodified.
// Included once by LumenCore.c, after the simulation definitions.
#include "../Source/ThirdParty/Lumen/LumeLives.h"

_Static_assert(sizeof(LLHistory)<65536,"Keep observer checkpoints compact");
#define LL_EVENT_CODE(name,n) _Static_assert(name==n && LL_##name==n,"Unexpected event ABI")
LL_EVENT_CODE(START,1);
LL_EVENT_CODE(BORN,2);
LL_EVENT_CODE(DIED,3);
LL_EVENT_CODE(PAIR,4);
LL_EVENT_CODE(TAUGHT,6);
LL_EVENT_CODE(GIFT,7);
LL_EVENT_CODE(ASHORE,10);
LL_EVENT_CODE(EXTINCT,11);
LL_EVENT_CODE(LANDBORN,17);
#undef LL_EVENT_CODE
_Static_assert(MAX==256 && K==5 && HZ==16,"Unexpected simulation ABI");

static LLPerson *ll_observed(LLHistory *h,int id){
    if(id>0)for(int j=0;j<h->count;j++)if(h->people[j].id==id)return h->people+j;
    return NULL;
}

static void ll_remember_teacher(LLPerson *p,int id){
    if(!p||!id||p->teachers[0]==id)return;
    int j=0;
    while(j<LL_TEACHERS-1 && p->teachers[j] && p->teachers[j]!=id)j++;
    for(;j>0;j--)p->teachers[j]=p->teachers[j-1];
    p->teachers[0]=id;
}

static double ll_unit(double x){return x<0.?0.:(x>1.?1.:x);}

static void ll_record_score(const World *w,LLHistory *h){
    // Exact each tick. Only membership changes can change the three
    // components. Use the same accumulation order as FLumeClock::Score.
    int n=w->n;
    h->score=0;h->scorePart[0]=h->scorePart[1]=h->scorePart[2]=0;
    if(!n)return;
    int clans[K]={0};
    double variety=1.,mean=0.;
    for(int i=0;i<n;i++){
        clans[w->life[i].clan]++;
        mean+=(double)w->life[i].gen/n;
    }
    for(int i=0;i<K;i++){
        double ratio=(double)clans[i]/n;
        variety-=ratio*ratio;
    }
    h->scorePart[0]=(int)(35.*ll_unit(n/24.)+.5);
    h->scorePart[1]=(int)(30.*ll_unit(n/10.)*ll_unit(variety/.8)+.5);
    h->scorePart[2]=(int)(35.*ll_unit(n/8.)*ll_unit((mean-1.)/5.)+.5);
    h->score=h->scorePart[0]+h->scorePart[1]+h->scorePart[2];
    if(n>=40&&!h->marks[LL_FORTY].tick)h->marks[LL_FORTY]=(LLMemory){w->tick,0,0,0,n};
    if(h->score>=90&&!h->marks[LL_NINETY].tick)h->marks[LL_NINETY]=(LLMemory){w->tick,0,0,0,h->score};
    if(h->score>h->bestScore){h->bestScore=h->score;h->bestTick=w->tick;}
    if(n>h->peakPopulation){h->peakPopulation=n;h->peakTick=w->tick;}
}

static void ll_observe_totals(const World *w,LLHistory *h){
    h->tick=w->tick;h->epoch=w->epoch;h->serial=w->serial;
    h->gifts=w->gifts;h->lessons=w->lessons;h->generation=w->record;
    h->births=w->births;h->deaths=w->deaths;
}

static void ll_observe_event(LLHistory *h,const Event *e){
    switch(e->type){
        case START:case BORN:case DIED:case TAUGHT:case PAIR:case GIFT:
        case ASHORE:case EXTINCT:case LANDBORN:break;
        default:return;
    }
    LLPerson *a=ll_observed(h,e->a);
    LLPerson *b=ll_observed(h,e->b);
    if(e->type==BORN && !a && h->count<MAX){
        a=h->people+h->count++;
        *a=(LLPerson){e->a,b?b->root:0,e->b,e->detail};
        a->forebears[0]=e->b;
        if(b)for(int k=1;k<5;k++)a->forebears[k]=b->forebears[k-1];
    }
    if(e->type==TAUGHT)ll_remember_teacher(a,e->b);
    if(e->type==LANDBORN)h->shoreBirths++;
    const LLMemory entry={e->tick,e->type,e->a,e->b,e->detail,
        a?a->root:0,b?b->root:0,e->x,e->y};
    h->events[h->total++%LL_HISTORY_CAP]=entry;
    if(e->type==BORN){
        if(!h->marks[LL_FIRST_CHILD].tick)h->marks[LL_FIRST_CHILD]=entry;
        if(e->detail>=3&&!h->marks[LL_THIRD_GEN].tick)h->marks[LL_THIRD_GEN]=entry;
        if(e->detail>=10&&!h->marks[LL_TENTH_GEN].tick)h->marks[LL_TENTH_GEN]=entry;
    }
    if(e->type==TAUGHT&&a&&b&&a->root!=b->root&&!h->marks[LL_OUTSIDE_LESSON].tick)
        h->marks[LL_OUTSIDE_LESSON]=entry;
    if(e->type==ASHORE&&!h->marks[LL_LANDFALL].tick)h->marks[LL_LANDFALL]=entry;
    if(e->type==LANDBORN&&!h->marks[LL_FIRST_LAND_CHILD].tick)h->marks[LL_FIRST_LAND_CHILD]=entry;
    // Keep a true local history at the first landing, even when its
    // original inhabitants are long gone. This is a place, not a claim
    // of permanent settlement or co-operation.
    const LLMemory *reach=&h->marks[LL_LANDFALL];
    if(reach->tick && sq(e->x-reach->x)+sq(e->y-reach->y)<=LL_RADIUS*LL_RADIUS){
        if(e->type==LANDBORN&&++h->localBorn==3)h->marks[LL_HARBOUR]=entry;
        if(e->type==GIFT)++h->localGifts;
        if(e->type==TAUGHT)++h->localLessons;
    }
    if(e->type==DIED && a){
        // Mirror the engine's swap removal after recording the dead root.
        h->count--;
        *a=h->people[h->count];
        memset(h->people+h->count,0,sizeof *a);
    }
}

static void ll_observe_population(const World *w,LLHistory *h){
    // Called at genesis or following an empty epoch. New founders have
    // unique serial IDs even when they reuse a previous colour palette.
    h->count=w->n;
    for(int i=0;i<w->n;i++){
        const Mote *a=w->life+i;
        h->people[i]=(LLPerson){a->id,a->parent?0:a->id,a->parent,a->gen};
    }
}

void ll_history_init(void *ctx,LLHistory *h){
    const World *w=&((const LLContext*)ctx)->state;
    memset(h,0,sizeof *h);
    ll_observe_population(w,h);
    if(!w->tick)for(int i=0;i<w->logN;i++)ll_observe_event(h,&w->events[i%LOG]);
    ll_observe_totals(w,h);
    ll_record_score(w,h);
}

// Reconcile only completed ticks with a membership change. New buds are
// appended after their slot's turn in step(). Other deaths on that tick may
// already have moved the newborn. Neither the event log nor a sampled frame
// can be used to recover the full set of IDs.
_Static_assert(MAX==LL_LIVES_SLOTS && G==6 && TIDE_GENES==5,"Unexpected life ABI");
_Static_assert(TIDE_FANG==0 && TIDE_PLATE==1 && TIDE_VEIL==2 && TIDE_BURST==3 && TIDE_ROT==4,"Unexpected trait order");
static int ll_lives_change(LLContext *ctx,LLLifeWatch *watch,LLLifeSink sink,void *user){
    World *w=&ctx->state;
    int added=w->serial-watch->serial;
    if(added<0||added>w->n||w->n>MAX||w->serial-w->deaths!=w->n)return 0;
    int slots[MAX]={0};
    unsigned char retained[MAX]={0};
    for(int i=0;i<w->n;i++){
        int id=w->life[i].id;
        if(id>watch->serial){
            int index=id-watch->serial-1;
            if(index>=added||slots[index])return 0;
            slots[index]=i+1;
        }else{
            // Nearly all surviving IDs retain their slot.
            int j=i;
            if(j>=watch->count||watch->ids[j]!=id){
                for(j=0;j<watch->count&&watch->ids[j]!=id;j++){}
            }
            if(j>=watch->count||retained[j])return 0;
            retained[j]=1;
        }
    }
    for(int j=0;j<watch->count;j++){
        if(!retained[j]&&!sink(user,w->tick,watch->ids[j],NULL))return 0;
    }
    for(int j=0;j<added;j++){
        if(!slots[j])return 0;
        int i=slots[j]-1;
        Mote *a=w->life+i;
        LLEntry entry={a->parent,w->epoch,a->gen,a->birth,a->clan,legs(a),a->hue};
        memcpy(entry.gene,a->gene,sizeof entry.gene);
        memcpy(entry.wild,ctx->tide.bodies[i].genes,sizeof entry.wild);
        entry.shore=shore_entry(ctx,i);
        if(!sink(user,w->tick,a->id,&entry))return 0;
    }
    watch->count=w->n;
    watch->serial=w->serial;
    for(int i=0;i<w->n;i++)watch->ids[i]=w->life[i].id;
    return 1;
}

int ll_lives_init(void *ctx,LLHistory *h,LLLifeWatch *watch,LLLifeSink sink,void *user){
    ll_history_init(ctx,h);
    if(h->tick||!watch||!sink)return 0;
    memset(watch,0,sizeof *watch);
    return ll_lives_change((LLContext*)ctx,watch,sink,user);
}

int ll_lives_step(void *ctx,LLHistory *h,int ticks,LLLifeWatch *watch,LLLifeSink sink,void *user){
    const World *w=&((const LLContext*)ctx)->state;
    int collecting=watch&&sink&&watch->serial==w->serial&&watch->count==w->n&&h->tick==w->tick;
    for(int i=0;i<ticks;i++){
        int mark=w->logN;
        ll_step(ctx,1);
        if(collecting&&(w->serial!=h->serial||w->deaths!=h->deaths||w->epoch!=h->epoch))
            collecting=ll_lives_change((LLContext*)ctx,watch,sink,user);
        if(w->epoch!=h->epoch)ll_observe_population(w,h);
        // The world log is a ring. Consume the tick immediately, in its
        // original order, including simultaneous gifts in both directions.
        if(w->logN-mark>LOG)mark=w->logN-LOG;
        for(int j=mark;j<w->logN;j++)ll_observe_event(h,&w->events[j%LOG]);
        // A solo meal is an individual counter, independently of shared
        // food (PAIR). Append first observed meals after native tick events.
        for(int j=0;j<h->count;j++){
            LLPerson *p=h->people+j;
            if(p->firstMeal)continue;
            const Mote *a=w->life+j;
            if(a->meals>0){
                p->firstMeal=w->tick;
                h->events[h->total++%LL_HISTORY_CAP]=(LLMemory){w->tick,LL_MEAL,p->id,0,1,p->root,0,a->x,a->y};
            }
        }
        if(w->serial!=h->serial || w->deaths!=h->deaths)ll_record_score(w,h);
        ll_observe_totals(w,h);
    }
    return collecting;
}

void ll_history_step(void *ctx,LLHistory *h,int ticks){
    ll_lives_step(ctx,h,ticks,NULL,NULL,NULL);
}

int ll_successor(const LLHistory *h,int id,int parent,int rootId,int *bond){
    int chosen=0,kind=LL_BOND_NONE;
    for(int j=0;j<h->count;j++){
        const LLPerson *p=h->people+j;
        if(p->id==id)continue;
        int rank=rootId>0 && p->root==rootId?LL_BOND_KIN:LL_BOND_NEW;
        if(id>0 && p->parent==id)rank=LL_BOND_CHILD;
        else if(p->id==parent)rank=LL_BOND_PARENT;
        else if(id>0)for(int k=0;k<LL_TEACHERS && p->teachers[k];k++){
            if(p->teachers[k]==id){rank=LL_BOND_PUPIL;break;}
        }
        // Serial numbers increase at birth. Order among peers therefore
        // survives slot compaction and is stable on rewind.
        if(!chosen || rank<kind || (rank==kind && p->id>chosen)){
            chosen=p->id;kind=rank;
        }
    }
    if(bond)*bond=kind;
    return chosen;
}
