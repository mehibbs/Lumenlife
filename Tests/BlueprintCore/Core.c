// Freeze the complete v10.7 checkpoint prefix, including terrain, alignment
// bytes, unused slots and study-only rules outside the player save format.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"

enum { PREFIX=2833280, HISTORY=53660 };
_Static_assert(sizeof(World)==2607084&&sizeof(LLHistory)==HISTORY,"World and history layouts");
_Static_assert(offsetof(LLContext,shore)+sizeof(ShoreState)==PREFIX,"v10.7 context prefix");
_Static_assert(sizeof(LLShoreTick)==50228&&LL_SHORE_ABI==102001,"Shore record layout");
static LLContext sea,replay;
static LLHistory notes;
static LLShoreTick observed;

static uint digest(const void *data,size_t length){
    const byte *p=data;
    uint h=2166136261u;
    for(size_t i=0;i<length;i++)h=(h^p[i])*16777619u;
    return h;
}

static void unchanged(uint rule){
    assert(ll_rules(&sea)==rule&&ll_valid(&sea));
    uint h=1;
    assert(ll_blueprint_hash(&sea,&h)&&!h);
    for(size_t i=PREFIX;i<sizeof sea;i++)assert(!((const byte*)&sea)[i]);
}

// First six rows also have independent v10.2 checks in FlowCore.
static const struct {uint rule,prefix,history;} at4100[]={
    {1,1177942840u,1675533689u}, {2,3286744340u,1980500253u},
    {3,1564460430u,1435716184u}, {4,1037431546u,2574498664u},
    {100,622230956u,1435716184u}, {101,1462700652u,343022016u},
    {10101,4092683023u,335901582u}, {10102,931527548u,335901582u},
    {103,1355283868u,424629461u}, {10301,2836702308u,424629461u},
    {10302,2036281313u,424629461u}, {104,1679299936u,1435716184u},
    {10401,4161655986u,2575278860u}, {105,404642513u,1435716184u}
};
// Native columns in Notes/Data/10.7/Review/Long.csv plus the full prefix.
typedef struct {uint rule,rng,world,tide,social,rules,body,lights,history,prefix;} Stop;
static const Stop at9600[]={
    {3,3048679091u,3312381551u,3506400662u,0,0,0,0,3103978507u,1848586615u},
    {4,742835356u,2582052840u,2560111041u,1353585997u,0,0,0,658826063u,3537462129u},
    {100,1686716323u,2052352365u,1098438677u,0,89986737u,2795842660u,695871555u,2399837836u,3758162749u},
    {101,3909561649u,2742885744u,2511509607u,0,3039877024u,3835386829u,2417644581u,1360921141u,480237204u}
};

static void controls(void){
    for(size_t i=0;i<sizeof at4100/sizeof *at4100;i++){
        uint rule=at4100[i].rule;
        memset(&sea,0xa5,sizeof sea);
        assert(ll_init_rules(&sea,709,rule));
        unchanged(rule);
        ll_history_init(&sea,&notes);
        ll_history_step(&sea,&notes,4100);
        unchanged(rule);
        assert(digest(&sea,PREFIX)==at4100[i].prefix&&digest(&notes,HISTORY)==at4100[i].history);
        // A trusted checkpoint restored into a zeroed allocation has the
        // same continuation as a full copy, with no extension in use.
        memset(&replay,0,sizeof replay);
        memcpy(&replay,&sea,PREFIX);
        assert(!ll_init_rules(&replay,306,LL_SHORE_ABI)&&!memcmp(&replay,&sea,sizeof sea));
        ll_step(&replay,16);
        ll_history_step(&sea,&notes,16);
        assert(!memcmp(&replay,&sea,sizeof sea));
        for(size_t j=0;j<sizeof at9600/sizeof *at9600;j++){
            const Stop *stop=&at9600[j];
            if(rule!=stop->rule)continue;
            ll_history_step(&sea,&notes,9600-ll_tick(&sea));
            unchanged(rule);
            LLShoreHashes h;
            assert(ll_shore_hashes(&sea,&h));
            assert(sea.state.rng==stop->rng&&ll_hash(&sea)==stop->world);
            assert(ll_tide_hash(&sea)==stop->tide&&ll_social_hash(&sea)==stop->social);
            assert(h.rules==stop->rules&&h.body==stop->body&&h.lights==stop->lights);
            assert(digest(&notes,HISTORY)==stop->history&&digest(&sea,PREFIX)==stop->prefix);
            printf("PASS 709 rule %u tick 9600 world %u RNG %u history %u\n",rule,stop->world,stop->rng,stop->history);
        }
    }
    puts("PASS 14 historical rules, tick 4100 prefix, history, disabled bytes and 16-tick resume");
}

