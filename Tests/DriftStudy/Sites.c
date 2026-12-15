#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../Screens/Opening.h"

typedef struct {
    unsigned seed;
    int tick,piece,born,revision,grab,release;
    LLShoreLight light;
    unsigned world,tide;
    int neighbour,neighbourBorn;
} Site;
static const Site sites[]={
#include "../../Source/Lumenlife/FlowSites.inl"
};

static LLContext live,copy,plain;
static LLFlowTick flow[2];
static LLShoreTick shore[2];
static int same(LLShoreLight a,LLShoreLight b){
    return a.slot==b.slot&&a.born==b.born&&a.generation==b.generation;
}
static LLFlowPath route(int i,const Site *site){
    for(int j=0;j<flow[i].count;j++)if(same(flow[i].move[j].light,site->light))return flow[i].move[j];
    assert(0);
    return (LLFlowPath){0};
}

static void verify(const Site *site){
    assert(ll_init_rules(&live,site->seed,LL_RULE_FLOW));
    plain=live;
    int mover=0;
    if(site->release){
        ll_step(&live,site->release-1);
        assert(ll_flow_step(&live,flow,shore)&&flow->scope.complete&&shore->scope.complete);
        for(int i=0;i<shore->hauls;i++){
            const LLShoreHaul *h=shore->haul+i;
            if(h->reed.slot!=site->piece)continue;
            assert(h->reed.born==site->born&&h->revision==site->revision&&h->release>1);
            const LLFrond *r=live.state.materials.pieces+site->piece-1;
            assert(!r->owner&&r->grabTick==site->grab&&(r->x!=r->liftX||r->y!=r->liftY||r->angle!=r->liftAngle));
            mover=h->holder;
        }
        assert(mover);
    }
    ll_step(&live,site->tick-1-ll_tick(&live));
    copy=live;
    LLFlowOmit mask={0};
    int active=1,masked=0,contacts=0,meal[2]={0},who[2]={0},sweep[2]={0};
    float absorbed[2]={0},furthest=0;
    ScreenOpening opening={0};
    static LLFrond incoming[MAT_MAX];
    for(int t=site->tick;t<site->tick+96;t++){
        const int count=live.state.materials.count;
        if(site->neighbour)memcpy(incoming,live.state.materials.pieces,count*sizeof *incoming);
        assert(ll_flow_step(&live,flow,shore));
        if(site->neighbour)for(int i=0;i<flow->count;i++){
            const LLFlowPath *p=flow->move+i;
            if(same(p->light,site->light))
                screen_opening(&opening,incoming,count,site->piece,p->x0,p->y0,p->x1,p->y1);
        }
        if(t==site->tick){
            LLFlowPath m=route(0,site);
            assert(m.reed.slot==site->piece&&m.reed.born==site->born&&m.revision==site->revision);
            assert(m.grabTick==site->grab&&m.contenders==1&&m.radius>0);
            assert(ll_hash(&live)==site->world&&ll_tide_hash(&live)==site->tide);
            mask=(LLFlowOmit){flow->scope,m.light,m.reed,m.revision,m.grabTick};
        }
        assert(active?ll_flow_masked_step(&copy,&mask,flow+1,shore+1):ll_flow_step(&copy,flow+1,shore+1));
        if(!flow[1].masked)active=0;
        masked+=flow[1].masked;
        if(t==site->tick){
            LLFlowPath a=route(0,site),b=route(1,site);
            assert(active&&a.x0==b.x0&&a.y0==b.y0&&a.freeX==b.freeX&&a.freeY==b.freeY);
            assert(a.x1!=b.x1||a.y1!=b.y1);
            assert(flow[0].count==flow[1].count);
            for(int i=0;i<flow[0].count;i++)if(!same(flow[0].move[i].light,site->light))
                assert(!memcmp(flow[0].move+i,flow[1].move+i,sizeof(LLFlowPath)));
        }
        for(int j=0;j<2;j++){
            assert(flow[j].scope.complete&&shore[j].scope.complete&&flow[j].scope.tick==t);
            for(int i=0;i<flow[j].count;i++){
                LLFlowPath *p=flow[j].move+i;
                if(p->reed.slot!=site->piece||!same(p->light,site->light))continue;
                if(!j)contacts++;
                else assert(!active);
            }
            for(int i=0;i<shore[j].effects;i++)if(same(shore[j].effect[i].light,site->light))sweep[j]++;
            for(int i=0;i<shore[j].meals;i++){
                LLShoreMeal *food=shore[j].meal+i;
                if(!same(food->light,site->light))continue;
                assert(!meal[j]);meal[j]=t;who[j]=food->eater;absorbed[j]=food->absorbed;
            }
        }
        const Light *a=live.state.lights+site->light.slot-1,*b=copy.state.lights+site->light.slot-1;
        if(a->type&&b->type&&a->birth==site->light.born&&b->birth==site->light.born&&
           live.shore.generation[site->light.slot-1]==site->light.generation&&
           copy.shore.generation[site->light.slot-1]==site->light.generation)
            furthest=fmaxf(furthest,sqrtf(d2(a->x,a->y,b->x,b->y)));
    }
    ll_step(&plain,site->tick+95);
    assert(!memcmp(&live,&plain,sizeof live)&&ll_valid(&live)&&ll_valid(&copy));
    if(site->seed==71024){
        assert(mover==262&&masked==71&&!meal[0]&&meal[1]==23580&&who[1]==303);
        assert(!sweep[0]&&!sweep[1]&&fabsf(absorbed[1]-12.7661448f)<.00001f);
    }
    if(site->neighbour){
        assert(opening.tick==17968&&opening.neighbour==site->neighbour&&opening.born==site->neighbourBorn);
        assert(opening.clearance>.39&&fabs(opening.width-23.803)<.001);
        printf("PASS wet opening %.4f at %d, clearance %.4f\n",opening.width,opening.tick,opening.clearance);
    }
    printf("PASS sea %u tick %d mover %d reed %d light %d contacts %d masked %d separation %.4f sweeps %d/%d meals %d # %d %.4f / %d # %d %.4f\n",
        site->seed,site->tick,mover,site->piece,site->light.slot,contacts,masked,furthest,sweep[0],sweep[1],
        meal[0],who[0],absorbed[0],meal[1],who[1],absorbed[1]);
}
int main(void){
    for(int i=0;i<sizeof sites/sizeof *sites;i++)verify(sites+i);
    return 0;
}
