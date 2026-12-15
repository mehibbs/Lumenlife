// Active research counters, no changes to native stepping. Only a
// replacement founder needs a scratch population to recover its position
// on its first, already actionable tick.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include <LumenCore/LumenCore.c>
#include "Field.h"
#include "Pickup.h"

typedef struct {
    int era,entry,birth,parent,generation,pairs,mature,death,root,band;
    float bulk,feet,reach,power,originReach,originPower;
    int turn,carried,current,followed,paid,pursued;
    double stolen;
    const Mote *live;
#ifdef FIELD_GROWTH
    LLBlueprintBirth instruction;
#endif
} Life;
typedef struct {
    int actor,tick,slot,born,revision,release,reason;
} Start;
typedef struct {
    int exposure,empty,firstEmpty,quiet,longest,turns,held,peak,carrier,singles,zero;
    int freeHands,attempts,unseen,blocked,misses,retained,starts,releases,moves;
    double singleEnergy,gripCost,loadCost,allGrip,allLoad;
} Counts;

typedef struct {
    LLContext world;
    LLShoreTick receipt;
    Life actors[PEOPLE];
    Start journal[65536];
    Counts counts;
    unsigned rules;
#ifdef FIELD_GROWTH
    unsigned char counters[sizeof lab];
    int exposed,gained,lost,changed;
#endif
} Survey;
static Survey *survey;
#define sea (survey->world)
#define recordTick (survey->receipt)
#define totals (survey->counts)
static LLContext arrival;
static Life *life;
static Start *starts;
static Prior prior[MAX];
static Shaft reeds[MAT_MAX];
static FILE *livesFile,*startsFile,*samplesFile,*auditFile,*edgeFile,*previewFile;
static void select_arm(Survey *arm){
    survey=arm;
    activeContext=&sea;
    life=arm->actors;
    starts=arm->journal;
}

