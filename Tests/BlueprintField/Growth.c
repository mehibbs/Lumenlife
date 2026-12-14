// Independent comparison of three study copies stepped in lockstep.
#define FIELD_GROWTH 1
#include "Reader.c"

enum { FIXED,MARKER,ACTIVE,ARMS };
static Survey arms[ARMS];
static const unsigned codes[ARMS]={11001,11002,110};
static FILE *changes,*metadata,*divergences,*motion;
static int firstPhysics[ARMS][ARMS],firstRandom[ARMS][ARMS];
typedef struct {
    LLShoreEffect pending[FOOD];
    int count,epoch,gain,loss,both,neither,expired,absent,newEra,blocked,unresolved;
} Mouths;
static Mouths follow[ARMS];

// The realised next-step mouth, with every displacement still in place.
// Compare both light positions against this one observed centre. This
// requires no extra steps. The historical undo-one-move experiment uses
// a different mouth when a displaced light changes the next decision.
static int inside(const LLShoreMouth *a,float x,float y){
    float dx=x-a->x,dy=y-a->y;
    return dx*dx+dy*dy<a->radius*a->radius;
}
static void displacement(Mouths *f){
    const LLShoreTick *log=&recordTick;
    for(int i=0;i<f->count;i++){
        const LLShoreEffect *e=f->pending+i;
        if(s.tick>=(e->light.born/16+87)*16){f->expired++;continue;}
        if(f->epoch!=s.epoch){f->newEra++;continue;}
        int j=0;
        while(j<log->mouths && log->mouth[j].id!=e->holder)j++;
        if(j==log->mouths){f->absent++;continue;}
        const LLShoreMouth *a=log->mouth+j;
        const int old=inside(a,e->fromX,e->fromY),now=inside(a,e->toX,e->toY);
        if(old && now)f->both++;
        else if(old)f->loss++;
        else if(now)f->gain++;
        else f->neither++;
    }
    f->epoch=s.epoch;f->count=log->effects;
    f->blocked+=log->blocked;f->unresolved+=log->unresolved;
    memcpy(f->pending,log->effect,f->count*sizeof *f->pending);
    assert(totals.moves==f->count+f->gain+f->loss+f->both+f->neither+f->expired+f->absent+f->newEra);
}

static void matched(const Prior *pre,const Life *p,const LLShoreEffort *e,Hand hand,Choice choice){
    assert(survey->rules==110 && p->instruction.applied==p->instruction.units);
    const Mote *a=p->live;
    const Hand old=developed(pre,a,p,p->reach,0);
    Choice neutral=closest(old,reeds,s.materials.count);
    survey->exposed++;
    if(neutral.slot==choice.slot)return;
    if(!neutral.slot)survey->gained++;
    else if(!choice.slot)survey->lost++;
    else survey->changed++;
    int j=choice.slot?choice.slot:neutral.slot;
    const Shaft *r=reeds+j-1;
    float offset;
    const float clear=hand.radius-sqrtf(separation(hand,r,&offset));
    const float priorClear=old.radius-sqrtf(separation(old,r,&offset));
    const int centre=centre2(hand,r)<=extent2(hand,r),oldCentre=centre2(old,r)<=extent2(old,r);
    assert(!r->owner && a->grip>.15f);
    float load=0;
    if(neutral.slot)load=(.028f+.022f*reeds[neutral.slot-1].links)/(16*(.66f+.58f*p->power));
    fprintf(changes,"%u,110,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        sea.seed,p->era,a->id,p->birth,p->parent,p->instruction.origin,p->instruction.units,s.tick,
        j,r->born,r->revision,p->mature,choice.slot,neutral.slot,centre,oldCentre,p->pairs,
        clear,priorClear,a->grip,e->grip,e->carry,load);
}

