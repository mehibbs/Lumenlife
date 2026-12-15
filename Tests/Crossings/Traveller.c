// Search completed movement receipts, then verify a chosen clip on copies.
// No renderer or camera data enters discovery, bank labels or comparison.
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#include "../../Source/Lumenlife/CrossingBanks.h"
#ifdef NDEBUG
#error Enable the traveller checks
#endif

enum { WINDOW=LL_FOOTING_TICKS, END_TICK=28800 };
_Static_assert(CROSSING_SAMPLES==WINDOW+1,"Keep one preceding completed point");
typedef struct {
    CrossingPoint p;
    int level,piece,peer,feet,users,holding,charged,received;
    float cost,shade,grip,carry;
} Row;
typedef struct { Row rows[CROSSING_SAMPLES]; int size,next; } History;
typedef struct {
    CrossingTrack track;
    int first,last,receipts,wetReceipts,feet,users,held,firstHeld;
    int shaded,unknown,gap,back,changed;
    double cost,shade,grip,carry;
} Clip;
typedef struct {
    unsigned seed,rules;
    int id,birth,first,event,last,piece,peer;
    unsigned world,tide;
} Site;

static int pilot(unsigned seed,unsigned rules){
    return (seed==709||(seed>=71001&&seed<=71004))&&
           (rules==LL_RULE_FOOTING||rules==LL_RULE_FOOTING_FLOW);
}
static int valid_site(const Site *key){
    return pilot(key->seed,key->rules)&&key->id>0&&key->birth>=-24*HZ&&key->birth<=key->first&&
           key->first>=0&&key->first<key->event&&key->event<=key->last&&
           key->last<=END_TICK&&key->last-key->first<=WINDOW&&
           ((!key->piece&&!key->peer)||(key->piece>0&&key->piece<=MAT_MAX&&
             key->peer>0&&key->peer<=MAT_MAX&&key->piece!=key->peer));
}
static int matches(const Site *key,const LLShoreScope *scope,const Row *row,unsigned world,unsigned tide){
    return scope->complete==1&&scope->version==LL_FOOTING_ABI&&scope->rules==key->rules&&
           scope->seed==key->seed&&scope->epoch==1&&row->p.epoch==1&&scope->tick==key->event&&
           row->p.tick==key->event&&row->p.id==key->id&&row->p.birth==key->birth&&
           row->piece==key->piece&&row->peer==key->peer&&key->world==world&&key->tide==tide;
}

static CrossingBanks banks;
static LLContext observed,alternative,plain;
static LLFootingTick stepRecord[2];
static LLShoreTick hand[2];
static History history[MAX];
static History *slots[MAX];

static const Row *at(const History *h,int i){
    assert(i>=0&&i<h->size);
    return h->rows+(h->next+CROSSING_SAMPLES-h->size+i)%CROSSING_SAMPLES;
}
static int same_life(const CrossingPoint *a,const CrossingPoint *b){
    return a->epoch==b->epoch&&a->id==b->id&&a->birth==b->birth;
}
static void append(History *h,Row r){
    if(h->size){
        const CrossingPoint *last=&at(h,h->size-1)->p;
        if(!same_life(last,&r.p)||r.p.tick!=last->tick+1)h->size=0;
    }
    h->rows[h->next]=r;
    h->next=(h->next+1)%CROSSING_SAMPLES;
    if(h->size<CROSSING_SAMPLES)h->size++;
}
static Clip measure(const History *h){
    Clip c={0};
    int shade=0,gap=0;
    for(int i=0;i<h->size;i++){
        const Row *r=at(h,i);
        assert(crossing_sample(&banks,&c.track,&r->p));
        if(!i)continue;
        if(r->level!=banks.level&&!c.changed)c.changed=r->p.tick;
        if(r->piece&&!c.first)c.first=r->p.tick;
        if(r->piece)c.last=r->p.tick;
        c.receipts+=r->received;
        if(r->received){
            const CrossingPoint *start=&at(h,i-1)->p;
            float above;
            c.wetReceipts+=crossing_bank_at(&banks,start->x,start->y,&above)==0;
        }
        c.feet+=r->feet;
        if(r->users>c.users)c.users=r->users;
        if(r->holding){
            if(!c.held)c.firstHeld=r->p.tick;
            c.held++;
        }
        c.cost+=r->cost;c.grip+=r->grip;c.carry+=r->carry;
        // A hole in the record is never evidence of an uncovered step.
        if(r->shade<0){c.unknown++;shade=gap=0;}
        else if(r->shade>0){
            c.shade+=r->shade;c.shaded++;
            if(gap&&!c.gap){c.gap=gap;c.back=r->p.tick;}
            shade=1;gap=0;
        }else if(r->received)shade=gap=0;
        else if(shade&&!gap)gap=r->p.tick;
    }
    if(c.unknown)c.shade=-1;
    return c;
}