static void admit(const Mote *a){
    assert(a->id>0 && a->id<PEOPLE && a->parent>=0 && a->parent<a->id);
    Life *p=life+a->id;
    assert(!p->era && (!a->parent || (a->birth==s.tick && !a->holding)));
    float h=elevation(a->x,a->y)-coast();
    p->band=h< -24?1:h<=0?2:h<=8?3:h<=32?4:5;
    p->era=s.epoch;p->entry=s.tick;p->birth=a->birth;p->parent=a->parent;p->generation=a->gen;
    p->bulk=a->gene[2];p->feet=a->gene[5];p->pairs=legs((Mote*)a);
    p->mature=p->birth+maturity((Mote*)a);
    p->reach=a->reach;p->power=a->power;p->originReach=a->originReach;p->originPower=a->originPower;
    p->root=p->parent?life[p->parent].root:a->id;
    assert(p->root && life[p->root].era==p->era && !life[p->parent].death);
#ifdef FIELD_GROWTH
    assert(ll_blueprint_birth(activeContext,a->id,&p->instruction));
    assert(p->instruction.version==LL_BLUEPRINT_ABI && p->instruction.rules==survey->rules &&
        p->instruction.id==a->id && p->instruction.birth==a->birth && p->instruction.epoch==p->era &&
        p->instruction.seed==sea.seed && p->instruction.parent==a->parent);
#endif
}
static int before(void){
    totals.exposure+=s.n;
    // On an empty sea the initialisation phase precedes movement. No
    // decision or contact is evaluated on this temporary population.
    if(!s.n && s.tick+1>=s.wipe){
        arrival=sea;
        activeContext=&arrival;
        s.tick++;
        night=darkness();
        zone_step();
        populate(30);
        for(int i=0;i<s.n;i++)admit(&s.life[i]);
    }
    int count=s.n;
    for(int i=0;i<count;i++){
        const Mote *a=s.life+i;
        prior[i]=(Prior){a->id,a->holding,activeContext==&arrival?-1:s.tick,a->x,a->y,a->angle};
        life[a->id].live=NULL;
    }
    activeContext=&sea;
    const LLMaterials *m=&s.materials;
    for(int j=0;j<m->count;j++){
        const LLFrond *p=m->pieces+j;
        int degree=(p->links[0]!=0)+(p->links[1]!=0)+(p->links[2]!=0);
        reeds[j]=(Shaft){p->born,p->revision,p->owner,degree,p->x,p->y,p->angle,p->half,cs(p->angle),sn(p->angle)};
    }
    return count;
}
static void read_beats(int head){
    Tide *t=&sea.tide;
    assert(t->beats[t->head].tick!=s.tick);
    totals.quiet=head==t->head?totals.quiet+1:0;
    if(totals.quiet>totals.longest)totals.longest=totals.quiet;
    int meals=0;
    for(int j=head;j!=t->head;j=(j+1)%LL_BEATS){
        const LLBeat *b=t->beats+j;
        assert(b->tick==s.tick && b->a>0 && b->a<=s.serial);
        Life *a=life+b->a;
        assert(a->era==s.epoch && !a->death);
        if(b->kind==LL_LOSS){
            assert(!a->live);
            a->death=s.tick;
        }else if(b->kind==LL_FEED){
            assert(meals<recordTick.meals);
            const LLShoreMeal *meal=recordTick.meal+meals++;
            assert(meal->eater==b->a && meal->absorbed==b->value && b->value>=0);
            totals.singles++;totals.zero+=!b->value;totals.singleEnergy+=b->value;
        }else if(b->kind==LL_PURSUIT || b->kind==LL_TAKE){
            a->stolen+=b->value;
            if(b->kind==LL_PURSUIT){
                assert(b->b>0 && b->b<=s.serial);
                a->followed++;a->paid+=b->value>0;life[b->b].pursued++;
            }
        }else if(b->kind==LL_BUD)assert(a->parent==b->b && a->entry==s.tick);
    }
    assert(meals==recordTick.meals);
}
static void living(void){
    if(!s.n){
        totals.empty++;
        if(!totals.firstEmpty)totals.firstEmpty=s.tick;
    }
    int held=0;
    for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        Life *p=life+a->id;
        if(!p->era)admit(a);
        assert(!p->live && !p->death && p->era==s.epoch && p->birth==a->birth &&
               p->reach==a->reach && p->power==a->power && p->parent==a->parent);
#ifdef FIELD_GROWTH
        const BlueprintGene *g=sea.blueprint.gene+j;
        const LLBlueprintBirth *b=&p->instruction;
        assert(g->id==a->id && g->origin==b->origin && g->parentOrigin==b->parentOrigin &&
                g->inherited==b->inherited && g->delta==b->delta && g->units==b->units);
#endif
        p->live=a;
        const int turn=(a->motor[0]>.7f)-(a->motor[0]<-.7f);
        p->turn=turn*p->turn>0?p->turn+turn:turn;
        totals.turns+=abs(p->turn)>=96;
        if(!a->holding)continue;
        held++;
        if(++p->carried>life[totals.carrier].carried)totals.carrier=a->id;
        const LLFrond *r=s.materials.pieces+a->holding-1;
        assert(r->owner==a->id);
    }
    if(held>totals.peak)totals.peak=held;
    totals.held+=held;
}

// A complete frame still has the heading after the turn. Contact and
// hauling may have changed both centres. Restore neither from that frame.
static void sample(const Prior *pre,const LLShoreEffort *e,Hand hand,Choice choice,float stage){
    const Life *p=life+pre->id;
    const Mote *a=p->live;
    const int j=choice.slot;
    const Shaft *r=reeds+j-1;
    const float parent=p->parent?life[p->parent].reach:a->reach;
    const Hand swap=tip(pre,a->angle,p->bulk,stage,parent);
    const Choice other=closest(swap,reeds,s.materials.count);
    float offset;
    float distance=sqrtf(separation(swap,r,&offset));
    const LLFrond *end=s.materials.pieces+j-1;
    assert(r->born==end->born && r->revision==end->revision && end->grabTick==s.tick);
    assert(choice.along==end->grabOffset);
    fprintf(samplesFile,"%u,100,%d,%d,%d,%d,%d,%d,%d,%d,1,1,%d,%d,%d,",
        sea.seed,s.epoch,a->id,a->birth,s.tick,j,r->born,r->revision,end->grabTick,pre->frame,p->mature,p->pairs);
    fprintf(samplesFile,"%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,",
        a->reach,a->power,stage,pre->x,pre->y,pre->angle,a->angle,hand.x,hand.y,hand.radius);
    fprintf(samplesFile,"%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,",
        r->x,r->y,r->angle,r->half,choice.along,hand.radius-sqrtf(choice.distance2),
        a->x,a->y,a->grip,e->grip,e->carry);
    fprintf(samplesFile,"%d,%.9g,%.9g,%d\n",p->parent,parent,swap.radius-distance,other.slot);
}

