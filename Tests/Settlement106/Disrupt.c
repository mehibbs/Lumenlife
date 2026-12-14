// Five enrolment states, six source/target pairs. The archived supply
// experiment is a local positive control for each new interruption.
#include <assert.h>
#include <stdio.h>
#include "LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
enum { INTACT,SHAM,DISABLED,FIXED,FIXED_SHAM,FIXED_DISABLED,ARMS,WINDOW=120*HZ };
typedef struct {float x,y;} Point;
typedef struct {int seed,social,epoch,source,target,start,end;Point from,to;} Pair;
typedef struct {
    int spawned,firstOffer,firstMismatch,firstState,firstMotion,firstDraw,firstResource,firstCover;
    int steps,workSteps,effective,firstEffect,local,sourceTicks;
    double removed;
    uint incoming;
} Arm;
typedef struct {
    int ticks,occupied,firstCount,firstResource,firstCover,arrivals,meals;
    double gain;
} Outcome;
static LLContext sea,copy[ARMS];
static Pair pairs[6];
static Arm totals[ARMS];
static Outcome target[2][ARMS];
static Light tape[2*WINDOW];
static int mode=-1,destinations;
static const Pair *trial;
static FILE *results,*endpoints;
static int inside(Point c,float x,float y){return d2(x,y,c.x,c.y)<=sq(96.f);}
static void first(int *tick,int at){if(!*tick)*tick=at;}
static int drop(void){return mode==DISABLED||mode==FIXED_DISABLED;}

// This call occurs only after successful allocation, including retries.
// Preserve all normal random draws before applying an observed input.
static void arrival(Light *p){
    if(mode<0)return;
    Arm *a=totals+mode;
    int k=a->spawned++;
    if(mode==INTACT){
        assert(k<2*WINDOW);
        tape[k]=*p;
    }else if(k>=totals[INTACT].spawned||tape[k].birth!=s.tick){
        first(&a->firstMismatch,s.tick);
    }else{
        if(memcmp(p,tape+k,sizeof *p))first(&a->firstOffer,s.tick);
        if(mode>=FIXED)*p=tape[k];
        if(memcmp(p,tape+k,sizeof *p))first(&a->firstMismatch,s.tick);
    }
    a->incoming=shore_hash_add(a->incoming,p,sizeof *p);
    a->local+=inside(trial->from,p->x,p->y);
    for(int j=0;j<destinations;j++)target[j][mode].arrivals+=inside(trial[j].to,p->x,p->y);
}

// The movement sample, not the reed centre, determines the affected
// disk. Keep natural cover and all handling and construction costs.
static int exclude(Mote *a,LLFrond *p,float *worked){
    if(mode<0||mode==INTACT||mode==FIXED||!inside(trial->from,a->x,a->y))return 0;
    if(!p->grabTick&&!p->maker&&!mat_degree(p))return 0;
    float value=mat_shade(mat_separation(a->x,a->y,p),p->width,p->wet,mat_degree(p),p->wear);
    *worked=mx(*worked,value);
    return drop();
}
static void measure_cost(Mote *a,float cost,float high,float worked){
    if(mode<0||!inside(trial->from,a->x,a->y))return;
    Arm *r=totals+mode;
    r->steps++;r->workSteps+=worked>0;
    if(drop()&&worked>high){
        float change=cost*(1-high)-cost*(1-worked);
        if(change>0){first(&r->firstEffect,s.tick);r->effective++;r->removed+=change;}
    }
}

