#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#endif
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#ifdef NDEBUG
#error Assertions required
#endif
#include "../LumenCore/LumenCore.c"
static LLContext sea;
static void reset_world(unsigned seed,int arm){
    variant=arm;
    memset(life,0,sizeof life);
    offered=weighted=net=0;
    pursuits=returned=negative=turnTicks=edges=0;
    ll_init_wild(&sea,seed);
}
static void fixtures(void){
    float original[2][2];
    for(int mirror=0;mirror<2;mirror++)for(int order=0;order<2;order++){
        reset_world(71001,1);
        s.tick=900;
        Mote *a=s.life,*b=a+1;
        a->x=500;b->x=500+(mirror?-20:20);a->y=b->y=500;
        a->angle=b->angle=mirror?PI:0;
        a->energy=b->energy=60;a->motor[2]=b->motor[2]=.7f;
        snapshot();
        assert(fabsf(scale_offer(a,b,10)-12)<.001f&&fabsf(scale_offer(b,a,10)-8)<.001f);
        Mote *first=order?b:a,*second=order?a:b;
        meet(first,second);meet(second,first);
        assert(edges==2);
        for(int k=0;k<2;k++){
            Mote *body=k?b:a;
            if(!mirror&&!order){original[k][0]=body->energy;original[k][1]=drains[k].q;}
            else assert(fabsf(original[k][0]-body->energy)<.001f&&fabsf(original[k][1]-drains[k^order].q)<.001f);
        }
        b->x=a->x;snapshot();
        assert(scale_offer(a,b,10)==10);
        b->birth=s.tick;b->parent=a->id;
        a->cool=b->cool=a->guard=b->guard=0;
        meet(a,b);meet(b,a);assert(!edges);
    }
}
static void survey(FILE *worlds,FILE *bodies,unsigned seed,int arm){
    reset_world(seed,arm);
    long long exposure=0;int empty=0,count=0;
    for(int t=0;t<30*60*HZ;t++){
        exposure+=s.n;
        ll_step(&sea,1);
        count+=edges;balance_tick();
        if(!s.n)empty++;
    }
    assert(ll_valid(&sea)&&count==s.raids&&offered>0&&pursuits>0);
    if(!arm)calibration=(float)(weighted/offered);
    assert(calibration>=.8f&&calibration<=1.2f);
    int roots[31]={0},original=0;
    for(int i=0;i<s.n;i++){
        int r=life[s.life[i].id].root;
        if(r<=30)roots[r]++;
    }
    for(int i=1;i<=30;i++)original+=roots[i]>0;
    double food=0;
    for(int id=1;id<=s.serial;id++){
        Record *r=life+id;
        assert(r->root);
        food+=r->food;
        fprintf(bodies,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.10f,%.10f,%.10f,%.9g,%.9g\n",
            arm,id,r->parent,r->root,r->epoch,r->gen,r->start,r->end,r->paid,r->pursuits,r->hits,
            r->food,r->stolen,r->pursued,r->fang,r->plate);
    }
    fprintf(worlds,"%u,%d,%u,%u,%d,%d,%d,%d,%d,%d,%lld,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.10f,%.10f\n",
        seed,arm,ll_hash(&sea),ll_tide_hash(&sea),s.n,s.epoch,s.births,s.deaths,s.gifts,s.raids,exposure,empty,original,
        s.joins,s.materials.shared,turnTicks,pursuits,returned,negative,calibration,net,food);
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    unsigned saved=ll_fp_begin();fixtures();
    FILE *a=NULL,*b=NULL;char file[80];
    sprintf_s(file,sizeof file,"angles-%u.csv",seed);assert(!fopen_s(&a,file,"w")&&a);
    sprintf_s(file,sizeof file,"lives-%u.csv",seed);assert(!fopen_s(&b,file,"w")&&b);
    fprintf(a,"seed,arm,hash,tideHash,n,epoch,births,deaths,gifts,drains,bodyTicks,emptyTicks,founders,pearls,shared,turnTicks,paid,returned,negative,calibration,net,food\n");
    fprintf(b,"arm,id,parent,root,epoch,gen,start,end,paid,pursuits,hits,food,stolen,pursued,fang,plate\n");
    for(int j=0;j<3;j++)survey(a,b,seed,j);
    assert(!fclose(a)&&!fclose(b));ll_fp_end(saved);
    return 0;
}