typedef struct {
    int tick,id,birth,adult,reed,born;
    uint before,after;
} Pickup;
static const Pickup family[]={
    {3854,46,2263,1,76,3852,401999460u,4228458259u},
    {3992,51,3978,0,81,3852,3341145496u,528190360u},
    {4665,51,3978,1,87,3852,1378565102u,1804518230u},
    {5303,56,4978,0,68,3852,1148922228u,1064136026u},
    {5505,56,4978,1,55,3852,371115072u,2912029174u}
};
// An incoming founder can already grip on the first step of a new era.
static const Pickup founder[]={{7864,67,7745,0,136,3937,153790956u,3376663134u}};

static void recording(uint seed,const Pickup *rows,size_t count){
    assert(ll_init_rules(&sea,seed,LL_RULE_WORKING_SHORE_V1));
    for(size_t i=0;i<count;i++){
        const Pickup *row=rows+i;
        ll_step(&sea,row->tick-1-ll_tick(&sea));
        unchanged(100);
        LLShoreBody before,after;
        int present=ll_shore_body(&sea,row->id,&before);
        assert(present==(seed==71038)&&!before.grip.activePair);
        assert(digest(&sea,PREFIX)==row->before);
        replay=sea;
        LLBlueprintPickup pose;
        assert(ll_blueprint_step(&replay,row->id,0,NULL,&pose,&observed));
        assert(pose.observed&&pose.scope.complete&&pose.scope.tick==row->tick);
        assert(pose.picked==row->reed&&pose.actual.winner==row->reed&&pose.actual.eligible);
        assert(pose.shaft.reed.slot==row->reed&&pose.shaft.reed.born==row->born&&!pose.shaft.owner);
        assert(!pose.compared&&!pose.actual.body.d&&!pose.holding&&pose.grip>.15f);
        assert(observed.scope.complete&&observed.scope.tick==row->tick);
        assert(ll_shore_body(&replay,row->id,&after));
        assert(pose.actual.body.angle==after.angle&&pose.actual.body.stage==after.growth);
        if(present)assert(pose.actual.body.x==before.x&&pose.actual.body.y==before.y);
        assert(after.scope.epoch==(present?1:2)&&after.grip.birth==row->birth);
        assert((after.growth==1)==row->adult);
        const LLFrond *reed=ll_materials(&replay)->pieces+row->reed-1;
        assert(after.grip.activePair==1&&after.grip.reed.slot==row->reed);
        assert(reed->owner==row->id&&reed->grabTick==row->tick&&after.grip.reed.born==reed->born);
        assert(pose.actual.offset==reed->grabOffset&&pose.shaft.x==reed->liftX&&pose.shaft.y==reed->liftY);
        assert(reed->born==row->born&&!reed->revision&&digest(&replay,PREFIX)==row->after);
        int paid=0,held=0;
        for(int j=0;j<observed.efforts;j++){
            const LLShoreEffort *e=observed.effort+j;
            if(e->id!=row->id)continue;
            assert(e->piece==row->reed&&e->pair==1&&e->grip>0&&e->carry>0);
            paid++;
        }
        for(int j=0;j<observed.hauls;j++){
            const LLShoreHaul *h=observed.haul+j;
            if(h->holder!=row->id)continue;
            assert(h->reed.slot==row->reed&&h->reed.born==row->born&&h->release==LL_SHORE_HELD);
            held++;
        }
        assert(paid==1&&held==1);
        ll_step(&sea,1);
        assert(!memcmp(&replay,&sea,sizeof sea));
        unchanged(100);
    }
    printf("PASS %u rule 100, %zu pickup steps, exact prefixes, single effort and retained grip\n",seed,count);
}

static LLContext fixed,marker;
static LLShoreTick fixedTick,markerTick;