static Hand developed(const Prior *pre,const Mote *a,const Life *p,float reach,float d){
    float stage=(float)(s.tick-p->birth)/(p->mature-p->birth);
    if(stage>1)stage=1;
    if(!d)return tip(pre,a->angle,p->bulk,stage,reach);
    const float body=(7.4f+9*p->bulk)*(.65f+.35f*stage);
    const float attachment=.49f+.105f*a->gene[0];
    const float scale=1.f+stage*d;
    // Subtract in body radii before scaling to native lengths. Subtracting
    // two already rounded world lengths shifts #66's anchor at 7772.
    const float extension=body*((1.06f+.52f*reach)-attachment);
    const float arm=body*attachment+extension*scale;
    return (Hand){pre->x+arm*cs(a->angle),pre->y+arm*sn(a->angle),(6.f+9.f*reach)/sqrtf(scale)};
}

// A constructed instruction at an observed pose. The centre veto is an
// independent condition even if the clamped projection is in range.
static void edge_case(const Prior *pre,const Mote *a,const Life *p){
    assert(a && !pre->held && s.materials.count>=178);
    Hand hand=developed(pre,a,p,a->reach,3.f/32);
    const Shaft *r=reeds+177;
    float axial;
    const float d=separation(hand,r,&axial);
    const Choice winner=closest(hand,reeds,s.materials.count);
    fprintf(edgeFile,"%u,100,%d,%d,%d,%d,178,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d\n",
        sea.seed,s.epoch,a->id,a->birth,s.tick,r->born,r->revision,3.f/32,hand.x,hand.y,
        d,hand.radius*hand.radius,centre2(hand,r),extent2(hand,r),axial,winner.slot);
    assert(!r->owner && d<hand.radius*hand.radius && centre2(hand,r)>extent2(hand,r) && winner.slot!=178);
}

// Find the nearest free shaft on the unaltered pose without any later
// frame or target ID. Compare the same shaft with all competitors still
// present. Phase 0 is the actual post-turn action, 1 the paused frame.
static void preview(const Prior *pre,const Life *p,int phase){
    const Mote *a=p->live;
    assert(a && !pre->held && !a->holding && p->parent);
    Shaft completed[MAT_MAX];
    const Shaft *pool=reeds;
    if(phase){
        for(int i=0;i<s.materials.count;i++){
            const LLFrond *r=s.materials.pieces+i;
            completed[i]=(Shaft){r->born,r->revision,r->owner,0,r->x,r->y,r->angle,r->half,cs(r->angle),sn(r->angle)};
        }
        pool=completed;
    }
    Hand actual=developed(pre,a,p,p->reach,0);
    int target=-1;
    float best=1e20f;
    for(int j=0;j<s.materials.count;j++){
        if(pool[j].owner)continue;
        float offset;
        float d=separation(actual,pool+j,&offset);
        if(d<best){target=j;best=d;}
    }
    assert(target>=0);
    const Shaft *r=pool+target;
    for(int parent=0;parent<=1;parent++)for(int growth=0;growth<=1;growth++){
        float reach=parent?life[p->parent].reach:p->reach;
        float d=growth*.125f;
        Hand hand=developed(pre,a,p,reach,d);
        float offset,dist=separation(hand,r,&offset);
        Choice winner=closest(hand,pool,s.materials.count);
        fprintf(previewFile,"%u,100,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
            "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d\n",sea.seed,p->era,a->id,a->birth,s.tick,phase,
            target+1,r->born,r->revision,parent?p->parent:a->id,reach,d,a->grip,pre->x,pre->y,a->angle,r->x,r->y,
            r->angle,r->half,hand.x,hand.y,hand.radius,hand.radius-sqrtf(dist),offset,
            centre2(hand,r)<=extent2(hand,r),winner.slot,a->grip>.15f);
    }
}

