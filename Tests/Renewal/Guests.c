// Every enabled binding in the two historical blocks. Only the release
// tick differs in the intervention. Both copies then use rule 105.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
typedef struct {unsigned seed;int epoch,tick,mover,birth,piece,born,revision,peer;} Case;
static const Case cases[]={
    {71010,2,9375,87,8093,192,3993,0,158},
    {71024,1,7895,75,7098,154,3806,0,89},
    {71038,1,9109,86,8286,30,3852,0,45}
};
static LLContext base,on,off,check;
static LLRenewalTick yes,no;
static LLFootingTick motion[2];
static LLShoreTick tracking;
static LLMaterials initial,prior;
static int members[MAT_MAX],count;

static void component(int start){
    int present[MAT_MAX]={0};
    count=1;members[0]=start;present[start-1]=1;
    for(int i=0;i<count;i++){
        const LLFrond *p=initial.pieces+members[i]-1;
        for(int k=0;k<3;k++){
            int j=p->links[k];
            if(j&&!present[j-1]){present[j-1]=1;members[count++]=j;}
        }
    }
}
static int standing(void){
    for(int i=0;i<count;i++){
        int j=members[i]-1;
        const LLFrond *p=on.state.materials.pieces+j,*q=initial.pieces+j;
        if(p->owner||p->born!=q->born||p->revision!=q->revision||p->x!=q->x||p->y!=q->y||p->angle!=q->angle||
           memcmp(p->links,q->links,sizeof p->links))return 0;
    }
    return 1;
}
static void step_copy(LLContext *world,LLRenewalTick *recording,LLFootingTick *cost){
    check=*world;
    assert(ll_renewal_step(world,recording)&&recording->scope.complete);
    memset(cost,0,sizeof *cost);
    footingRecord=cost;
    if(world==&on){shore_clear_record(&tracking);shoreRecord=&tracking;}
    ll_step(&check,1);
    footingRecord=NULL;
    shoreRecord=NULL;
    assert(!memcmp(&check,world,sizeof check));
}
// Reuse recorded movement inputs even after the two trajectories have
// diverged. Restore only the unbound ends, aged at their release poses.
static float fixed(const Case *c,const LLRenewalShade *g){
    int index=0;
    while(index<tracking.efforts&&tracking.effort[index].id!=g->user)index++;
    assert(index<tracking.efforts);
    const LLShoreEffort *e=tracking.effort+index;
    const LLFootingActor *row=motion[0].actor+index;
    assert(row->shadeKnown&&row->shade==g->raw);
    float cost=row->cost-(e->grip+e->carry)+row->shade;
    activeContext=&check;
    s.materials=prior;
    materials_begin();
    for(int i=0;i<=index;i++){
        const LLShoreEffort *v=tracking.effort+i;
        if(v->piece)s.materials.pieces[v->piece-1].owner=v->id;
    }
    float high[2]={0};
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        if(p->owner||d2(p->x,p->y,g->x,g->y)>sq(72.f))continue;
        float separation=mat_separation(g->x,g->y,p);
        const LLFrond *q=(i+1==c->piece||i+1==c->peer)?base.state.materials.pieces+i:p;
        assert(q->born==p->born&&q->x==p->x&&q->y==p->y&&p->angle==q->angle&&!q->owner);
        high[0]=mx(high[0],mat_shade(separation,p->width,p->wet,mat_degree(p),p->wear));
        high[1]=mx(high[1],mat_shade(separation,q->width,q->wet,mat_degree(q),q->wear));
    }
    assert(fabsf(cost-cost*(1-high[0])-g->raw)<1.e-7f);
    return cost-cost*(1-high[1]);
}
static void follow(FILE *file,const Case *c){
    assert(ll_init_rules(&base,c->seed,LL_RULE_WORKING_SHORE_V1));
    ll_step(&base,c->tick-1);
    assert(ll_valid(&base)&&s.epoch==c->epoch);
    unsigned world=ll_hash(&base),tide=ll_tide_hash(&base);
    off=on=base;
    off.shore.rules=on.shore.rules=LL_RULE_RENEWAL;
    assert(!memcmp(&off,&on,sizeof off)&&ll_hash(&off)==world&&ll_tide_hash(&off)==tide);
    assert(ll_renewal_step(&on,&yes)&&yes.scope.complete&&yes.releases==1&&yes.links==1);
    assert(ll_renewal_bypass_step(&off,&no)&&no.scope.complete&&no.releases==1&&!no.links);
    ll_step(&base,1);
    base.shore.rules=LL_RULE_RENEWAL;
    assert(!memcmp(&base,&off,sizeof off));
    const LLRelease *r=yes.release;
    const LLRenewalLink *l=yes.link;
    assert(r->mover==c->mover&&r->birth==c->birth&&r->reed.slot==c->piece&&r->reed.born==c->born);
    assert(r->newRevision==c->revision+1&&r->tipBound==1&&r->tipEligible==1&&r->flags==LL_RELEASE_MOTOR);
    assert(l->kind==LL_RENEWAL_JOIN&&l->peer.slot==c->peer&&!l->repair);
    assert(no.release[0].tipEligible==1&&!no.release[0].tipBound&&no.release[0].newRevision==c->revision);
    int peerBorn=l->peer.born,peerRev=l->peerRevision;
    initial=on.state.materials;
    component(c->piece);
    int changed=standing()?0:c->tick,firstDifferent=0,steps=0,guest=0,paid=0,shared=0;
    int first=0,last=0,best=0,birth=0,exposures=0;
    double raw=0,unbound=0;
    float maximum=0;
    const int end=c->tick+96<28800?c->tick+96:28800;
    for(int t=c->tick+1;t<=end;t++){
        int n=on.state.n;
        if(n!=off.state.n&&!firstDifferent)firstDifferent=t;
        for(int i=0;i<n;i++){
            const Mote *a=on.state.life+i,*b=off.state.life+i;
            if((a->id!=b->id||a->birth!=b->birth||a->x!=b->x||a->y!=b->y)&&!firstDifferent)firstDifferent=t;
        }
        prior=on.state.materials;
        step_copy(&on,&yes,motion);
        step_copy(&off,&no,motion+1);
        assert(yes.scope.tick==t&&no.scope.tick==t);
        if(on.state.epoch!=c->epoch||off.state.epoch!=c->epoch)break;
        if(!changed&&!standing())changed=t;
        if(!firstDifferent){
            if(on.state.rng!=off.state.rng)firstDifferent=t;
            for(int i=0;i<n;i++){
                const LLFootingActor *a=motion[0].actor+i,*b=motion[1].actor+i;
                if(a->x1!=b->x1||a->y1!=b->y1||a->died!=b->died)firstDifferent=t;
            }
        }
        if(changed)continue;
        // The local comparison holds the released poses fixed only
        // while the entire component remains unchanged on the live arm.
        activeContext=&base;
        s.tick=t;
        materials_begin();
        steps++;
        for(int i=0;i<yes.shades;i++){
            const LLRenewalShade *g=yes.shade+i;
            if(g->reed.slot!=c->piece||!g->guest)continue;
            assert(g->maker==c->mover&&g->reed.born==c->born&&g->revision==c->revision+1);
            assert(!best||(g->user==best&&g->birth==birth));
            if(!first)first=t;
            last=t;exposures++;
            raw+=g->raw;
            unbound+=fixed(c,g);
            if(g->accumulated>maximum){maximum=g->accumulated;best=g->user;birth=g->birth;}
            if(g->qualified){if(!guest)guest=g->user;paid++;shared+=count>=3;}
        }
    }
    assert(ll_valid(&on)&&ll_valid(&off));
    fprintf(file,"%u,%d,%d,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%d,%d,%d,%.9g,%d,%d,%u,%u,%u,%u\n",
        c->seed,c->epoch,c->tick,world,tide,c->mover,c->birth,c->piece,c->born,c->revision+1,c->peer,peerBorn,peerRev,count,
        end,changed,steps,firstDifferent,exposures,first,last,raw,unbound,raw-unbound,guest,paid,shared,maximum,best,birth,
        ll_hash(&on),ll_tide_hash(&on),ll_hash(&off),ll_tide_hash(&off));
    printf("Sea %u at %d, %d members, %d unchanged ticks, %d positive guest steps, peak credit %.8f for %d, payments %d\n",
        c->seed,c->tick,count,steps,exposures,maximum,best,paid);
}
int main(void){
    FILE *file=NULL;
    assert(!fopen_s(&file,"Guests.csv","w")&&file);
    fprintf(file,"seed,epoch,tick,beforeWorld,beforeTide,mover,birth,piece,born,revision,peer,peerBorn,peerRevision,members,end,changed,unchanged,firstDifferent,exposures,first,last,raw,unbound,extra,firstGuest,paid,groupPaid,maximum,best,bestBirth,onWorld,onTide,offWorld,offTide\n");
    for(int i=0;i<sizeof cases/sizeof *cases;i++)follow(file,cases+i);
    assert(!ferror(file)&&!fclose(file));
    return 0;
}
