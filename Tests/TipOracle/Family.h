// A projected terminal is a value, with the origin of its source carried
// alongside it. In particular a loss can leave the *newer* key alone.
typedef struct { int key,source; } TipIdentity;
typedef struct {
    TipIdentity tips[2];
    int root,spread,links;
    uint32_t topology,dimension;
    int proposal,loss,accepted,step;
} Instruction;
typedef struct {
    LLTipLine candidate;
    LLTipLife rows[4095];
    LLLifeWatch membership;
    Instruction expected[4096];
} Arm;
static Arm arms[2];
static FILE *family;

static Instruction project_bud(int id,int duplicate){
    const Life *life=lives+id;
    Instruction e={0};
    if(!life->parent){
        e.tips[0].key=e.root=id;
        return e;
    }
    Instruction *p=arms[duplicate].expected+life->parent;
    e.root=p->root;
    e.tips[0]=p->tips[0];e.tips[1]=p->tips[1];
    uint32_t path[]={world.seed^0x54495001u,life->era,life->parent,id};
    uint32_t state=0;
    for(int i=0;i<4;i++)state=mix32(state^path[i]);
    e.topology=mix32(state);e.dimension=mix32(state^1);
    int op=e.topology%64;
    e.proposal=op<2?op+1:0;
    int pair=p->tips[1].key!=0;
    e.accepted=op==pair;
    if(e.accepted){
        if(pair){
            int lost=(e.topology/64)%2;
            e.loss=p->tips[lost].key;
            e.tips[0]=p->tips[1-lost];
            e.tips[1]=(TipIdentity){0};
        }else e.tips[1]=(TipIdentity){id,p->tips[0].key};
    }
    if(!e.tips[1].key||(duplicate&&e.accepted))return e;
    int roll=e.dimension%16;
    e.step=roll<2?2*roll-1:0;
    e.spread=p->spread+e.step;
    if(abs(e.spread)>4)e.spread=e.spread>0?3:-3;
    if(pair&&e.spread==p->spread)e.links=p->links+1;
    return e;
}

static void verify_event(int id,int arm,int cursor){
    who=id;
    Arm *model=arms+arm;
    Life *life=lives+id;
    const Instruction *e=model->expected+id;
    const Instruction *p=model->expected+life->parent;
    LLTipLineEvent seen;
    CHECK(ll_tip_line_query(&model->candidate,1,cursor,id,&seen));
    CHECK(seen.version==111001&&seen.run==1&&seen.arm==arm+1&&seen.seed==world.seed&&
          seen.epoch==life->era&&seen.id==id&&seen.parent==life->parent&&seen.root==e->root&&seen.pair==1);
    CHECK(seen.birth==life->birth&&seen.admitted==life->entry&&
          seen.death==(life->death<=cursor?life->death:0));
    CHECK(seen.topologyKey==e->topology&&seen.spreadKey==e->dimension&&seen.proposal==e->proposal&&
          seen.accepted==e->accepted&&seen.rejected==(e->proposal&&!e->accepted)&&seen.lostKey==e->loss);
    CHECK(seen.inherited==p->spread&&seen.halfSpread==e->spread&&seen.step==e->step&&
          seen.separationChanged==(p->spread!=e->spread)&&seen.silent==(e->accepted&&p->spread==e->spread));
    CHECK(seen.count==1+(e->tips[1].key>0));
    for(int i=0;i<2;i++){
        CHECK(seen.key[i]==e->tips[i].key&&seen.copiedFrom[i]==e->tips[i].source);
    }
}
static void open_arms(void){
    for(int j=0;j<2;j++){
        Arm *arm=arms+j;
        arm->membership=(LLLifeWatch){0};
        CHECK(ll_tip_line_init(&arm->candidate,arm->rows,4095,world.seed,1,j+1));
    }
}

// Reconcile the candidate's actual sink from completed native membership.
// Our expectations come from the separate direct scan of serials and deaths.
static void reconcile_arms(void){
    for(int j=0;j<2;j++){
        Arm *arm=arms+j;
        LLTipLineWatch watch={&arm->candidate,&world};
        int old=arm->membership.serial;
        if(old==s.serial&&arm->membership.count==s.n)continue;
        CHECK(ll_lives_change(&world,&arm->membership,ll_tip_line_sink,&watch));
        LLHistory summary={0};
        ll_observe_totals(&s,&summary);
        summary.count=arm->membership.count;
        CHECK(ll_tip_line_finish(&arm->candidate,&summary));
        CHECK(arm->candidate.alive==population&&arm->candidate.size==tally.serial);
        for(int i=old+1;i<=s.serial;i++)verify_event(i,j,s.tick);
    }
}

static void check_arms(void){
    for(int j=0;j<2;j++){
        Arm *arm=arms+j;
        LLHistory summary={0};
        ll_observe_totals(&s,&summary);
        summary.count=arm->membership.count;
        CHECK(ll_tip_line_finish(&arm->candidate,&summary));
        CHECK(ll_tip_line_count(&arm->candidate,1,s.tick)==tally.serial);
        CHECK(ll_tip_line_count(&arm->candidate,1,s.tick+1)<0);
        for(int i=1;i<=tally.serial;i++){
            Life *life=lives+i;
            LLTipLineEvent erased;
            CHECK(!ll_tip_line_query(&arm->candidate,2,s.tick,i,&erased)&&!erased.id);
            CHECK(!ll_tip_line_query(&arm->candidate,1,life->entry-1,i,&erased)&&!erased.id);
            verify_event(i,j,life->entry);
            verify_event(i,j,s.tick);
            if(life->death){
                verify_event(i,j,life->death-1);
                verify_event(i,j,life->death);
            }
        }
    }
}
static void write_family(void){
    for(int i=1;i<=tally.serial;i++){
        Life *life=lives+i;
        const Instruction *e=arms[0].expected+i;
        const Instruction *p=arms[0].expected+life->parent;
        const Instruction *control=arms[1].expected+i;
        fprintf(family,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u\n",
            world.seed,life->era,i,life->parent,life->birth,life->entry,life->death,e->root,life->units,
            e->tips[0].key,e->tips[0].source,e->tips[1].key,e->tips[1].source,
            e->proposal,e->accepted,e->loss,p->spread,e->step,e->spread,control->spread,e->links,
            e->accepted&&e->spread==p->spread,e->topology,e->dimension);
    }
    CHECK(!fflush(family));
}
