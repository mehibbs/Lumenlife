// One sea per process. FieldReader.h is the unchanged 10.0 active counter
// pass without its main function, generated only in local scratch.
#include "FieldReader.h"
#include "Census.h"
static LLFootingTick sample;
#include "Pair.h"
static LLShoreTick shore;
static Traveller visitor[MAX_IDS];
static BankMap maps[257];
static byte ready[257];
static Departure history[MAT_MAX];
static Census v;
static FILE *routes,*pairs,*counts,*paths;
static double totalWear,grip,carry,passive,haul;
static int qualified,sharedLoad,loadedStarts,loadedEnds,transactions;
static float previousWear[MAT_MAX];
static int previousBirth[MAT_MAX];
static FILE *table(uint seed,uint rule,const char *kind,const char *header){
    char path[100];FILE *file=NULL;
    assert(sprintf_s(path,sizeof path,"%u-%u-%s.csv",seed,rule,kind)>0);
    assert(!fopen_s(&file,path,"w")&&file);
    fprintf(file,"%s\n",header);
    return file;
}
static void tables(uint seed,uint rules){
    routes=table(seed,rules,"Routes","seed,rules,epoch,id,birth,anchor,start,level,entry,last,exitBank,end,flags,turn,"
        "load,loadBorn,steps,wet,wetRelief,bearing,span,guest,piece,peer,cost,shade,wear,distance,slip,energy0,energy1,x1,y1");
    pairs=table(seed,rules,"Pairs","seed,rules,epoch,entry,id,birth,anchor,start,level,prior,priorTide,hash,tide,x0,y0,load,loadBorn,"
        "contactX,contactY,weight,piece,born,revision,grab,joined,maker,peer,peerBorn,peerRevision,peerGrab,peerJoin,peerMaker,"
        "contact,baseSpeed,speed,relief,"
        "onEnd,onBank,onFlags,onTurn,onSteps,onWet,onRelief,onBearing,onSpan,onGuest,onCost,onSignal,onShade,onWear,onDistance,onSlip,onEnergy0,onEnergy1,"
        "offEnd,offBank,offFlags,offTurn,offSteps,offWet,offRelief,offBearing,offSpan,offGuest,offCost,offSignal,offShade,offWear,offDistance,offSlip,offEnergy0,offEnergy1,"
        "motor,surface,rng,supply,benefit");
    counts=table(seed,rules,"Counts","seed,rules,tick,actorTicks,loaded,openWater,edge,bearing,recovered,loadedBearing,"
        "shadeMissing,shadeTravel,shadeRuns,wetShade,firmShade,entries,unanchored,eligible,closed,passes,returns,unassisted,partial,spans,guests,"
        "reversed,changedLoad,censored,deaths,interrupted,limits,loadedStarts,loadedEnds,matched,verified,sharedLoad,transactions,"
        "shade,incremental,wear,totalWear,passive,haul,distance,slip,debit,grip,carry");
    paths=table(seed,rules,"Drift","tick,rng,travel,materials");
    print_fields();
}
static const BankMap *frozen_map(int level){
    assert(level>=0&&level<=256);
    if(!ready[level]){bank_build(maps+level,sea.terrain,level);ready[level]=1;}
    return maps+level;
}
static void route(const Journey *j){
    if(expected[j->id].id){
        assert(!memcmp(expected+j->id,j,sizeof *j));
        expected[j->id].id=0;verified++;
    }
    loadedEnds+=!!j->load.slot;
    fprintf(routes,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
        "%.10g,%.10g,%.10g,%.10g,%.10g,%.9g,%.9g,%.9g,%.9g\n",
        sea.seed,sea.shore.rules,j->scope.epoch,j->id,j->birth,j->start.tick,j->start.bank,j->start.level,
        j->scope.tick,j->last,j->exitBank,j->end,j->flags,j->turned,j->load.slot,j->load.born,j->steps,j->wet,
        j->wetRelief,j->bearing,j->span,j->guest,j->choices?j->candidate[0].one.slot:0,j->choices?j->candidate[0].two.slot:0,
        j->cost,j->shade,j->wear,j->distance,j->slip,j->energy0,j->energy1,j->x,j->y);
}
static uint mix_float(uint key,float x){
    uint u;memcpy(&u,&x,sizeof u);
    return (key^u)*16777619u;
}
static void sites(void){
    uint travelHash=2166136261u,materialHash=2166136261u;
    int order[MAX],users[MAT_MAX]={0};
    for(int i=0;i<sample.count;i++){
        const LLFootingActor *a=sample.actor+i;
        assert(a->id>0&&a->id<MAX_IDS);
        travelHash=mix_float(mix_float(mix_float(travelHash^a->id,a->x1),a->y1),a->energy1);
        int pos=i;
        while(pos&&sample.actor[order[pos-1]].id>a->id){order[pos]=order[pos-1];pos--;}
        order[pos]=i;
        if(!a->contact)continue;
        for(int k=0;k<LL_FOOTING_FEET;k++){
            int piece=a->foot[k].piece;
            if(!piece)continue;
            int first=1;
            for(int z=0;z<k;z++)if(a->foot[z].piece==piece)first=0;
            if(first)users[piece-1]++;
        }
    }
    const BankMap *now=frozen_map(sample.level);
    for(int i=0;i<sample.count;i++){
        const LLFootingActor *a=sample.actor+order[i];
        Traveller *who=visitor+a->id;
        int level=who->active?who->route.start.level:who->anchor.bank?who->anchor.level:sample.level;
        int events=observe(who,&v,now,frozen_map(level),&sample,a,history,s.tick==DURATION);
        if(events&TRIP_STARTED)loadedStarts+=!!a->held.slot;
        if(events&TRIP_MATCHABLE){
            qualified++;
            if(matched<TRIP_SAMPLE)pair_trial(&who->route,frozen_map(level),a,history,pairs);
        }
        if(events&TRIP_FINISHED)route(&who->route);
    }
    for(int j=0;j<shore.efforts;j++){grip+=shore.effort[j].grip;carry+=shore.effort[j].carry;}
    for(int j=0;j<shore.hauls;j++){
        const LLShoreHaul *h=shore.haul+j;
        if(h->release==LL_SHORE_HELD)continue;
        int i=h->reed.slot-1;
        const LLFrond *p=s.materials.pieces+i;
        if(p->placed==s.tick)history[i]=(Departure){s.epoch,h->holder,p->born,p->revision,p->grabTick,p->placed,h->release};
    }
    for(int i=0;i<s.materials.count;i++){
        const LLFrond *p=s.materials.pieces+i;
        materialHash=mix_float(mix_float(mix_float(materialHash^p->born,p->x),p->y),p->wear);
        if(i<sample.pieces){
            const LLFootingBearing *b=sample.bearing+i;
            float before=previousBirth[i]==p->born?previousWear[i]:0;
            assert(b->reed.born==p->born&&b->wear0>=before);
            passive+=b->wear0-before;
            double other=(double)p->wear-b->wear0-b->wear;
            // Native rejoining can reduce accumulated wear. Its net
            // contribution stays outside the pressure debit.
            haul+=other;
            transactions+=b->wear>0;sharedLoad+=users[i]>1;
        }
        previousWear[i]=p->wear;previousBirth[i]=p->born;
    }
    fprintf(paths,"%d,%u,%u,%u\n",s.tick,s.rng,travelHash,materialHash);
}
static void summary(void){
    checkpoint();
    assert(qualified==v.eligible&&fabs(v.debit-lab.cost)<.00001&&fabs(v.wear-totalWear)<.0001);
    fprintf(counts,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
        "%d,%d,%d,%d,%d,%d,%d,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f\n",
        sea.seed,sea.shore.rules,s.tick,v.actorTicks,v.loaded,v.openWater,v.edge,v.bearing,v.recovered,v.loadedBearing,
        v.shadeMissing,v.shadeTravel,v.shadeRuns,v.wetShade,v.firmShade,v.entries,v.unanchored,v.eligible,v.closed,
        v.passes,v.returns,v.unassisted,v.partial,v.spans,v.guests,v.reversed,v.changedLoad,v.censored,v.deaths,
        v.interrupted,v.limits,loadedStarts,loadedEnds,matched,verified,sharedLoad,transactions,
        v.shade,s.materials.saved,v.wear,totalWear,passive,haul,v.distance,v.slip,v.debit,grip,carry);
}
int main(int argc,char **argv){
    assert(argc==3);
    uint seed=(uint)strtoul(argv[1],NULL,10),rule=(uint)strtoul(argv[2],NULL,10);
    assert(seed==709||(seed>=71001&&seed<=71048));
    assert(rule==100||rule==103||rule==104||rule==10401);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    tables(seed,rule);
    configure("active");
    assert(ll_init_rules(&sea,seed,rule));admitted();
    for(int t=1;t<=DURATION;t++){
        int prior=s.serial,head=sea.tide.head;
        exposures+=s.n;
        for(int i=0;i<s.materials.count;i++)degrees[i]=mat_degree(s.materials.pieces+i);
        if(footing_rule(rule)){
            if(matched<TRIP_SAMPLE&&!((t-1)%TRIP_LIMIT))bookmark=sea;
            assert(ll_footing_step(&sea,&sample,&shore));
            double debit;
            if(!audit_use(&sample,0,&debit)){
                fprintf(stderr,"Invalid use ledger %u %u %d\n",seed,rule,t);return 2;
            }
            totalWear+=debit;
        }else{
            footingRecord=&sample;
            assert(ll_shore_step(&sea,&shore));footingRecord=NULL;
        }
        assert(s.tick==t&&sample.scope.tick==t&&sample.scope.complete&&shore.scope.complete&&
            sample.scope.seed==seed&&sample.scope.rules==rule&&sample.scope.epoch==s.epoch);
        if(prior!=s.serial)admitted();
        after_tick(head);sites();
        if(t==1920||t==9600||t==11520||t==DURATION)summary();
    }
    assert(v.closed==v.entries&&matched==verified&&loadedEnds==loadedStarts);
    FILE *files[]={routes,pairs,counts,paths};
    for(int i=0;i<4;i++)assert(!ferror(files[i])&&!fclose(files[i]));
    return ferror(stdout)!=0;
}