static void advance_sample(LLContext *ctx,int arm,const LLFootingOmit *omit){
    LLFootingTick *f=stepRecord+arm;
    LLShoreTick *q=hand+arm;
    int t=ctx->state.tick+1;
    assert(omit?ll_footing_masked_step(ctx,omit,f,q):ll_footing_step(ctx,f,q));
    const LLShoreScope *a=&f->scope,*b=&q->scope;
    assert(activeContext==ctx&&s.tick==t&&a->complete&&b->complete);
    assert(a->version==LL_FOOTING_ABI&&b->version==LL_SHORE_ABI&&a->tick==t&&b->tick==t);
    assert(a->seed==ctx->seed&&b->seed==a->seed&&a->rules==ll_rules(ctx)&&b->rules==a->rules);
    assert(a->epoch==s.epoch&&b->epoch==a->epoch&&f->count>=0&&f->count<=MAX);
    assert(f->pieces>=0&&f->pieces<=MAT_MAX&&q->efforts>=0&&q->efforts<=MAX);
    assert(f->masked==!!omit);
}
static CrossingPoint completed(Mote *a){
    return (CrossingPoint){s.tick,s.epoch,a->id,a->birth,a->x,a->y,rBody(a),a->angle};
}
static const LLFootingActor *receipt(const LLFootingTick *f,const Mote *a){
    for(int i=0;i<f->count;i++)if(f->actor[i].id==a->id){
        const LLFootingActor *r=f->actor+i;
        assert(r->birth==a->birth&&!r->died&&r->x1==a->x&&r->y1==a->y);
        return r;
    }
    return NULL; // newborn, no incoming movement
}
static int users_on(const LLFootingTick *f,int piece){
    int users=0;
    for(int i=0;i<f->count;i++)for(int j=0;j<LL_FOOTING_FEET;j++){
        const LLFootingFoot *p=f->actor[i].foot+j;
        if(p->piece==piece&&p->load>0){users++;break;}
    }
    return users;
}
static Row movement(Mote *a,const LLFootingActor *r,int arm){
    const LLFootingTick *f=stepRecord+arm;
    const LLShoreTick *q=hand+arm;
    Row row={0};
    row.p=completed(a);row.level=f->level;
    row.cost=r->cost;row.shade=r->shadeKnown?r->shade:-1;
    assert(isfinite(row.cost)&&row.cost>=0&&(!r->shadeKnown||(isfinite(r->shade)&&r->shade>=0)));
    const LLShoreEffort *e=NULL;
    for(int i=0;i<q->efforts;i++)if(q->effort[i].id==a->id){assert(!e);e=q->effort+i;}
    assert(e&&e->grip>=0&&e->carry>=0&&row.cost>=e->grip+e->carry);
    row.holding=r->held.slot;row.charged=e->piece;row.grip=e->grip;row.carry=e->carry;
    for(int k=0;k<LL_FOOTING_FEET;k++){
        const LLFootingFoot *p=r->foot+k;
        if(!p->piece)continue;
        assert(p->piece>0&&p->piece<=f->pieces&&p->peer>0&&p->peer<=f->pieces);
        const LLFootingBearing *b=f->bearing+p->piece-1,*n=f->bearing+p->peer-1;
        assert(b->reed.slot==p->piece&&n->reed.slot==p->peer&&!b->owner&&!n->owner);
        assert(b->peer==p->peer&&b->wet>0&&n->wet>0&&b->wear0<1&&n->wear0<1);
        assert(p->support>0&&p->load>0&&b->demand>=p->load);
        int users=users_on(f,p->piece);
        if(users>row.users)row.users=users;
        row.feet++;
        if(!row.piece){row.piece=p->piece;row.peer=p->peer;}
    }
    row.received=r->relief>0&&r->speed>r->baseSpeed;
    assert(!row.received||row.piece);
    return row;
}

