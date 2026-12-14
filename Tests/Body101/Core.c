// Native birth, compaction and replay controls. Only the fixtures force
// breeding or death. No birth marker or kinship reaches the learner.
#include <assert.h>
#include <stdio.h>
#include "../../Bridge/LumenCore.c"

enum { V1_BYTES=2832256, V1_ENTRY=72 };
_Static_assert(offsetof(LLContext,shore)+offsetof(ShoreState,bias)==V1_BYTES,"Preserve rule 100 prefix");
_Static_assert(offsetof(LLEntry,shore)==V1_ENTRY,"Preserve existing birth fields");
_Static_assert(LL_LIVES_ABI==101001&&LL_SHORE_BODY_ABI==101001,"Life and actor contract");
typedef struct {
    LLContext sea;
    LLHistory history;
    LLLifeWatch watch;
    LLEntry row[64];
    int entered[64],died[64],count;
} Run;
static Run marker,variable;
static LLContext fixed,prior,replay;
static LLShoreTick observed;

static int collect(void *user,int tick,int id,const LLEntry *entry){
    Run *run=user;
    assert(id>0&&id<64);
    if(!entry){
        assert(id<=run->count&&!run->died[id]);
        run->died[id]=tick;
        return 1;
    }
    assert(id==++run->count&&entry->birth<=tick);
    run->entered[id]=tick;
    run->row[id]=*entry;
    LLShoreBody body;
    assert(ll_shore_body(&run->sea,id,&body));
    assert(body.scope.tick==tick&&body.scope.epoch==entry->epoch&&body.scope.complete);
    assert(body.scope.version==LL_SHORE_BODY_ABI&&body.scope.rules==ll_rules(&run->sea));
    assert(body.grip.id==id&&body.grip.birth==entry->birth&&body.grip.pairs==entry->pairs);
    assert(body.birth.hasBias&&body.birth.version==LL_SHORE_BODY_ABI);
    assert(!memcmp(&entry->shore,&body.birth,sizeof body.birth));
    assert(body.growth>=0&&body.growth<=1&&body.radius>0);
    if(!entry->parent)assert(body.birth.bias==body.birth.mutation);
    else{
        assert(entry->birth==tick&&body.growth==0&&fabsf(body.birth.mutation)<=.125f);
        float x=run->row[entry->parent].shore.bias+body.birth.mutation;
        assert(body.birth.bias==(x>1?2-x:x< -1?-2-x:x));
    }
    return 1;
}
static void begin(Run *run,uint rules){
    memset(run,0,sizeof *run);
    assert(ll_init_rules(&run->sea,709,rules));
    assert(ll_lives_init(&run->sea,&run->history,&run->watch,collect,run));
    assert(run->count==30&&run->row[1].birth<run->entered[1]);
}
static void same_physics(const LLContext *a,const LLContext *b){
    assert(a->state.rng==b->state.rng&&!memcmp(a,b,offsetof(LLContext,shore)));
    assert(!memcmp(a->shore.pair,b->shore.pair,sizeof a->shore.pair));
    assert(!memcmp(a->shore.generation,b->shore.generation,sizeof a->shore.generation));
}
static void advance_both(int ticks){
    Run *runs[]={&marker,&variable};
    for(int i=0;i<2;i++){
        Run *r=runs[i];
        assert(ll_lives_step(&r->sea,&r->history,ticks,&r->watch,collect,r));
        assert(ll_valid(&r->sea));
        for(int j=0;j<r->sea.state.n;j++){
            const Mote *a=r->sea.state.life+j;
            const LLShoreBirth *b=&r->row[a->id].shore;
            assert(b->reach==a->reach&&b->power==a->power&&b->bias==r->sea.shore.bias[j]);
        }
    }
    same_physics(&marker.sea,&variable.sea);
    assert(!memcmp(marker.row,variable.row,sizeof marker.row));
    assert(!memcmp(&marker.history,&variable.history,sizeof marker.history));
}
static void lineage(void){
    begin(&marker,LL_RULE_SHORE_MARKER);
    begin(&variable,LL_RULE_WORKING_SHORE_V2);
    // In each tick the last newborn fills a gap left by a later removal.
    for(int k=0;k<2;k++){
        int parent=k?5:29,dead=k?3:5;
        for(int j=0;j<2;j++){
            LLContext *ctx=j?&marker.sea:&variable.sea;
            ctx->state.life[parent].breed=0;
            ctx->state.life[parent].energy=140;
            ctx->state.life[dead].ageLimit=0;
        }
        advance_both(1);
        assert(marker.sea.state.life[dead].id==31+k&&marker.row[31+k].parent==30+k);
        assert(!marker.sea.shore.bias[30]&&!marker.sea.shore.pair[30]);
    }
    const LLShoreBirth *parent=&marker.row[30].shore,*child=&marker.row[31].shore,*grand=&marker.row[32].shore;
    assert(parent->mutationKey==2114936051u&&child->mutationKey==3309914492u&&grand->mutationKey==3471013187u);
    assert(child->bias!=parent->bias&&grand->bias!=child->bias);
    marker.sea.state.life[3].ageLimit=variable.sea.state.life[3].ageLimit=0;
    advance_both(1);
    assert(marker.entered[32]==2&&marker.died[32]==3);
    LLShoreBody missing;
    memset(&missing,0xff,sizeof missing);
    assert(!ll_shore_body(&variable.sea,32,&missing)&&!missing.scope.complete&&!missing.birth.version);
    for(int i=0;i<marker.sea.state.n;i++)
        marker.sea.state.life[i].ageLimit=variable.sea.state.life[i].ageLimit=0;
    advance_both(48);
    assert(!marker.sea.state.n);
    advance_both(1);
    assert(marker.count==62&&marker.row[33].epoch==2&&!marker.row[33].parent);
    printf("PASS matched births 30/31/32 %.9g %.9g %.9g, one-tick life, compaction and new era\n",
           parent->bias,child->bias,grand->bias);
}
static LLShoreHashes hashes(LLContext *c){
    LLShoreHashes h;
    assert(ll_valid(c)&&ll_shore_hashes(c,&h));
    return h;
}
static void controls(void){
    LLContext *all[]={&prior,&fixed,&marker.sea,&variable.sea};
    const uint rules[]={LL_RULE_WORKING_SHORE_V1,LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,LL_RULE_WORKING_SHORE_V2};
    for(int i=0;i<4;i++){
        assert(ll_init_rules(all[i],709,rules[i]));
        assert(ll_shore_step(all[i],&observed)&&observed.scope.complete);
        assert(observed.scope.rules==rules[i]&&observed.scope.version==LL_SHORE_ABI);
        same_physics(all[0],all[i]);
    }
    LLShoreHashes a=hashes(&marker.sea),b=hashes(&variable.sea),f=hashes(&fixed);
    assert(a.rules!=b.rules&&a.rules!=f.rules&&b.rules!=f.rules);
    assert(a.lights==b.lights&&a.body==b.body&&a.body!=f.body);
    replay=variable.sea;
    variable.sea.shore.bias[0]=.25f;
    LLShoreHashes changed=hashes(&variable.sea);
    assert(changed.body!=b.body&&changed.lights==b.lights&&changed.rules==b.rules);
    same_physics(&variable.sea,&replay);
    variable.sea.shore.bias[0]=NAN;
    assert(!ll_valid(&variable.sea));
    LLShoreBody invalid;
    assert(!ll_shore_body(&variable.sea,variable.sea.state.life[0].id,&invalid)&&!invalid.scope.complete);
    variable.sea.shore.bias[0]=1.01f;
    assert(!ll_valid(&variable.sea));
    variable.sea=replay;
    for(int i=0;i<4;i++){
        int slotIndex=i<2?0:MAX-1;
        float *bias=all[i]->shore.bias+slotIndex;
        *bias=.5f;
        assert(!ll_valid(all[i]));
        *bias=0;
        assert(ll_valid(all[i]));
    }
    // Compare the first actual material hauls. The fixed and marker arms
    // must agree regardless of the values carried in the neutral marker.
    for(int i=0;i<4;i++)ll_step(all[i],4100-1);
    same_physics(&fixed,&marker.sea);
    same_physics(&prior,&variable.sea);
    same_physics(&prior,&fixed);
    assert(prior.state.materials.grips>0);
    replay=variable.sea;
    LLContext *active=activeContext;
    for(int i=0;i<4;i++){
        LLShoreBody view;
        assert(ll_shore_body(all[i],all[i]->state.life[0].id,&view));
        assert(view.birth.hasBias==(i!=0)&&!view.poseValid);
        assert(view.birth.bias==all[i]->shore.bias[0]);
        if(i<2)assert(!view.birth.mutationKey&&!view.birth.mutation);
        assert(activeContext==active);
    }
    assert(!memcmp(&variable.sea,&replay,sizeof replay));
    // Resume a trusted v1 memory checkpoint using its original prefix.
    // User saves are still verified by reconstruction from seed and rule.
    memset(&replay,0,sizeof replay);
    memcpy(&replay,&prior,V1_BYTES);
    assert(ll_valid(&replay));
    ll_step(&replay,160);ll_step(&prior,160);
    assert(!memcmp(&replay,&prior,sizeof prior));
    ll_init_wild(&variable.sea,709);
    assert(shore_disabled(&variable.sea.shore));
    LLShoreBody unavailable;
    assert(!ll_shore_body(&variable.sea,1,&unavailable)&&!unavailable.scope.version);
    puts("PASS v1, fixed, marker and v2 inert physics, independent hashes, invalid slots and read isolation");
}
int main(void){
    controls();
    lineage();
    printf("Context %u (+%u), 32 stamps +%u, LLEntry %zu (+%zu), caller body %zu bytes\n",
           ll_size(),ll_size()-V1_BYTES,32*(ll_size()-V1_BYTES),sizeof(LLEntry),
           sizeof(LLEntry)-V1_ENTRY,sizeof(LLShoreBody));
    return 0;
}