#ifdef FIELD_GROWTH
static void matched(const Prior *pre,const Life *p,const LLShoreEffort *e,Hand hand,Choice choice);
#endif
static void pickups(int people){
    const LLMaterials *m=&s.materials;
    const LLShoreTick *log=&recordTick;
    assert(log->efforts==(m->count?people:0));
    for(int j=0;j<m->count;j++){
        // A newly deposited or regrown reed has no pre-tick counterpart.
        // Its origin is immutable within this instance.
        const LLFrond *r=m->pieces+j;
        if(r->born==s.tick)reeds[j]=(Shaft){s.tick,0,0,0,r->originX,r->originY,r->originAngle,
            r->half,cs(r->originAngle),sn(r->originAngle)};
        assert(r->born==reeds[j].born);
    }
    totals.moves+=log->effects;
    int hauls=0,retained=0;
    for(int i=0;i<log->efforts;i++){
        const LLShoreEffort *e=log->effort+i;
        const Prior *pre=prior+i;
        assert(pre->id==e->id && e->piece>=0 && e->piece<=m->count);
        Life *p=life+pre->id;
        const Mote *a=p->live;
        if(survey->rules==100 && sea.seed==71038 && s.tick==5254 && pre->id==52)edge_case(pre,a,p);
        if(survey->rules==100 && sea.seed==71038 && (s.tick==5302 || s.tick==5504) && pre->id==56){
            preview(pre,p,0);
            Prior end={a->id,a->holding,s.tick,a->x,a->y,a->angle};
            preview(&end,p,1);
        }
        assert(a || p->death==s.tick);
        assert(!p->parent || s.tick>p->entry);
        if(a){
            const float g=a->grip>0?a->grip:0;
            assert(e->grip==.011f*(g*g)/16);
        }
        totals.allGrip+=e->grip;totals.allLoad+=e->carry;
        if(!pre->held){
            totals.freeHands++;
            // Even an actor dying before the completed frame left a paid
            // effort. Recover the threshold, never infer a missing heading.
            int trying=e->grip>.011f*(.15f*.15f)/16;
            assert(!a || trying==(a->grip>.15f));
            assert(trying || !e->piece);
            if(trying){
                totals.attempts++;
                totals.misses+=!e->piece;
                if(!a)totals.unseen++;
                else {
                    float stage=(float)(s.tick-p->birth)/(p->mature-p->birth);
                    if(stage>1)stage=1;
#ifdef FIELD_GROWTH
                    const Hand hand=developed(pre,a,p,p->reach,p->instruction.applied/32.f);
#else
                    const Hand hand=tip(pre,a->angle,p->bulk,stage,p->reach);
#endif
                    const Choice choice=closest(hand,reeds,m->count);
                    assert(choice.slot==e->piece);
#ifdef FIELD_GROWTH
                    if(p->instruction.applied)matched(pre,p,e,hand,choice);
#endif
                    totals.blocked+=!choice.slot && choice.occupied;
                    if(choice.slot){
#ifdef FIELD_GROWTH
                        if(choice.along!=m->pieces[choice.slot-1].grabOffset){
                            LLBlueprintBody b;
                            assert(ll_blueprint_body(&sea,a->id,&b));
                            fprintf(stderr,"offset mismatch %u/%u/%d #%d reed %d, %.9g vs %.9g, "
                                "prior %.9g %.9g, facing %.9g %.9g, radius %.9g stage %.9g reach %.9g "
                                "swift %.9g hip %.9g d %.9g ext %.9g, end %.9g %.9g shoulder %.9g %.9g "
                                "target %.9g %.9g, pre-target %.9g %.9g\n",
                                sea.seed,survey->rules,s.tick,a->id,choice.slot,choice.along,m->pieces[choice.slot-1].grabOffset,
                                pre->x,pre->y,b.fx,b.fy,b.radius,b.stage,b.reach,a->gene[0],b.hipForward,b.d,b.extension,
                                b.x,b.y,b.shoulderX,b.shoulderY,b.targetX,b.targetY,hand.x,hand.y);
                        }
#endif
                        assert(choice.along==m->pieces[choice.slot-1].grabOffset);
                        if(survey->rules==100 && ((sea.seed==71038 && (a->id==46 || a->id==51 || a->id==56)) ||
                           (sea.seed==71013 && a->id==67)))sample(pre,e,hand,choice,stage);
                    }
                }
            }
        }else assert(pre->held==e->piece);
        if(!e->piece){
            assert(!e->carry && !e->pair && !p->current && (!a || !a->holding));
            continue;
        }
        assert(hauls<log->hauls);
        int slotKey=e->piece;
        const LLShoreHaul *h=log->haul+hauls++;
        Shaft *r=reeds+slotKey-1;
        const LLFrond *end=m->pieces+slotKey-1;
        assert(h->holder==pre->id && h->reed.slot==slotKey && h->reed.born==r->born &&
            h->pair==1 && e->pair==1 && h->before.x==r->x && h->before.y==r->y && h->before.angle==r->angle);
        const float load=(.028f+.022f*r->links)/(16*(.66f+.58f*p->power));
        assert(e->carry==load);
        if(!pre->held){
            assert(!p->current && !r->owner && end->grabTick==s.tick);
            assert(totals.starts+1<65536);
            p->current=++totals.starts;
            starts[p->current]=(Start){pre->id,s.tick,slotKey,r->born,r->revision};
            totals.retained+=h->release==LL_SHORE_HELD;
            // Later movers compete before any owner releases.
            r->owner=pre->id;
        }
        const int j=p->current;
        assert(j && r->owner==pre->id && starts[j].slot==slotKey &&
               starts[j].born==r->born && starts[j].tick==end->grabTick);
        if(h->release==LL_SHORE_HELD){
            assert(a && a->holding==slotKey && end->owner==pre->id);
            totals.gripCost+=e->grip;totals.loadCost+=load;retained++;
        }else{
            assert(h->release>=LL_SHORE_RELEASE_GRIP && h->release<=LL_SHORE_RELEASE_DEATH);
            assert((!a || !a->holding) && !end->owner);
            totals.releases++;
            starts[j].release=s.tick;starts[j].reason=h->release;
            p->current=0;
        }
    }
    assert(hauls==log->hauls && totals.starts==m->grips && totals.starts-totals.releases==retained);
}