// Consider a last firm point, the beginning of contact or a carry, and
// the last shaded step before a verified uncovered gap. Require survival
// and uninterrupted observation for all 128 movements, on a fixed level.
static int candidate(const History *h,Clip *out){
    const Row *pre=at(h,0),*one=at(h,1),*two=at(h,2);
    if(pre->level!=at(h,WINDOW)->level)return 0;
    float dry=0;
    int firm=crossing_ground(&banks,&pre->p,&dry)>0&&dry>=.74f;
    int leaves=firm&&!(crossing_ground(&banks,&one->p,&dry)>0&&dry>=.74f);
    int contact=one->piece&&(one->piece!=pre->piece||one->peer!=pre->peer);
    int carrying=one->holding&&one->holding!=pre->holding;
    int gap=one->shade>0&&two->shade==0;
    if(!leaves&&!contact&&!gap&&!carrying)return 0;
    *out=measure(h);
    const CrossingTrack *t=&out->track;
    return !out->changed&&(contact||(gap&&out->gap)||(carrying&&out->shaded)||
        (leaves&&t->outcome>0&&t->departure.tick==pre->p.tick));
}
static int event_tick(const Clip *c,const History *h){
    return c->first?c->first:at(h,1)->p.tick;
}
static void write_candidate(FILE *rows,const History *h,const Clip *c){
    const CrossingTrack *t=&c->track;
    const CrossingPoint *p=&at(h,0)->p;
    int event=event_tick(c,h);
    const Row *first=at(h,event-p->tick);
    fprintf(rows,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
            observed.seed,ll_rules(&observed),p->epoch,p->id,p->birth,p->tick,event,banks.level,
            t->outcome,t->fromBank,t->toBank,t->departure.tick,t->entry.tick,t->exit.tick,
            first->piece,first->peer);
    fprintf(rows,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g\n",
            c->first,c->last,c->receipts,c->wetReceipts,c->feet,c->users,c->held,c->firstHeld,
            c->shaded,c->unknown,c->gap,c->back,c->cost,c->shade,c->grip,c->carry);
}
static void find_clips(unsigned seed,unsigned rules,FILE *rows){
    assert(ll_init_rules(&observed,seed,rules));
    for(int i=0;i<MAX;i++)slots[i]=history+i;
    fputs("seed,rules,epoch,id,birth,pre,event,level,outcome,fromBank,toBank,departure,entry,exit,"
          "piece,peer,first,last,receipts,wetReceipts,feet,users,held,firstHeld,shaded,unknown,"
          "gap,back,cost,shade,grip,carry\n",rows);
    int found=0;
    for(int tick=1;tick<=END_TICK;tick++){
        advance_sample(&observed,0,NULL);
        if(!stepRecord->pieces)continue;
        for(int i=0;i<s.n;i++){
            Mote *a=s.life+i;
            const LLFootingActor *r=receipt(stepRecord,a);
            if(!r)continue;
            Row row=movement(a,r,0);
            // Find the history by life identity when a live slot moves.
            for(int j=i;j<MAX;j++){
                History *old=slots[j];
                if(!old->size)continue;
                const CrossingPoint *last=&at(old,old->size-1)->p;
                if(same_life(last,&row.p)&&last->tick==tick-1){
                    slots[j]=slots[i];slots[i]=old;break;
                }
            }
            History *h=slots[i];
            append(h,row);
            if(h->size!=CROSSING_SAMPLES)continue;
            const Row *pre=at(h,0);
            if(!banks.ready||banks.level!=pre->level)
                assert(crossing_banks(&banks,topo,sizeof topo,pre->level,pre->p.x,pre->p.y));
            Clip c;
            if(candidate(h,&c)){write_candidate(rows,h,&c);found++;}
        }
    }
    assert(ll_valid(&observed));
    printf("PASS %u through %d, %d clip starts, world %u tide %u\n",
           seed,END_TICK,found,ll_hash(&observed),ll_tide_hash(&observed));
}