static size_t bank_size(void){
    // Include room for all same-tick admissions. No cohort switching.
    assert(!lab.switching && s.serial+MAX<MAX_IDS);
    return (unsigned char*)(lab.byId+s.serial+MAX+1)-(unsigned char*)&lab;
}
static void verify_coordinates(void){
    for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        const Life *p=life+a->id;
        if(!p->instruction.applied)continue;
        const Prior now={a->id,a->holding,s.tick,a->x,a->y,a->angle};
        const Hand hand=developed(&now,a,p,p->reach,p->instruction.applied/32.f);
        LLBlueprintBody b;
        assert(ll_blueprint_body(&sea,a->id,&b) && b.d==p->instruction.applied/32.f);
        if(hand.x!=b.targetX || hand.y!=b.targetY || hand.radius!=b.pickupRadius){
            fprintf(stderr,"coordinate mismatch seed %u tick %d actor %d, %.9g %.9g %.9g vs %.9g %.9g %.9g, "
                "body %.9g hip %.9g scale %.9g extension %.9g reach %.9g, x %.9g y %.9g fx %.9g fy %.9g\n",
                sea.seed,s.tick,a->id,hand.x,hand.y,hand.radius,b.targetX,b.targetY,b.pickupRadius,
                b.radius,b.hipForward,b.scale,b.extension,b.reach,b.x,b.y,b.fx,b.fy);
            exit(3);
        }
    }
}
static void step_arm(Survey *arm,int t,int last){
    select_arm(arm);
    const size_t count=bank_size();
    memcpy(&lab,arm->counters,count);
    observe(t);
    Mouths *f=follow+(arm-arms);
    displacement(f);
    if(arm->rules==110 && (last==9600 || checkpoint(t)))verify_coordinates();
    // Only restore elements the prior tick could have touched.
    memcpy(arm->counters,&lab,count);
    if(t==last || checkpoint(t)){
        uint extra;
        assert(ll_blueprint_hash(&sea,&extra));
        audit();
        fprintf(metadata,"%u,%u,%d,%u,%d,%d,%d,%d\n",sea.seed,arm->rules,t,extra,
            arm->exposed,arm->gained,arm->lost,arm->changed);
        fprintf(motion,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            sea.seed,arm->rules,t,totals.moves,f->gain,f->loss,f->both,f->neither,
            f->expired,f->absent,f->newEra,f->count,f->blocked,f->unresolved);
    }
}
static void compare(int t){
    for(int i=0;i<ARMS;i++)for(int j=i+1;j<ARMS;j++){
        const LLContext *a=&arms[i].world,*b=&arms[j].world;
        if(!firstRandom[i][j] && a->state.rng!=b->state.rng){
            assert(t>0);
            firstRandom[i][j]=t;
        }
        if(!firstPhysics[i][j] && !same_physics(a,b)){
            assert(t>0);
            firstPhysics[i][j]=t;
        }
    }
    assert(!firstRandom[FIXED][MARKER] && !firstPhysics[FIXED][MARKER]);
    const Survey *x=&arms[FIXED],*y=&arms[MARKER];
    assert(!memcmp(&x->world.social,&y->world.social,sizeof x->world.social));
    assert(!memcmp(x->world.shore.pair,y->world.shore.pair,sizeof x->world.shore.pair));
    assert(!memcmp(x->world.shore.generation,y->world.shore.generation,sizeof x->world.shore.generation));
    assert(!memcmp(&x->counts,&y->counts,sizeof x->counts));
    assert(!memcmp(x->counters,y->counters,bank_size()));
    if(t)assert(same_receipts(&x->receipt,&y->receipt));
}

static void study(unsigned seed,int last){
    memset(follow,0,sizeof follow);
    memset(firstPhysics,0,sizeof firstPhysics);
    memset(firstRandom,0,sizeof firstRandom);
    for(int i=0;i<ARMS;i++){
        initialise(arms+i,seed,codes[i]);
        memcpy(arms[i].counters,&lab,sizeof lab);
    }
    compare(0);
    for(int t=1;t<=last;t++){
        for(int i=0;i<ARMS;i++)step_arm(arms+i,t,last);
        compare(t);
    }
    assert(memcmp(&arms[FIXED].world.blueprint,&arms[MARKER].world.blueprint,sizeof(BlueprintState)));
    for(int i=0;i<ARMS;i++){
        select_arm(arms+i);
        ledger();
        for(int j=i+1;j<ARMS;j++)fprintf(divergences,"%u,%u,%u,%d,%d,%d\n",
            seed,codes[i],codes[j],last,firstPhysics[i][j],firstRandom[i][j]);
    }
}

int main(int argc,char **argv){
    const int full=argc==2 && !strcmp(argv[1],"Growth");
    assert(full || (argc==2 && !strcmp(argv[1],"Pilot")));
    unsigned saved=ll_fp_begin();
    boundaries();
    open_ledger();
    motion=table("Motion.csv","seed,rules,tick,moves,gain,loss,both,neither,expired,absent,newEra,censored,blocked,unresolved");
    metadata=table("Metadata.csv","seed,rules,tick,blueprintHash,expressedAttempts,gained,lost,changed");
    changes=table("Changes.csv","seed,rules,era,id,birth,parent,origin,units,tick,slot,born,revision,mature,"
        "actual,neutral,centreOK,neutralCentreOK,pairs,clearance,neutralClearance,pressure,grip,load,neutralLoad");
    divergences=table("Divergence.csv","seed,control,candidate,end,firstSplit,firstDraw");
    if(full)for(unsigned seed=71001;seed<=71048;seed++)study(seed,LAST_TICK);
    else{study(71001,9600);study(71038,9600);}
    finish(livesFile);finish(startsFile);finish(auditFile);
    finish(metadata);finish(changes);finish(divergences);finish(motion);
    ll_fp_end(saved);
    return 0;
}