// Original main feeding screen. Only completed lives and elapsed time.
static int feeding(void){
    static int change[LAST_TICK+1][2];
    memset(change,0,sizeof change);
    for(int id=1;id<=s.serial;id++){
        const Life *p=life+id;
        double income=p->stolen+lab.byId[id];
        if(p->death<=p->entry+960 || income<30)continue;
        int side;
        if(p->paid>=2 && p->stolen>=income*.5)side=0;
        else if(p->pursued>=2 && !p->followed && p->stolen<=income*.1)side=1;
        else continue;
        change[p->entry+960][side]++;
        change[p->death][side]--;
    }
    int n=0,left=0,right=0;
    for(int t=1;t<=s.tick;t++){
        left+=change[t][0];right+=change[t][1];
        n+=left>=3 && right>=3;
    }
    assert(!left && !right);
    return n;
}
static int ascending(const void *x,const void *y){
    float a=*(const float*)x,b=*(const float*)y;
    return (a>b)-(a<b);
}
static void audit(void){
    int roots[31]={0},original=0,squares=0,lines=0;
    float values[MAX]={0};
    double energy=0;
    for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        const int rootId=life[a->id].root;
        if(rootId<=30){roots[rootId]++;original++;}
        values[j]=a->energy;energy+=values[j];
    }
    for(int i=1;i<=30;i++){
        lines+=roots[i]>0;squares+=roots[i]*roots[i];
    }
    qsort(values,s.n,sizeof(float),ascending);
    const int last=s.n?s.n-1:0;
    const Counts *c=&totals;
    assert(c->allGrip>=c->gripCost && c->allLoad>=c->loadCost && lab.cost>=c->allGrip+c->allLoad);
    hashes(auditFile,&sea);
    fprintf(auditFile,",%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,",
        c->exposure,c->firstEmpty,c->empty,c->longest,lines,squares?(double)original*original/squares:0,
        c->turns,feeding(),s.gifts,s.materials.firstSite,s.materials.shared,lab.decisions,s.materials.placements,
        c->held,c->peak,c->carrier,life[c->carrier].carried,c->singles,c->zero,c->moves);
    fprintf(auditFile,"%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9g,%.9g,%.9g,",
        lab.solo+lab.paired,c->singleEnergy,lab.given,lab.cost+lab.light,lab.light,c->gripCost,c->loadCost,
        energy,values[last/10],values[last/2],values[9*last/10]);
    fprintf(auditFile,"%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f\n",
        c->freeHands,c->attempts,c->unseen,c->misses,c->blocked,c->retained,c->releases,
        c->allGrip,c->allLoad,lab.cost);
}
static void initialise(Survey *arm,unsigned seed,unsigned rules){
    assert(seed>=71001 && seed<=71048);
    memset(arm,0,sizeof *arm);
    arm->rules=rules;
    select_arm(arm);
    configure("active");
    assert(ll_init_rules(&sea,seed,rules));
    for(int i=0;i<s.n;i++)admit(&s.life[i]);
}
static void observe(int t){
    int head=sea.tide.head;
    int people=before();
    assert(ll_shore_step(&sea,&recordTick));
    LLShoreScope scope=recordTick.scope;
    assert(scope.version==LL_SHORE_ABI && scope.complete && scope.rules==survey->rules && scope.seed==sea.seed &&
           scope.epoch==s.epoch && scope.tick==t && s.tick==t && s.serial<PEOPLE);
    living();
    read_beats(head);
    pickups(people);
}
static void ledger(void){
    const unsigned seed=sea.seed;
    for(int id=1;id<=s.serial;id++){
        Life *p=life+id;
        assert(p->era && (!!p->death != !!p->live));
#ifdef FIELD_GROWTH
        const LLBlueprintBirth *b=&p->instruction;
        fprintf(livesFile,"%u,%d,%d,%d,%u,%d,%d,%d,%d,",survey->rules,b->origin,b->parentOrigin,
            b->operation,b->mutationKey,b->inherited,b->delta,b->units,b->applied);
#endif
        fprintf(livesFile,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            seed,p->era,id,p->birth,p->entry,p->death,p->parent,p->generation,p->root,p->pairs,p->mature,p->band,
            p->bulk,p->feet,p->reach,p->power,p->originReach,p->originPower);
    }
    for(int j=1;j<=totals.starts;j++){
        const Start *g=starts+j;
        const Life *p=life+g->actor;
        fprintf(startsFile,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,1,1,%d,%d\n",seed,survey->rules,p->era,g->actor,p->birth,
            g->tick,g->slot,g->born,g->revision,g->tick,g->release,g->reason);
    }
    printf("PASS rule %u seed %u through %d, %d admissions, %d retained starts\n",
        survey->rules,seed,s.tick,s.serial,totals.retained);
    fflush(stdout);
}

