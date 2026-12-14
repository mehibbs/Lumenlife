// Reuse the complete 320-light stress case and the same sweep with one
// eligible light. These are solver brackets, never a whole-world estimate.
#define main geometry_checks
#include "Tests/Tools/Geometry.c"
#undef main
__declspec(dllimport) int __stdcall QueryPerformanceCounter(long long *);
__declspec(dllimport) int __stdcall QueryPerformanceFrequency(long long *);
static long long now(int timed){
    long long value=0;
    if(timed)assert(QueryPerformanceCounter(&value));
    return value;
}
static void measure(int count,int round,int order){
    reset();
    LLReedSweep a=sweep(1,120,120,20,0);
    for(int i=count;i>0;i--)light(i,150,120);
    assert(run(&a,1)==count&&stats.pairs==count&&!stats.unresolved);
    LLReedMove expected[320];
    memcpy(expected,result,sizeof expected);
    const int calls=round?128:1;
    long long start=now(round);
    int moved=0;
    for(int j=0;j<calls;j++)moved+=reed_contacts(&a,1,&scene,result,320,NULL);
    long long duration=now(round)-start;
    assert(moved==count*calls);
    for(int i=0;i<count;i++){
        assert(result[i].light==i+1&&result[i].generation==(unsigned)i+91&&result[i].piece==1);
        assert(result[i].x1==expected[i].x1&&result[i].y1==expected[i].y1);
        assert(result[i].x1==expected[0].x1&&result[i].y1==expected[0].y1);
    }
    if(round)printf("%d,%d,%d,%d,%d,%d,%d,%lld\n",round,order,count,calls,moved,stats.iterations,stats.worst,duration);
}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    int timed=!strcmp(argv[1],"measure");
    if(!timed&&strcmp(argv[1],"check"))return 2;
    long long hz=0;
    if(timed){
        assert(QueryPerformanceFrequency(&hz)&&hz>0);
        puts("hz,round,order,lights,calls,moved,evaluations,worst,elapsed");
    }
    for(int round=0;round<=(timed?8:0);round++)for(int order=1;order<=2;order++){
        if(round)printf("%lld,",hz);
        measure((round+order)%2?320:1,round,order);
    }
    if(!timed)puts("PASS 1 and 320 light solver controls");
    return ferror(stdout)!=0;
}
