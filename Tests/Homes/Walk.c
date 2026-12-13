// A separate replay for the two selected pairs. No study flags or event callbacks.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#endif
#include "LumenCore.c"
#ifdef NDEBUG
#error Enable assertions
#endif
typedef struct {int seed,start,end,guest[4],marker[2],key[2],count[2];} Window;
static const Window windows[]={
    {71003,9449,12584,{105,118,112,0},{27,8},{67,44},{4,3}},
    {71028,18344,21260,{232,304,218,295},{78,87},{312,290},{4,3}}
};
static LLContext world;
static int membership[MAT_MAX],prior[MAT_MAX];
static LLFrond initial[MAT_MAX];
static void geometry(const Window *w,int first,FILE *pieces){
    LLMaterials *m=&s.materials;
    int q[MAT_MAX];
    memset(membership,0,sizeof membership);
    for(int g=0;g<2;g++){
        int idx=w->marker[g]-1,n=1;
        assert(!membership[idx]);
        membership[idx]=w->key[g];q[0]=idx;
        for(int h=0;h<n;h++){
            int i=q[h];
            const LLFrond *p=m->pieces+i;
            assert(!p->owner);
            for(int j=0;j<3;j++){
                int k=p->links[j]-1;
                if(k<0)continue;
                if(!membership[k]){q[n++]=k;membership[k]=w->key[g];}
                assert(membership[k]==w->key[g]);
            }
            if(first){
                initial[i]=*p;
                fprintf(pieces,"%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%d,%d,%d\n",
                    w->seed,w->key[g],i+1,p->born,p->revision,p->placed,p->maker,
                    p->x,p->y,p->angle,p->half,p->width,p->links[0],p->links[1],p->links[2]);
            }else{
                const LLFrond *b=initial+i;
                assert(p->born==b->born&&p->revision==b->revision&&p->maker==b->maker&&p->placed==b->placed);
                assert(p->x==b->x&&p->y==b->y&&p->angle==b->angle&&p->half==b->half&&p->width==b->width);
                assert(!memcmp(p->links,b->links,sizeof p->links));
            }
        }
        assert(n==w->count[g]);
    }
    if(first)memcpy(prior,membership,sizeof prior);
    else assert(!memcmp(prior,membership,sizeof prior));
}
static int record_tick(int tick){
    switch(tick){
        case 10238:case 10538:case 18723:case 19451:return 1;
    }
    return 0;
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2);
    int which=atoi(argv[1]);
    assert(which==0||which==1);
    const Window *w=&windows[which];
    FILE *pieces=NULL,*walk=NULL;
    assert(!fopen_s(&pieces,"Pieces.csv","w")&&!fopen_s(&walk,"Walk.csv","w"));
    fprintf(pieces,"seed,episode,frond,born,revision,placed,maker,x,y,angle,half,width,link1,link2,link3\n");
    fprintf(walk,"seed,tick,id,x,y,angle,energy,frond\n");
    ll_init_wild(&world,w->seed);
    ll_step(&world,w->start-1);
    for(int tick=w->start;tick<=w->end;tick++){
        ll_step(&world,1);
        assert(s.tick==tick&&s.epoch==1);
        geometry(w,tick==w->start,pieces);
        for(int j=0;j<4&&w->guest[j];j++){
            int id=w->guest[j],frond=0;
            for(int k=0;k<MAT_VISITORS;k++){
                const LLExposure *v=s.materials.visits+k;
                if(v->visitTick==tick&&v->actor==id)frond=v->visited;
            }
            for(int k=0;k<s.n;k++){
                const Mote *a=s.life+k;
                if(a->id!=id)continue;
                if(tick%4&&tick!=w->start&&tick!=w->end&&!frond&&!record_tick(tick)&&a->birth!=tick)continue;
                fprintf(walk,"%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%d\n",w->seed,tick,id,a->x,a->y,a->angle,a->energy,frond);
            }
        }
    }
    ll_step(&world,28800-w->end);
    assert(ll_valid(&world));
    FILE *check=NULL;
    assert(!fopen_s(&check,"WalkCheck.csv","w"));
    fprintf(check,"seed,hash,tideHash\n%d,%u,%u\n",w->seed,ll_hash(&world),ll_tide_hash(&world));
    assert(!fclose(check)&&!fclose(pieces)&&!fclose(walk));
    return 0;
}
