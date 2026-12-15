// Equal-weight paired worlds. No conditioning on survival or first landing.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"
static LLContext ctx;
static LLHistory notes;
static int repeated[MAX_IDS];
static void field(unsigned seed,const char *arm,int minutes){
    configure(arm);
    ll_init_shore(&ctx,seed);ll_history_init(&ctx,&notes);
    memset(repeated,0,sizeof repeated);
    int empty=0,extinction=0,circles=0;
    double exposure=0;
    clock_t begin=clock();
    for(int t=1;t<=minutes*60*HZ;t++){
        exposure+=s.n;
        ll_history_step(&ctx,&notes,1);
        assert(s.serial<MAX_IDS&&notes.count==s.n);
        if(!s.n){empty++;if(!extinction)extinction=t;}
        for(int j=0;j<s.n;j++){
            const Mote *a=s.life+j;
            int *v=&repeated[a->id];
            if(a->motor[0]>.7f)*v=(*v>0?*v:0)+1;
            else if(a->motor[0]<-.7f)*v=(*v<0?*v:0)-1;
            else *v=0;
            circles+=abs(*v)>=6*HZ;
        }
        if(t!=120*HZ&&t!=600*HZ&&t!=minutes*60*HZ)continue;
        int original=0,founders=0,families[31]={0};
        double squares=0,top=0;
        for(int j=0;j<s.n;j++){
            LLPerson *p=notes.people+j;
            assert(p->id==s.life[j].id&&p->root>0);
            if(p->id<=30)founders++;
            if(p->root<=30){families[p->root]++;original++;}
        }
        for(int j=1;j<=30;j++)squares+=sq((float)families[j]);
        for(int id=1;id<=s.serial;id++)if(lab.byId[id]>top)top=lab.byId[id];
        double food=lab.solo+lab.paired;
        int valid=ll_valid(&ctx);
        if(seed==306&&!strcmp(arm,"active")&&t==9600)assert(ll_hash(&ctx)==539607571u);
        printf("%u,%s,%d,%d,%u,%d,%.3f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%d,%d,%d,%d,%d,%d,%.7f,%.7f,%.7f,%d,%d,%d,%d,%d,%d,%.6f\n",
            seed,arm,t,s.epoch,ll_hash(&ctx),valid,exposure/HZ,lab.solo,lab.paired,100*HZ*food/exposure,
            lab.drain,lab.taken,lab.given,lab.cost,lab.light,s.n,s.births,s.deaths,founders,extinction,empty,
            squares?original*original/squares:0,food?top/food:0,circles/exposure,
            lab.offers,lab.accepted,lab.decisions,lab.clipped,lab.caps,lab.saturated,(clock()-begin)/(double)CLOCKS_PER_SEC);
        fflush(stdout);
        assert(valid);
    }
}
int main(int argc,char **argv){
    assert(argc==5);
    puts("seed,arm,tick,epoch,hash,valid,creatureSeconds,solo,paired,foodRate,drainGain,drainLoss,transfers,bodyCost,lightCost,alive,births,deaths,founders,firstExtinction,emptyTicks,effective,topShare,circling,offers,selected,decisions,clipped,caps,saturated,runtimeSec");
    for(int i=0;i<atoi(argv[2]);i++){
        char arms[512],*cursor=0;
        strcpy_s(arms,sizeof arms,argv[3]);
        for(char *a=strtok_s(arms,",",&cursor);a;a=strtok_s(0,",",&cursor))field(atoi(argv[1])+i,a,atoi(argv[4]));
    }
    return 0;
}
