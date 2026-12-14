// One process, one sea and one rule. Reuse the 10.0 active counter pass.
#include "FieldReader.h"
#include "Stock.h"
#include "Replay.h"
static LLFlowTick flow;
static LLShoreTick shore;
static Stock poolStats;
static FILE *hits,*accounts,*supply;
static double singleEnergy[MAX_IDS];
static int top,traps,longestStall,primary;
typedef struct {
    int born,grab,revision,holder,holderBirth,epoch,release,reason,changed;
    float x,y,a;
    double grip,carry;
} Work;
typedef struct { unsigned generation; int tick,piece,born,revision,grab,streak; } Visit;
static Work work[MAT_MAX];
static Visit visits[FOOD];
static FILE *table(unsigned seed,unsigned rule,const char *name,const char *header){
    FILE *out=NULL;char file[100];
    assert(sprintf_s(file,sizeof file,"%u-%u-%s.csv",seed,rule,name)>0);
    assert(!fopen_s(&out,file,"w")&&out);
    fprintf(out,"%s\n",header);
    return out;
}
static void release_history(void){
    for(int i=0;i<shore.hauls;i++){
        const LLShoreHaul *h=shore.haul+i;
        const LLFrond *p=s.materials.pieces+h->reed.slot-1;
        Work *w=work+h->reed.slot-1;
        if(p->grabTick==s.tick){
            *w=(Work){p->born,s.tick,p->revision,h->holder,0,s.epoch,0,0,0,h->before.x,h->before.y,h->before.angle};
            for(int j=0;j<priorWorld.state.n;j++)if(priorWorld.state.life[j].id==h->holder)
                w->holderBirth=priorWorld.state.life[j].birth;
        }
        assert(w->born==h->reed.born&&w->grab==p->grabTick&&w->holder==h->holder&&!w->release);
        int charged=0;
        for(int k=0;k<shore.efforts;k++){
            const LLShoreEffort *e=shore.effort+k;
            if(e->id!=h->holder)continue;
            assert(e->piece==h->reed.slot&&e->pair==1);
            w->grip+=e->grip;w->carry+=e->carry;charged++;
        }
        assert(charged==1);
        if(h->release==LL_SHORE_HELD)continue;
        w->release=s.tick;w->reason=h->release;w->revision=p->revision;
        w->changed=p->x!=w->x||p->y!=w->y||p->angle!=w->a;
    }
}
static void contacts(unsigned rule){
    for(int i=0;i<flow.count;i++){
        const LLFlowPath *p=flow.move+i;
        if(!p->reed.slot)continue;
        Visit *v=visits+p->light.slot-1;
        const int first=v->generation!=p->light.generation;
        int repeated=!first&&v->tick==s.tick-1&&v->piece==p->reed.slot&&v->born==p->reed.born&&
            v->revision==p->revision&&v->grab==p->grabTick;
        const int stall=p->x1==p->x0&&p->y1==p->y0;
        int streak=stall?(repeated?v->streak+1:1):0;
        if(streak>longestStall)longestStall=streak;
        traps+=streak==16;
        *v=(Visit){p->light.generation,s.tick,p->reed.slot,p->reed.born,p->revision,p->grabTick,streak};
        if(!first&&streak!=16)continue;
        primary+=first;
        const Work *w=work+p->reed.slot-1;
        const int known=w->grab&&w->epoch==s.epoch&&w->born==p->reed.born&&w->grab==p->grabTick&&
            w->revision==p->revision&&w->release&&w->release<s.tick;
        int eligible=first&&rule==LL_RULE_FLOW&&p->light.born<s.tick&&priorWorld.state.epoch==s.epoch;
        fprintf(hits,"%u,%u,%d,%d,%d,%d,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
            "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.12g,%.12g\n",
            sea.seed,rule,s.epoch,s.tick,p->light.slot,p->light.born,p->light.generation,
            p->reed.slot,p->reed.born,p->revision,p->grabTick,p->kind,p->contenders,p->limit,
            first,eligible,streak,p->maker,p->placed,known?w->holder:0,known?w->holderBirth:0,
            known?w->release:0,known?w->reason:0,known?w->changed:0,
            p->x0,p->y0,p->freeX,p->freeY,p->x1,p->y1,p->contactX,p->contactY,p->fraction,p->radius,
            p->pose.x,p->pose.y,p->pose.angle,p->half,p->width,p->wet,p->wear,
            known?w->grip:0,known?w->carry:0);
        if(!eligible)continue;
        replay_target(&flow,p,0);
        if(known&&w->changed&&p->kind>=LL_FLOW_HANDLED)replay_target(&flow,p,1);
    }
}
static void inputs(void){
    for(int i=0;i<audit.arrived;i++){
        const Arrival *p=audit.arrivals+i;
        fprintf(supply,"%d,%d,%d,%d,%u,%.9g,%.9g\n",p->birth,i,p->type,p->slot,p->generation,p->x,p->y);
    }
    if(audit.offered>audit.arrived)fprintf(supply,"%d,%d,0,0,0,0,0\n",s.tick,audit.offered-audit.arrived);
}
static void report_stock(unsigned rule){
    assert(poolStats.singles==singles&&poolStats.pearls==s.joins);
    fprintf(accounts,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
        "%d,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%d,%.9f\n",
        sea.seed,rule,s.tick,poolStats.initial,poolStats.initialPearls,poolStats.arrivals,poolStats.pearlsIn,poolStats.offered,poolStats.rejected,
        poolStats.expired,poolStats.expiredPearls,poolStats.remaining,poolStats.remainingPearls,poolStats.pearls,
        poolStats.lightTicks,poolStats.shallow,poolStats.proposals,poolStats.vetoed,poolStats.contacts,poolStats.stalls,poolStats.jams,
        poolStats.kind[1],poolStats.kind[2],poolStats.kind[3],poolStats.kind[4],primary,traps,longestStall,poolStats.footprints,
        poolStats.depletedCells,poolStats.clipped,poolStats.moves,poolStats.blocked,poolStats.depletion,poolStats.pearlDebit,
        poolStats.grip,poolStats.carry,top,singleEnergy[top]);
    assert(!poolStats.unresolved);
}
int main(int argc,char **argv){
    assert(argc==3);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10),rule=(unsigned)strtoul(argv[2],NULL,10);
    assert(seed==709||(seed>=71001&&seed<=71048));
    assert(rule==LL_RULE_WORKING_SHORE_V1||flow_rule(rule));
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    hits=table(seed,rule,"Hits","seed,rules,epoch,tick,light,birth,generation,piece,born,revision,grab,kind,contenders,limit,"
        "first,eligible,streak,maker,placed,holder,holderBirth,release,reason,changedPose,x,y,freeX,freeY,actualX,actualY,"
        "contactX,contactY,fraction,radius,reedX,reedY,angle,half,width,wet,wear,grip,carry");
    accounts=table(seed,rule,"Stock","seed,rules,tick,initial,initialPearls,arrivals,pearlsIn,offered,rejected,"
        "expired,expiredPearls,remaining,remainingPearls,pearls,lightTicks,shallow,proposals,vetoed,contacts,stalls,jams,"
        "untouched,linked,handled,placed,primary,traps,longestStall,footprints,depletedCells,clipped,moves,blocked,"
        "depletion,pearlDebit,grip,carry,topEater,topEnergy");
    trace=table(seed,rule,"Trace","start,light,generation,once,tick,mask,sameSupply,sameRng,"
        "onX,onY,onEater,onEnergy,onCommon,onExpired,onMissing,onInterrupt,onOther,"
        "offX,offY,offEater,offEnergy,offCommon,offExpired,offMissing,offInterrupt,offOther");
    supply=table(seed,rule,"Supply","tick,ordinal,type,slot,generation,x,y");
    configure("active");reset_audit();
    assert(ll_init_rules(&sea,seed,rule));
    admitted();open_stock(&poolStats);inputs();
    puts("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,"
         "epoch,population,births,deaths,bodyTicks,firstEmpty,emptyTicks,longestQuietTicks,lines,effective,"
         "eligible60,survived60,turnTicks,overlapTicks,gifts,firstSite,shared,decisions,grips,placements,held,"
         "peakHeld,topCarrier,topHeld,singles,zeroMeals,food,singleEnergy,giftEnergy,cost,signalCost,gripCost,loadCost,"
         "energy,energy10,energy50,energy90");
    for(int t=1;t<=DURATION;t++){
        int prior=s.serial,head=sea.tide.head;
        assert(prior+MAX<MAX_IDS);
        exposures+=s.n;
        for(int i=0;i<s.materials.count;i++)degrees[i]=mat_degree(s.materials.pieces+i);
        if(rule==LL_RULE_FLOW&&s.materials.count)freeze_prior();
        reset_audit();
        if(rule==LL_RULE_WORKING_SHORE_V1)assert(ll_shore_step(&sea,&shore));
        else assert(ll_flow_step(&sea,&flow,&shore));
        assert(s.tick==t&&shore.scope.rules==rule&&shore.scope.complete);
        inputs();
        close_stock(&poolStats,rule==LL_RULE_WORKING_SHORE_V1?NULL:&flow,&shore);
        if(prior!=s.serial)admitted();
        after_tick(head);
        for(int i=0;i<shore.meals;i++){
            const LLShoreMeal *m=shore.meal+i;
            singleEnergy[m->eater]+=m->absorbed;
            if(singleEnergy[m->eater]>singleEnergy[top])top=m->eater;
        }
        if(flow.contacts)contacts(rule);
        if(rule==LL_RULE_FLOW)release_history();
        if(t==1920||t==9600||t==11520||t==DURATION){checkpoint();report_stock(rule);}
    }
    FILE *files[]={hits,trace,accounts,supply};
    for(int i=0;i<4;i++)assert(!ferror(files[i])&&!fclose(files[i]));
    return ferror(stdout)!=0;
}