static Mote *subject(int id,int birth){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id&&s.life[i].birth==birth)return s.life+i;
    return NULL;
}
static int stationary(const LLFootingBearing *b){
    const LLFrond *p=s.materials.pieces+b->reed.slot-1;
    return !p->owner&&!b->owner&&p->born==b->reed.born&&p->revision==b->revision&&
           p->grabTick==b->grabTick&&p->x==b->pose.x&&p->y==b->pose.y&&p->angle==b->pose.angle;
}
static void foreground(Mote *m,const LLFootingActor *r){
    float nearest=3000;
    int other=0,nearby=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(m==a)continue;
        float gap=root(d2(m->x,m->y,a->x,a->y))-rBody(a)-rBody(m);
        if(gap<nearest){nearest=gap;other=a->id;}
    }
    for(int i=0;i<s.materials.count;i++)nearby+=mat_separation(m->x,m->y,s.materials.pieces+i)<sq(45);
    printf("Nearest body %d disk clearance %.4f, %d shafts within 45, held birth %d pair %d, load %.4f\n",
           other,nearest,nearby,r->held.born,r->heldPair,r->weight);
    for(int k=0;k<LL_FOOTING_FEET;k++)if(r->foot[k].piece){
        const LLFootingFoot *f=r->foot+k;
        const LLFootingBearing *p=stepRecord->bearing+f->piece-1,*q=stepRecord->bearing+f->peer-1;
        printf("Foot %d at %.4f %.4f load %.6f, slot/birth/rev/grab/maker %d/%d/%d/%d/%d + %d/%d/%d/%d/%d "
               "stationary %d/%d, users %d, demand %.6f\n",
               k,f->x,f->y,f->load,p->reed.slot,p->reed.born,p->revision,p->grabTick,p->maker,
               q->reed.slot,q->reed.born,q->revision,q->grabTick,q->maker,
               stationary(p),stationary(q),users_on(stepRecord,f->piece),p->demand);
    }
}
static void describe_trip(const History *h,const CrossingTrack *tr){
    if(!tr->toBank)return;
    int wet=0,receipts=0;
    double cost=0,shade=0;
    int unknown=0;
    for(int i=1;i<h->size;i++){
        const Row *r=at(h,i);
        if(r->p.tick<=tr->departure.tick||r->p.tick>tr->exit.tick)continue;
        cost+=r->cost;shade+=r->shade;unknown|=r->shade<0;
        const CrossingPoint *p=&at(h,i-1)->p;
        float above;
        if(crossing_bank_at(&banks,p->x,p->y,&above)==0){wet++;receipts+=r->received;}
    }
    assert(wet==tr->wet);
    printf("Trip departure (%.4f %.4f) entry (%.4f %.4f) arrival (%.4f %.4f) "
           "wet relief %d/%d, debit %.7f shade %.7f\n",tr->departure.x,tr->departure.y,
           tr->entry.x,tr->entry.y,tr->exit.x,tr->exit.y,receipts,wet,cost,unknown?-1:shade);
}
static int compare_clip(Site site,int verify,FILE *rows){
    unsigned seed=site.seed,rules=site.rules;
    int id=site.id,birth=site.birth,pre=site.first,event=site.event;
    assert(ll_init_rules(&observed,seed,rules));
    ll_step(&observed,pre);
    Mote *a=subject(id,birth);
    if(!a||!ll_valid(&observed)||(verify&&s.epoch!=1))return 0;
    assert(crossing_banks(&banks,topo,sizeof topo,coast(),a->x,a->y));
    alternative=plain=observed;
    LLFootingOmit omit={{LL_FOOTING_ABI,rules,seed,s.epoch,event,1},id,birth};
    Row start={0};
    start.p=completed(a);start.level=banks.level;
    append(history,start);append(history+1,start);
    printf("Pre %d epoch %d level %d at %.5f %.5f heading %.5f energy %.6f\n",
           pre,s.epoch,banks.level,a->x,a->y,a->angle,a->energy);
    fputs("arm,tick,x,y,angle,radius,energy,cost,shade,grip,carry,held,chargedPiece,weight,baseSpeed,speed,"
          "relief,wear,feet,piece,peer,users,received,assist,heldBirth,pair,slip,x0,y0,heading0,energy0,holdingAfter\n",rows);
    unsigned world=0,tide=0;
    int piece=0,peer=0,diverged=0;
    float endEnergy[2]={0};
    for(int t=pre+1;t<=site.last;t++){
        const LLFootingActor *actor[2];
        for(int arm=0;arm<2;arm++){
            LLContext *ctx=arm?&alternative:&observed;
            advance_sample(ctx,arm,arm&&t>=event?&omit:NULL);
            Mote *m=subject(id,birth);
            if(!m||s.epoch!=omit.scope.epoch)return 0;
            const LLFootingActor *r=receipt(stepRecord+arm,m);
            assert(r);
            actor[arm]=r;
            endEnergy[arm]=m->energy;
            Row row=movement(m,r,arm);
            const Row *prev=at(history+arm,t-pre-1);
            assert(r->x0==prev->p.x&&r->y0==prev->p.y);
            append(history+arm,row);
            fprintf(rows,"%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%.9g,"
                    "%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%.9g,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d\n",
                    arm,t,m->x,m->y,m->angle,row.p.radius,m->energy,row.cost,row.shade,row.grip,row.carry,
                    r->held.slot,row.charged,
                    r->weight,r->baseSpeed,r->speed,r->relief,r->wear,
                    row.feet,row.piece,row.peer,row.users,row.received,m->assist,
                    r->held.born,r->heldPair,r->contact>0?r->slip:-1,r->x0,r->y0,r->angle,r->energy0,m->holding);
            if(arm&&t>=event)assert(!r->relief&&r->speed==r->baseSpeed&&!r->wear);
            if(!arm&&t==event){
                piece=row.piece;peer=row.peer;
                world=ll_hash(ctx);tide=ll_tide_hash(ctx);
                if(verify){
                    if(!matches(&site,&stepRecord->scope,&row,world,tide))return 0;
                    if(piece&&(!stationary(stepRecord->bearing+piece-1)||!stationary(stepRecord->bearing+peer-1)))
                        return 0;
                }
                printf("Event %.5f %.5f heading %.5f, held %d, %.5f -> %.5f, shade %.7f\n",
                       m->x,m->y,m->angle,r->held.slot,r->baseSpeed,r->speed,row.shade);
                foreground(m,r);
            }
        }
        if(t==event-1)assert(!memcmp(&observed,&alternative,sizeof observed));
        if(t==event){
            ll_step(&plain,event-pre);
            assert(!memcmp(&observed,&plain,sizeof plain));
            const LLFootingActor *r=actor[0],*q=actor[1];
            assert(r->x0==q->x0&&r->y0==q->y0&&r->energy0==q->energy0&&r->baseSpeed==q->baseSpeed);
            assert(!memcmp(r->foot,q->foot,sizeof r->foot)&&stepRecord[0].pieces==stepRecord[1].pieces);
            for(int j=0;j<stepRecord->pieces;j++)
                assert(stepRecord[0].bearing[j].demand==stepRecord[1].bearing[j].demand);
        }
        if(!diverged&&observed.state.rng!=alternative.state.rng)diverged=t;
    }
    ll_step(&plain,site.last-event);
    assert(!memcmp(&observed,&plain,sizeof plain)&&ll_valid(&observed)&&ll_valid(&alternative));
    for(int arm=0;arm<2;arm++){
        Clip c=measure(history+arm);
        const CrossingTrack *tr=&c.track;
        if(c.changed||(!arm&&event_tick(&c,history)!=event))return 0;
        printf("Arm %d outcome %d bank %d->%d departure %d wet %d exit %d, receipts %d wet %d feet %d users %d "
               "held %d cost %.7f shade %.7f unknown %d gap %d..%d grip %.7f carry %.7f end energy %.6f\n",
               arm,tr->outcome,tr->fromBank,tr->toBank,tr->departure.tick,tr->entry.tick,tr->exit.tick,
               c.receipts,c.wetReceipts,c.feet,c.users,c.held,c.cost,c.shade,c.unknown,c.gap,c.back,c.grip,c.carry,
               endEnergy[arm]);
        describe_trip(history+arm,tr);
    }
    printf("PASS first RNG difference %d, {%u,%u,%d,%d,%d,%d,%d,%d,%d,%uu,%uu}\n",
           diverged,seed,rules,id,birth,pre,event,site.last,piece,peer,world,tide);
    return 1;
}