static void parity(const LLContext *other,const LLShoreTick *sample){
    assert(!memcmp(&sea,other,offsetof(LLContext,shore)));
    size_t start=offsetof(ShoreState,pair);
    assert(!memcmp((const byte*)&sea.shore+start,(const byte*)&other->shore+start,sizeof(ShoreState)-start));
    LLShoreTick normalized=*sample;
    normalized.scope.rules=observed.scope.rules;
    assert(!memcmp(&normalized,&observed,sizeof observed));
}
static void inert(void){
    assert(ll_init_rules(&sea,71038,100));
    assert(ll_init_rules(&fixed,71038,LL_RULE_BLUEPRINT_FIXED));
    assert(ll_init_rules(&marker,71038,LL_RULE_BLUEPRINT_MARKER));
    memset(&observed,0,sizeof observed);
    int paid=0;
    for(int t=1;t<=4700;t++){
        assert(ll_shore_step(&sea,&observed)&&observed.scope.complete&&observed.scope.tick==t);
        assert(ll_shore_step(&fixed,&fixedTick)&&ll_shore_step(&marker,&markerTick));
        parity(&fixed,&fixedTick);
        parity(&marker,&markerTick);
        paid+=observed.meals;
    }
    uint fixedHash,markerHash;
    assert(ll_blueprint_hash(&fixed,&fixedHash)&&fixedHash==digest(&fixed.blueprint,sizeof fixed.blueprint));
    assert(ll_blueprint_hash(&marker,&markerHash)&&markerHash==digest(&marker.blueprint,sizeof marker.blueprint));
    assert(fixedHash&&markerHash&&fixedHash!=markerHash&&paid>0);
    LLBlueprintBirth gene;
    assert(ll_blueprint_birth(&marker,52,&gene)&&gene.units==2&&!gene.applied&&gene.origin==39);
    assert(ll_blueprint_birth(&fixed,52,&gene)&&!gene.units&&!gene.applied&&!gene.mutationKey);
    printf("PASS 71038, 4700 ticks rule 100 = fixed = marker, all bytes except rule/instructions, %d single meals\n",paid);
}

static void rejected(void){
    LLBlueprintBirth gene;
    LLBlueprintBody shape;
    LLBlueprintPickup pose;
    uint result=1;
    fixed=replay;
    assert(!ll_valid(&replay)&&!ll_rules(&replay));
    assert(!ll_blueprint_hash(&replay,&result)&&!result);
    assert(!ll_blueprint_birth(&replay,1,&gene)&&!gene.version);
    assert(!ll_blueprint_body(&replay,1,&shape)&&!shape.scope.complete);
    assert(!ll_blueprint_step(&replay,1,0,NULL,&pose,&observed)&&!pose.scope.complete&&!observed.scope.complete);
    assert(!ll_shore_step(&replay,&observed)&&!observed.scope.complete&&!ll_nudge(&replay,1,280,280));
    ll_step(&replay,3);
    assert(!memcmp(&fixed,&replay,sizeof replay));
}
static void lifecycle(void){
    assert(ll_init_rules(&sea,709,LL_RULE_BLUEPRINT));
    replay=sea;replay.blueprint.version++;rejected();
    replay=sea;replay.shore.rules=LL_RULE_BLUEPRINT_MARKER;rejected();
    replay=sea;replay.shore.rules=100;rejected();
    replay=sea;replay.shore.pair[0]=2;rejected();
    replay=sea;replay.blueprint.gene[0].units=5;rejected();
    replay=sea;replay.blueprint.gene[0].id=2;rejected();
    replay=sea;replay.blueprint.gene[0].origin=2;rejected();
    replay=sea;replay.blueprint.gene[0].reserved=1;rejected();
    replay=sea;replay.blueprint.gene[MAX-1].id=1;rejected();
    ll_init_wild(&replay,709);replay.blueprint.version=LL_BLUEPRINT_ABI;rejected();
    replay=sea;replay.state.life[0].reach=NAN;
    assert(!ll_valid(&replay)&&!ll_shore_step(&replay,&observed)&&!observed.scope.complete);
    ll_step(&replay,1);assert(!ll_tick(&replay));

    // Force a bud into the slot of a later death on the same step.
    sea.state.life[29].breed=0;sea.state.life[29].energy=140;
    sea.state.life[5].ageLimit=0;
    ll_step(&sea,1);
    LLBlueprintBirth gene;
    assert(ll_valid(&sea)&&sea.state.life[5].id==31&&sea.blueprint.gene[5].id==31);
    assert(ll_blueprint_birth(&sea,31,&gene)&&gene.parent==30&&gene.parentOrigin==30);
    assert(!ll_blueprint_birth(&sea,6,&gene)&&!gene.id);
    replay=sea;replay.blueprint.gene[5].delta++;rejected();
    replay=sea;replay.blueprint.gene[5].parentOrigin--;rejected();
    for(int i=0;i<sea.state.n;i++)sea.state.life[i].ageLimit=0;
    ll_step(&sea,48);
    assert(!sea.state.n&&ll_valid(&sea));
    ll_step(&sea,1);
    assert(ll_valid(&sea)&&ll_blueprint_birth(&sea,32,&gene));
    assert(gene.epoch==2&&gene.origin==32&&!gene.parent&&!gene.units&&!gene.mutationKey);
    puts("PASS disabled, wrong rule, slot, geometry, origin and mutation rejection, compaction and era reset");
}

void blueprint_core(void){
    assert(ll_size()==sizeof sea&&ll_state_size()==sizeof(World));
    controls();
    recording(71038,family,sizeof family/sizeof *family);
    recording(71013,founder,1);
    inert();
    lifecycle();
}
