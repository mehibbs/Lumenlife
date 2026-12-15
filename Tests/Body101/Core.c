// Native birth, compaction and replay controls. Only the fixtures force
// breeding or death. No birth marker or kinship reaches the learner.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"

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
    if(a->shore.rules!=LL_RULE_WORKING_SHORE_V1&&b->shore.rules!=LL_RULE_WORKING_SHORE_V1)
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
    // Before any material arrives, even the functional arm moves exactly
    // as v1. Afterwards the fixed and neutral marker remain identical.
    for(int i=0;i<4;i++){
        ll_step(all[i],3889-1);
        assert(!all[i]->state.materials.count);
        same_physics(&prior,all[i]);
    }
    replay=variable.sea;
    for(int t=3890;t<=4100;t++){
        for(int i=0;i<4;i++){
            assert(ll_shore_step(all[i],&observed)&&observed.scope.complete);
            assert(observed.scope.rules==rules[i]&&observed.scope.tick==t);
        }
        assert(fixed.state.rng==marker.sea.state.rng);
    }
    ll_step(&replay,4100-3889);
    assert(!memcmp(&replay,&variable.sea,sizeof replay));
    same_physics(&fixed,&marker.sea);
    assert(fixed.state.materials.grips&&variable.sea.state.materials.grips);
    uint functional=ll_hash(&variable.sea);
    assert(functional!=ll_hash(&fixed));
    for(int i=0;i<4;i++)assert(ll_valid(all[i]));
    LLContext *active=activeContext;
    for(int i=0;i<4;i++){
        LLShoreBody view;
        assert(ll_shore_body(all[i],all[i]->state.life[0].id,&view));
        assert(view.birth.hasBias==(i!=0)&&view.poseValid==(i!=0));
        assert(view.birth.bias==all[i]->shore.bias[0]);
        assert(view.appliedBias==(i==3?view.birth.bias:0));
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
    printf("PASS v1 prefix and free motion, marker=fixed %u, functional %u, independent hashes and read isolation\n",
           ll_hash(&fixed),functional);
}
static void close_value(float a,float b){assert(fabsf(a-b)<.00001f);}