static void check_keys(void){
    Site key={709,LL_RULE_FOOTING,5,2,100,102,228,15,24,3712000001u,2111000001u};
    LLShoreScope scope={LL_FOOTING_ABI,key.rules,key.seed,1,key.event,1};
    Row r={0};
    r.p=(CrossingPoint){key.event,1,key.id,key.birth,900,600,10,0};
    r.piece=key.piece;r.peer=key.peer;
    assert(valid_site(&key)&&matches(&key,&scope,&r,key.world,key.tide));
    assert(!matches(&key,&scope,&r,key.world+1,key.tide));
    assert(!matches(&key,&scope,&r,key.world,key.tide+1));
    for(int i=0;i<8;i++){
        Site wrong=key;
        switch(i){
            case 0: wrong.event=key.first;break;
            case 1: wrong.last++;break;
            case 2: wrong.last=key.event-1;break;
            case 3: wrong.piece=wrong.peer;break;
            case 4: wrong.peer=MAT_MAX+1;break;
            case 5: wrong.rules=LL_RULE_WORKING_SHORE_V1;break;
            case 6: wrong.birth=wrong.first+1;break;
            case 7: wrong.piece=0;break;
        }
        assert(!valid_site(&wrong));
    }
    scope.complete=0;assert(!matches(&key,&scope,&r,key.world,key.tide));scope.complete=1;
    scope.epoch++;assert(!matches(&key,&scope,&r,key.world,key.tide));scope.epoch--;
    r.p.id++;assert(!matches(&key,&scope,&r,key.world,key.tide));r.p.id--;
    r.p.birth++;assert(!matches(&key,&scope,&r,key.world,key.tide));r.p.birth--;
    r.p.tick++;assert(!matches(&key,&scope,&r,key.world,key.tide));r.p.tick--;
    r.piece=key.peer;r.peer=key.piece;assert(!matches(&key,&scope,&r,key.world,key.tide));
    puts("PASS rejected bad windows, rule, scope, traveller, birth, tick, ordered pair and both checksums");
}