static void open_ledger(void){
    livesFile=table("Lives.csv",
#ifdef FIELD_GROWTH
        "rules,origin,parentOrigin,operation,mutationKey,inherited,delta,units,applied,"
#endif
        "seed,era,id,birth,entry,death,parent,generation,root,pairs,mature,band,"
        "bulk,feet,reach,power,originReach,originPower");
    startsFile=table("Starts.csv","seed,rules,era,id,birth,tick,slot,born,revision,grabTick,pair,tip,release,reason");
    auditFile=table("Audit.csv",PIN_KEYS ",bodyTicks,firstEmpty,emptyTicks,longestQuietTicks,lines,effective,"
        "turnTicks,overlapTicks,gifts,firstSite,shared,decisions,placements,held,peakHeld,topCarrier,topHeld,"
        "singles,zeroMeals,moves,food,singleEnergy,giftEnergy,cost,signalCost,gripCost,loadCost,energy,"
        "energy10,energy50,energy90,freeHands,attempts,unseen,misses,blockedHands,retained,releases,allGrip,allLoad,movement");
}

#ifndef FIELD_GROWTH
static void run(unsigned seed,int last){
    static Survey historical;
    initialise(&historical,seed,100);
    for(int t=1;t<=last;t++){
        observe(t);
        if(pin(seed,t,last))audit();
    }
    ledger();
}

int main(int argc,char **argv){
    int full=argc==2 && !strcmp(argv[1],"Replicate");
    assert(full || (argc==2 && !strcmp(argv[1],"Fixtures")));
    unsigned saved=ll_fp_begin();
    boundaries();
    open_ledger();
    previewFile=table("Preview.csv","seed,rules,era,id,birth,tick,phase,slot,born,revision,source,reach,d,pressure,"
        "x,y,angle,reedX,reedY,reedAngle,half,handX,handY,radius,clearance,offset,centreOK,winner,pressed");
    edgeFile=table("Boundary.csv","seed,rules,era,id,birth,tick,slot,born,revision,d,handX,handY,"
        "projected2,radius2,centre2,extent2,offset,winner");
    samplesFile=table("Poses.csv","seed,rules,era,id,birth,tick,slot,born,revision,grabTick,pair,tip,priorTick,mature,pairs,"
        "reach,power,stage,priorX,priorY,priorAngle,angle,handX,handY,radius,reedX,reedY,reedAngle,half,offset,"
        "clearance,endX,endY,pressure,gripCost,loadCost,parent,swapReach,swapClearance,swapSlot");
    if(full)for(unsigned seed=71001;seed<=71048;seed++)run(seed,LAST_TICK);
    else for(int f=0;f<3;f++)run(fixture[f][0],fixture[f][1]);
    finish(livesFile);finish(startsFile);finish(samplesFile);finish(auditFile);finish(edgeFile);finish(previewFile);
    ll_fp_end(saved);
    return 0;
}
#endif