static int bodies(const World *w,Point c){
    int n=0;
    for(int i=0;i<w->n;i++)n+=inside(c,w->life[i].x,w->life[i].y);
    return n;
}
static int motion(const World *a,const World *b){
    if(a->n!=b->n)return 1;
    for(int i=0;i<a->n;i++){
        const Mote *x=a->life+i,*y=b->life+i;
        if(x->id!=y->id||x->birth!=y->birth||x->x!=y->x||x->y!=y->y)return 1;
    }
    return 0;
}
static int resources(const LLContext *a,const LLContext *b,Point c){
    // Ordered light and edible-remains stocks. Retain slot differences,
    // which can change the order of encounters even at the same count.
    for(int i=0;i<FOOD;i++){
        const Light *x=a->state.lights+i,*y=b->state.lights+i;
        if(((x->type&&inside(c,x->x,x->y))||(y->type&&inside(c,y->x,y->y)))&&memcmp(x,y,sizeof *x))return 1;
    }
    for(int i=0;i<a->tide.falls||i<b->tide.falls;i++){
        const TideFall *x=a->tide.fall+i,*y=b->tide.fall+i;
        int left=i<a->tide.falls&&inside(c,x->body.x,x->body.y);
        int right=i<b->tide.falls&&inside(c,y->body.x,y->body.y);
        if(left!=right||(left&&memcmp(x,y,sizeof *x)))return 1;
    }
    LLContext *saved=activeContext;
    activeContext=(LLContext*)a;float x=habitat_sample(c.x,c.y,0);
    activeContext=(LLContext*)b;float y=habitat_sample(c.x,c.y,0);
    activeContext=saved;
    return x!=y;
}
static int contributes(const LLFrond *p,Point c,int natural){
    return !p->owner&&d2(p->x,p->y,c.x,c.y)<=sq(96.f+72.f)&&
        (!natural||(!p->grabTick&&!p->maker&&!mat_degree(p)));
}
static int cover_changed(const LLMaterials *a,const LLMaterials *b,Point c,int natural){
    if(a->count!=b->count)return 1;
    for(int i=0;i<a->count;i++){
        const LLFrond *p=a->pieces+i,*q=b->pieces+i;
        int x=contributes(p,c,natural),y=contributes(q,c,natural);
        if(x!=y)return 1;
        if(x&&(p->born!=q->born||p->revision!=q->revision||p->x!=q->x||p->y!=q->y||
            p->angle!=q->angle||p->width!=q->width||p->half!=q->half||p->wet!=q->wet||
            p->wear!=q->wear||memcmp(p->links,q->links,sizeof p->links)))return 1;
    }
    return 0;
}
static void sample(int n,int oldHead){
    Arm *a=totals+mode;
    LLContext *ctx=copy+mode;
    const World *ref=&copy[INTACT].state;
    if(a->spawned!=totals[INTACT].spawned)first(&a->firstMismatch,s.tick);
    if(drop()){
        if(!a->firstState&&memcmp(copy,ctx,sizeof *ctx))a->firstState=s.tick;
        if(!a->firstMotion&&motion(ref,&s))a->firstMotion=s.tick;
        if(s.rng!=ref->rng)first(&a->firstDraw,s.tick);
        if(!a->firstResource&&resources(copy,ctx,trial->from))a->firstResource=s.tick;
        if(!a->firstCover&&cover_changed(&ref->materials,&s.materials,trial->from,1))a->firstCover=s.tick;
    }
    a->sourceTicks+=bodies(&s,trial->from);
    for(int j=0;j<n;j++){
        Point c=trial[j].to;
        Outcome *o=&target[j][mode];
        int here=bodies(&s,c);
        o->ticks+=here;o->occupied+=here>0;
        if(drop()){
            if(bodies(ref,c)!=here)first(&o->firstCount,s.tick);
            if(!o->firstResource&&resources(copy,ctx,c))o->firstResource=s.tick;
            if(!o->firstCover&&cover_changed(&ref->materials,&s.materials,c,0))o->firstCover=s.tick;
        }
        for(int k=oldHead;k!=ctx->tide.head;k=(k+1)%LL_BEATS){
            const LLBeat *b=ctx->tide.beats+k;
            if((b->kind==LL_FEED||b->kind==LL_SHARE)&&inside(c,b->x,b->y)){o->gain+=b->value;o->meals++;}
        }
    }
}
static void contrast(const Pair *p,int n){
    trial=p;destinations=n;
    assert(n>=1&&n<=2&&s.tick==p->start&&s.epoch==p->epoch);
    memset(totals,0,sizeof totals);
    memset(target,0,sizeof target);
    unsigned initial=ll_hash(&sea),tide=ll_tide_hash(&sea),social=ll_social_hash(&sea);
    for(int i=0;i<ARMS;i++){
        copy[i]=sea;
        assert(!memcmp(&sea,copy+i,sizeof sea));
        totals[i].incoming=2166136261u;
    }
    int end=p->start;
    for(int t=p->start+1;t<=p->end;t++){
        int head[ARMS],stop=0;
        for(int i=0;i<ARMS;i++)if(!copy[i].state.n&&t>=copy[i].state.wipe)stop=1;
        if(stop)break;
        for(mode=0;mode<ARMS;mode++){
            head[mode]=copy[mode].tide.head;
            ll_step(copy+mode,1);
            assert(s.tick==t&&s.epoch==p->epoch);
        }
        for(mode=0;mode<ARMS;mode++){
            activeContext=copy+mode;
            sample(n,head[mode]);
        }
        end=t;
    }
    mode=-1;activeContext=&sea;
    ll_step(&sea,end-p->start);
    assert(!memcmp(&sea,copy,sizeof sea));
    for(int i=0;i<ARMS;i++){
        const Arm *a=totals+i;
        LLContext *ctx=copy+i;
        assert(ll_valid(ctx));
        if(i!=DISABLED&&i!=FIXED_DISABLED)assert(!memcmp(ctx,copy,sizeof *ctx));
        if(!a->firstMismatch)assert(a->incoming==totals[0].incoming);
        for(int j=0;j<n;j++){
            const Outcome *o=&target[j][i];
            fprintf(results,"%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.12g,%d,%d,%d,%d,%.12g\n",
                p->seed,p->social,p->epoch,p->source,p[j].target,p->start,end,i,initial,tide,social,ll_hash(ctx),
                ll_tide_hash(ctx),ll_social_hash(ctx),ctx->state.rng,a->spawned,a->incoming,a->local,o->arrivals,a->firstOffer,
                a->firstMismatch,a->firstState,a->firstMotion,a->firstDraw,a->firstResource,a->firstCover,
                o->firstResource,o->firstCover,o->firstCount,a->steps,a->workSteps,a->effective,a->firstEffect,a->removed,
                a->sourceTicks,o->ticks,o->occupied,o->meals,o->gain);
        }
    }
    activeContext=&sea;
    printf("Sea %d source %d tick %d, %d target(s), %d observed ticks. Sham and fixed intact copies agree.\n",
        p->seed,p->source,p->start,n,end-p->start);
}
static void boundaries(void){
    const Pair p={.from={300,300},.to={493,300}};
    Mote a={.x=396,.y=300};
    LLFrond reed={.x=396,.y=300,.half=20,.width=8,.wet=1};
    trial=&p;
    float high=0;
    mode=FIXED_DISABLED;
    assert(!exclude(&a,&reed,&high)&&!high);
    reed.grabTick=1;
    assert(exclude(&a,&reed,&high)&&high>0);
    mode=FIXED_SHAM;
    high=0;
    assert(!exclude(&a,&reed,&high)&&high>0);
    mode=DISABLED;
    a.x=396.01f;
    assert(!exclude(&a,&reed,&high));
    a.x=397;
    assert(inside(p.to,a.x,a.y)&&!exclude(&a,&reed,&high));
    mode=-1;trial=NULL;
}
int main(void){
    boundaries();
    FILE *input=NULL;
    assert(!fopen_s(&input,"Selection.txt","r")&&input);
    int rows;
    assert(fscanf_s(input,"%d",&rows)==1&&(rows==1||rows==6));
    for(int i=0;i<rows;i++){
        Pair *p=pairs+i;
        assert(fscanf_s(input,"%d%d%d%d%d%d%d%f%f%f%f",&p->seed,&p->social,&p->epoch,&p->source,&p->target,
            &p->start,&p->end,&p->from.x,&p->from.y,&p->to.x,&p->to.y)==11);
        assert(p->end==mn(28800,p->start+WINDOW)&&p->start>0&&d2(p->from.x,p->from.y,p->to.x,p->to.y)>sq(192));
        assert(p->social?(p->seed==71002||p->seed==71010):(p->seed==71009||p->seed==71014));
    }
    assert(!fclose(input));
    assert(!fopen_s(&results,"Arms.csv","w")&&!fopen_s(&endpoints,"Worlds.csv","w")&&results&&endpoints);
    fprintf(results,"seed,social,epoch,source,target,start,end,arm,initial,initialTide,initialSocial,hash,tideHash,socialHash,rng,inputs,incoming,local,targetLocal,firstOffer,firstMismatch,firstState,firstMotion,firstDraw,sourceFood,sourceCover,targetFood,targetCover,firstCount,samples,worked,effective,firstEffect,removed,sourceTicks,targetTicks,occupied,meals,gain\n");
    fprintf(endpoints,"seed,social,tick,epoch,hash,tideHash,socialHash\n");
    for(int i=0;i<rows;){
        Pair *p=pairs+i;
        if(p->social)ll_init_social(&sea,p->seed);else ll_init_wild(&sea,p->seed);
        while(i<rows&&pairs[i].seed==p->seed){
            Pair *a=pairs+i;
            assert(a->start>=s.tick);
            ll_step(&sea,a->start-s.tick);
            int n=1;
            while(i+n<rows&&pairs[i+n].seed==a->seed&&pairs[i+n].source==a->source){
                assert(pairs[i+n].start==a->start&&pairs[i+n].epoch==a->epoch&&pairs[i+n].end==a->end);
                n++;
            }
            contrast(a,n);
            i+=n;
        }
        ll_step(&sea,28800-s.tick);
        assert(ll_valid(&sea));
        fprintf(endpoints,"%d,%d,%d,%d,%u,%u,%u\n",p->seed,p->social,s.tick,s.epoch,ll_hash(&sea),ll_tide_hash(&sea),ll_social_hash(&sea));
    }
    assert(!ferror(results)&&!ferror(endpoints)&&!fclose(results)&&!fclose(endpoints));
    return 0;
}