static void check_history(void){
    // Fixed records only. The centre stays dry throughout these gaps.
    memset(observed.terrain,130,sizeof observed.terrain);
    assert(crossing_banks(&banks,observed.terrain,CROSSING_MAP,120,700,400));
    History h={0};
    Row row={0};
    row.p=(CrossingPoint){10,1,7,3,700,400,12,0};row.level=120;
    for(int i=0;i<CROSSING_SAMPLES;i++){
        row.p.tick++;
        row.shade=i==1||i==5?.01f:0;
        append(&h,row);
    }
    Clip c;
    assert(candidate(&h,&c)&&c.gap==13&&c.back==16&&!c.first&&!c.track.entry.tick);
    h.rows[3].shade=-1;
    assert(!candidate(&h,&c)&&c.unknown==1&&c.shade==-1&&!c.gap);
    h.rows[3].shade=0;h.rows[3].received=1;h.rows[3].piece=1;
    assert(!candidate(&h,&c)&&!c.gap&&event_tick(&c,&h)==14);
    row.p.tick++;append(&h,row);
    assert(at(&h,0)->p.tick==12);
    row.p.id++;row.p.tick++;append(&h,row);assert(h.size==1);
    row.p.tick+=2;append(&h,row);assert(h.size==1);
    puts("PASS traveller window, known shade gap, missing shade, intervening support and slot reuse");
}
int main(int argc,char **argv){
    setvbuf(stdout,NULL,_IONBF,0);
    if(argc==1){check_keys();check_history();return 0;}
    if(argc!=4&&argc!=8&&argc!=13)return 2;
    long long v[13]={0};
    for(int i=1;i<argc;i++)if(i!=3){
        char *end;
        errno=0;
        v[i]=strtoll(argv[i],&end,10);
        long long high=i>=11?(long long)UINT_MAX:INT_MAX;
        if(errno||end==argv[i]||*end||v[i]<(i==5?-24*HZ:0)||v[i]>high)return 2;
    }
    unsigned seed=(unsigned)v[1],rules=(unsigned)v[2];
    if(!pilot(seed,rules)||v[6]>END_TICK)return 2;
    Site site={seed,rules,(int)v[4],(int)v[5],(int)v[6],(int)v[7],
               argc==13?(int)v[8]:(int)v[6]+WINDOW,(int)v[9],(int)v[10],(unsigned)v[11],(unsigned)v[12]};
    if(argc!=4&&!valid_site(&site))return 2;
    FILE *rows=NULL;
    assert(!fopen_s(&rows,argv[3],"w")&&rows);
    int ok=1;
    if(argc==4)find_clips(seed,rules,rows);
    else ok=compare_clip(site,argc==13,rows);
    assert(!ferror(rows)&&!fclose(rows));
    if(!ok)fputs("Unverified case. Discard the partial trace.\n",stderr);
    return ok?0:1;
}
