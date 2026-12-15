// Inspect the saved native enrollment frames, without advancing any world.
// No future occupancy enters the choice of alternative.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
enum { PRIOR=480, SITES=8 };
typedef struct { int id,birth;float x,y;int piece,born,grab;float cx,cy; } Frame;
typedef struct { int site,at,kept;float x,y; } Site;
typedef struct {
    float x,y,height,fertility,cover,range;
    int n,prior,lights,pearls,worked;
} Place;
static Frame positions[PRIOR][MAX];
static int count[PRIOR];
static Site sites[SITES];
static LLContext state;
static int used,seed,social,epoch;
static FILE *table;
static int near_point(float x,float y,float a,float b){return d2(x,y,a,b)<=96.f*96.f;}
static int worked(float x,float y){
    for(int j=0;j<s.materials.count;j++){
        const LLFrond *p=s.materials.pieces+j;
        if((p->maker||p->grabTick||mat_degree(p))&&near_point(x,y,p->x,p->y))return 1;
    }
    return 0;
}
static Place describe(float x,float y,const Site *anchor){
    Place p={x,y,elevation(x,y)-coast(),habitat_sample(x,y,0)};
    if(anchor)p.range=sqrtf(d2(x,y,anchor->x,anchor->y));
    p.worked=worked(x,y);
    for(int j=0;j<s.n;j++)p.n+=near_point(x,y,s.life[j].x,s.life[j].y);
    for(int j=0;j<FOOD;j++){
        const Light *l=s.lights+j;
        if(l->type&&near_point(x,y,l->x,l->y)){p.lights++;p.pearls+=l->type==2;}
    }
    for(int t=0;t<PRIOR;t++)for(int k=0;k<count[t];k++)
        p.prior+=near_point(x,y,positions[t][k].x,positions[t][k].y);
    for(int i=0;i<9;i++){
        float u=x+(i?48*cs(i*TAU/8):0),v=y+(i?48*sn(i*TAU/8):0),best=0;
        for(int j=0;j<s.materials.count;j++){
            const LLFrond *b=s.materials.pieces+j;
            if(!b->owner&&d2(u,v,b->x,b->y)<=72.f*72.f)
                best=mx(best,mat_shade(mat_separation(u,v,b),b->width,b->wet,mat_degree(b),b->wear));
        }
        p.cover+=best/9;
    }
    return p;
}
static void report(const Site *source,const Site *target,int kind,int possible,int within,int id,Place p){
    fprintf(table,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d\n",
        seed,social,epoch,s.tick,source?source->site:0,target->site,kind,possible,within,id,p.x,p.y,
        p.height,p.fertility,p.cover,p.range,p.n,p.prior,p.lights,p.pearls,p.worked);
}
static void comparison(const Site *source,const Site *target){
    Place a=describe(target->x,target->y,source);
    report(source,target,0,1,1,target->site,a);
    for(int kind=1;kind<=2;kind++){
        float lowest=1e30f;int best=0,possible=0,within=0;Place chosen={0};
        for(int i=0;i<(kind==1?s.materials.count:FOOD);i++){
            float x,y;
            if(kind==1){
                const LLFrond *p=s.materials.pieces+i;
                if(p->owner||p->maker||p->grabTick||mat_degree(p))continue;
                x=p->x;y=p->y;
            }else{
                if(!s.lights[i].type)continue;
                x=s.lights[i].x;y=s.lights[i].y;
            }
            if(land(x,y)!=land(a.x,a.y)||d2(a.x,a.y,x,y)<=192.f*192.f||worked(x,y))continue;
            int overlap=0;
            if(source)for(int k=0;k<used;k++)if(sites[k].kept&&sites[k].at<=s.tick&&
                d2(x,y,sites[k].x,sites[k].y)<=192.f*192.f)overlap=1;
            if(overlap)continue;
            Place b=describe(x,y,source);
            if(kind==2&&b.lights<2)continue;
            possible++;
            int close=abs(a.n-b.n)<=1&&abs(a.pearls-b.pearls)<=1&&abs(a.lights-b.lights)<=2&&
                fabsf(a.height-b.height)<=60;
            if(!close&&(!source||within))continue;
            if(close){
                if(!within)lowest=1e30f;
                within++;
            }
            float score=sq((a.prior-b.prior)/(float)PRIOR)+sq((float)(a.n-b.n))+sq(.6f*(a.lights-b.lights))+
                sq((float)(a.pearls-b.pearls))+sq((a.height-b.height)/40.f)+sq(2*(a.fertility-b.fertility))+
                sq(5*(a.cover-b.cover))+sq((a.range-b.range)/96.f);
            if(score<lowest){lowest=score;chosen=b;best=i+1;}
        }
        report(source,target,kind,possible,within,best,chosen);
    }
}
static void evaluate(int at){
    char name[80];FILE *file=NULL;
    assert(sprintf_s(name,sizeof name,"%d-%d.bin",seed,at)>0);
    assert(!fopen_s(&file,name,"rb")&&file&&fread(&state,sizeof state,1,file)==1);
    assert(!fclose(file)&&ll_valid(&state)&&s.tick==at&&s.epoch==epoch&&(int)state.seed==seed);
    uint h=ll_hash(&state);
    for(int j=0;j<used;j++){
        const Site *b=sites+j;
        if(b->at==at)comparison(NULL,b);
        if(!b->kept)continue;
        for(int i=0;i<used;i++){
            const Site *a=sites+i;
            if(i!=j&&a->kept&&a->at<=at&&b->at<=at&&(a->at==at||b->at==at))comparison(a,b);
        }
    }
    assert(ll_hash(&state)==h);
}
int main(void){
    FILE *input=NULL;
    assert(!fopen_s(&input,"Selection.txt","r")&&input);
    assert(!fopen_s(&table,"Choices.csv","w")&&table);
    fputs("seed,social,epoch,at,source,target,kind,possible,within,slot,x,y,height,fertility,shade,range,n,traffic,food,pearls,worked\n",table);
    for(int world=0;world<4;world++){
        assert(fscanf_s(input,"%d%d%d%d",&seed,&social,&epoch,&used)==4&&used>=2&&used<=SITES);
        assert(seed==71014||seed==71009||seed==71002||seed==71010);
        for(int k=0;k<used;k++){
            Site *r=sites+k;
            assert(fscanf_s(input,"%d%d%d%f%f",&r->site,&r->at,&r->kept,&r->x,&r->y)==5);
        }
        char name[64];FILE *track=NULL;
        assert(sprintf_s(name,sizeof name,"%d-Track.bin",seed)>0);
        assert(!fopen_s(&track,name,"rb")&&track);
        memset(count,0,sizeof count);
        for(int t=7000;t<=28800;t++){
            for(int k=0;k<used;k++)if(sites[k].at==t){evaluate(t);break;}
            int head[3];
            assert(fread(head,sizeof head,1,track)==1&&head[0]==t&&head[2]>=0&&head[2]<=MAX);
            assert(fread(positions[t%PRIOR],sizeof(Frame),head[2],track)==(size_t)head[2]);
            count[t%PRIOR]=head[1]==epoch?head[2]:0;
        }
        assert(!fclose(track));
    }
    assert(!fclose(input)&&!ferror(table)&&!fclose(table));
    return 0;
}
