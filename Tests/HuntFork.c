// Secondary diagnostic. Freeze both copies at a natural opportunity,
// replacing only the focal adult's trained weights in one of them.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#error This experiment requires assertions
#endif
#define LL_LAB 1
#include "../LumenCore/LumenCore.c"
static LLContext original,branch;
typedef struct {int any,target,drain;double energy;} Result;
static Result outcome(int index,int target,int reset){
    branch=original;activeContext=&branch;
    Mote *a=s.life+index;
    int id=a->id,head=branch.tide.head;
    if(reset){
        memcpy(a->brain,a->base,sizeof a->brain);
        memcpy(a->hidden,a->bornHidden,sizeof a->hidden);
        memcpy(a->palm.policy,a->palm.origin,sizeof a->palm.policy);
    }
    // Frozen value estimates cannot affect action choice. Retain incoming
    // memory, previous action, fatigue and the ongoing material interaction.
    ll_step(&branch,6*HZ);
    Result result={0};
    for(int i=head;i!=branch.tide.head;i=(i+1)%LL_BEATS){
        LLBeat e=branch.tide.beats[i];
        if(e.a!=id||e.value<=0)continue;
        if(e.kind==LL_PURSUIT||e.kind==LL_TAKE)result.drain=1;
        if(e.kind!=LL_PURSUIT)continue;
        result.any=1;result.energy+=e.value;
        if(e.b==target)result.target=1;
    }
    return result;
}
static int choose(unsigned seed,int *target){
    int best=-1;uint rank=0;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(s.tick-a->birth<60*HZ||a->cool>s.tick||tide_body(a)->track)continue;
        float minDist=sq(132),vision=132+165*a->gene[1];
        Mote *near=NULL;
        for(int j=0;j<s.n;j++)if(j!=i){
            Mote *b=s.life+j;
            float d=d2(a->x,a->y,b->x,b->y);
            if(d<minDist&&tide_visible(b,d,vision)){minDist=d;near=b;}
        }
        if(!near||minDist<sq(50)||tide_soft(near)||near->guard>s.tick)continue;
        uint score=hash(seed^(uint)s.tick^((uint)a->id*0x9e3779b9u));
        if(best<0||score>rank){rank=score;best=i;*target=near->id;}
    }
    return best;
}
int main(int argc,char **argv){
    assert(argc==3);
    unsigned seed=(uint)strtoul(argv[1],NULL,10);
    int minutes=atoi(argv[2]);assert(minutes>=30&&minutes<=180&&minutes%30==0);
    char file[96]; FILE *fp=NULL;
    sprintf_s(file,sizeof file,"fork-%u.csv",seed);
    assert(!fopen_s(&fp,file,"w")&&fp);
    fprintf(fp,"seed,tick,samples,any,birthAny,target,birthTarget,drain,birthDrain,energy,birthEnergy,won,lost,hash,tideHash\n");
    configure("active");ll_init_wild(&original,seed);
    int n=0,won=0,lost=0;
    Result total[2]={0};
    for(int t=10*HZ;t<=minutes*60*HZ;t+=10*HZ){
        ll_step(&original,10*HZ);
        assert(s.serial+MAX<MAX_IDS);
        if(t%(30*60*HZ)==0){
            assert(ll_valid(&original));
            fprintf(fp,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%d,%d,%u,%u\n",
                seed,t,n,total[0].any,total[1].any,total[0].target,total[1].target,total[0].drain,total[1].drain,
                total[0].energy,total[1].energy,won,lost,ll_hash(&original),ll_tide_hash(&original));
            memset(total,0,sizeof total);n=won=lost=0;
            if(t==minutes*60*HZ)break;
        }
        int target=0,k=choose(seed,&target);
        if(k<0)continue;
        float oldNight=night;
        lab.freeze=1;
        Result pair[2];
        for(int b=0;b<2;b++){
            Result q=pair[b]=outcome(k,target,b);
            total[b].any+=q.any;total[b].target+=q.target;total[b].drain+=q.drain;total[b].energy+=q.energy;
        }
        won+=pair[0].any>pair[1].any;lost+=pair[0].any<pair[1].any;n++;
        lab.freeze=0;activeContext=&original;night=oldNight;
    }
    assert(!fclose(fp));
    return 0;
}