// One adult and two coincident shafts at the rear pair. Reverse grid order
// tests the stable piece tie. All decisions here are fixed fixture inputs.
static void load_case(void){
    LLContext *ctx=&variable.sea;
    assert(ll_init_rules(ctx,709,LL_RULE_WORKING_SHORE_V2));
    s.tick=5000;s.firstLand=3600;s.n=1;s.deaths=29;
    memset(topo,200,sizeof topo);
    memset(&ctx->shore.bias,0,sizeof ctx->shore.bias);
    ctx->shore.bias[0]=-.5f;
    for(int i=0;i<FOOD;i++)s.lights[i].type=0;
    Mote *a=s.life;
    a->birth=0;a->ageLimit=10000;a->think=s.tick+6;
    a->gene[0]=a->gene[2]=a->gene[5]=.5f;
    a->x=480;a->y=360;a->angle=0;a->vx=a->vy=0;
    a->walking=1;a->stance=1;a->energy=64;a->reach=a->power=.5f;
    a->motor[1]=.6f;a->grip=.15f;
    const int id=a->id;
    LLShoreBody freeBody,held,after;
    assert(ll_shore_body(ctx,id,&freeBody)&&freeBody.poseValid&&freeBody.grip.pairs==3);
    assert(!freeBody.grip.boundPair&&freeBody.supportCount==3&&freeBody.propulsion==1);
    assert(freeBody.pair[2].capacity>freeBody.pair[0].capacity);
    s.materials.count=2;s.materials.controls=MAT_NO_COVER;
    LLFrond *p=s.materials.pieces;
    p->x=freeBody.pair[2].targetX;p->y=freeBody.pair[2].targetY+5;
    p->born=s.tick;p->angle=.5f*PI;p->half=20;p->width=8;p->wet=.7f;
    p[1]=p[0];
    materials_begin();
    float input[8];
    materials_sense(a,input);
    assert(ctx->shore.pair[0]==3&&input[6]>.99f&&!input[5]);
    assert(materials_drag(a)==1&&!a->holding); // strict grip threshold
    a->grip=.7f;
    float speed=materials_drag(a);
    assert(a->holding==1&&p->owner==id&&!p[1].owner&&ctx->shore.pair[0]==3);
    assert(ll_shore_body(ctx,id,&held)&&held.grip.activePair==3&&held.supportCount==2);
    assert(held.load>0&&held.propulsion==speed&&speed>0&&speed<1);
    close_value(held.grip.grabOffset,-5);
    close_value(held.grip.handX,held.pair[2].targetX);
    close_value(held.grip.loadedY,held.grip.handY);
    float total=0;
    for(int j=0;j<3;j++)for(int k=0;k<2;k++){
        const LLShorePair *pair=held.pair+j;
        if(j==2){
            assert(!pair->support[k]&&!pair->stroke[k]&&pair->contact[k]==LL_SHORE_GRASP);
            assert(pair->x[k]==held.grip.loadedX&&pair->y[k]==held.grip.loadedY);
        }else{
            assert(pair->contact[k]==LL_SHORE_FOOT&&!pair->stroke[k]);
            assert(k?pair->y[k]<a->y:pair->y[k]>a->y);
            close_value(pair->support[k],.5f*pair->capacity);
        }
        total+=pair->support[k];
    }
    close_value(total,held.support);
    close_value(total+held.pair[2].capacity,1);
    // Independent drag and energy accounting. No second material multiplier
    // and no new debit for tilt, slip or reduced free capacity.
    ShoreLoadBody model;
    ShoreLoadPose pose;
    assert(mat_body(a,&model)&&shore_load_pose(&model,3,p,1,0,0,&pose));
    assert(speed==pose.propulsion);
    // Seven world units either side of this grid point sample the known
    // linear grades. Check both sign conventions against the model directly.
    int cell=48+36*GW;
    topo[cell-1]=210;topo[cell+1]=190;
    topo[cell-GW]=194;topo[cell+GW]=206;
    assert(mat_balance(a,&model,&pose));
    ShoreLoadPose slope;
    assert(shore_load_pose(&model,3,p,1,-1,.6f,&slope));
    close_value(pose.centerForward,slope.centerForward);
    close_value(pose.centerSide,slope.centerSide);
    close_value(pose.propulsion,slope.propulsion);
    memset(topo,200,sizeof topo);
    close_value(materials_cost(a,0),.011f*sq(a->grip)/HZ+.028f/(HZ*(.66f+.58f*a->power)));
    assert(ll_valid(ctx));
    replay=*ctx;
    prior=*ctx;
    prior.state.life[0].holding=0;prior.state.materials.pieces[0].owner=0;
    prior.state.materials.controls|=MAT_NO_GRIP;
    ll_step(&prior,1);
    assert(ll_shore_step(ctx,&observed)&&observed.scope.complete);
    assert(observed.hauls==1&&observed.haul[0].pair==3&&observed.haul[0].release==LL_SHORE_HELD);
    close_value(a->vx,prior.state.life[0].vx*speed);
    ll_step(&replay,1);
    assert(!memcmp(ctx,&replay,sizeof replay)&&ll_valid(ctx));
    // Force an intervening closer target at the front. Current grip wins.
    p[1].x=a->x+held.pair[0].targetX-held.x;p[1].y=a->y;
    materials_sense(a,input);
    assert(input[5]&&ctx->shore.pair[0]==3);
    a->grip=-1;
    replay=*ctx;
    assert(ll_shore_step(ctx,&observed)&&observed.scope.complete);
    assert(observed.hauls==1&&observed.haul[0].pair==3&&observed.haul[0].release==LL_SHORE_RELEASE_GRIP);
    assert(!observed.effects&&ll_shore_body(ctx,id,&after)&&!after.grip.activePair&&!after.grip.boundPair);
    assert(after.supportCount==3&&after.propulsion==1&&!after.load&&!p->owner);
    assert(!memcmp(&held.birth,&after.birth,sizeof held.birth));
    ll_step(&replay,1);
    assert(!memcmp(ctx,&replay,sizeof replay)&&ll_valid(ctx));
    memset(topo,coast(),sizeof topo);
    assert(ll_shore_body(ctx,id,&after)&&after.propulsion==1);
    close_value(after.support,.5f);
    for(int j=0;j<3;j++)for(int k=0;k<2;k++){
        close_value(after.pair[j].support[k],.25f*after.pair[j].capacity);
        close_value(after.pair[j].stroke[k],.25f*after.pair[j].capacity);
    }
    memset(topo,0,sizeof topo);
    assert(ll_shore_body(ctx,id,&after)&&!after.supportCount&&!after.support&&after.propulsion==1);
    for(int j=0;j<3;j++)for(int k=0;k<2;k++){
        assert(after.pair[j].contact[k]==LL_SHORE_PADDLE);
        close_value(after.pair[j].stroke[k],.5f*after.pair[j].capacity);
    }
    printf("PASS rear pair 3, speed %.7g, support %.7g, single debit, locked grip, exact release and free paddles\n",speed,total);
}
int main(void){
    controls();
    lineage();
    load_case();
    printf("Context %u (+%u), 32 stamps +%u, LLEntry %zu (+%zu), caller body %zu bytes\n",
           ll_size(),ll_size()-V1_BYTES,32*(ll_size()-V1_BYTES),sizeof(LLEntry),
           sizeof(LLEntry)-V1_ENTRY,sizeof(LLShoreBody));
    return 0;
}
