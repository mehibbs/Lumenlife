// Verify the replay cursor and pre-action geometry independently of the
// grouped reader. Check against a context with no tick observer attached.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext live,plain;
static LLShoreTick observation;
static FILE *out;
static void anchor(int t,int light,int birth,unsigned generation){
    int i=0;
    while(i<s.n&&s.life[i].id!=104)i++;
    assert(i<s.n&&s.life[i].birth==8735&&s.epoch==1);
    Mote *a=s.life+i;
    LLShoreLight key;
    float x,y,hx,hy;
    assert(ll_shore_light(&live,light,&key,&x,&y)&&key.born==birth&&key.generation==generation);
    mat_hand(a,&hx,&hy);
    int nearest=0,born=0,available=0;
    float best=1e20f,reach=6.f+9.f*a->reach;
    for(int j=0;j<s.materials.count;j++){
        const LLFrond *p=s.materials.pieces+j;
        if(p->owner&&p->owner!=a->id)continue;
        float d=mat_separation(hx,hy,p);
        if(d<best){best=d;nearest=j+1;born=p->born;}
        available+=d<sq(reach);
    }
    const LLShoreEffort *cost=NULL;
    for(int j=0;j<observation.efforts;j++)if(observation.effort[j].id==104)cost=observation.effort+j;
    assert(cost&&nearest&&s.tick==t&&!memcmp(&live,&plain,sizeof live));
    float z=elevation(x,y),height=z-coast();
    if(t==9404||t==9620||t==10063)assert(height>32&&land(x,y)&&a->walking);
    if(t==9403)assert(nearest==176&&available==1&&best<sq(reach));
    if(t==9404||t==9405){
        assert(nearest==176&&born==3890&&!available&&best>sq(reach));
        assert(!a->holding&&!cost->piece&&!cost->grip&&!cost->carry);
    }
    if(t==9404)assert(ll_hash(&live)==2406786339u&&ll_tide_hash(&live)==2605097947u);
    if(t==9405)assert(ll_hash(&live)==909101686u&&ll_tide_hash(&live)==3255064248u);
    if(t==9621)assert(ll_hash(&live)==89274771u&&ll_tide_hash(&live)==1696693231u);
    if(t==10064)assert(ll_hash(&live)==3729036376u&&ll_tide_hash(&live)==3234209776u);
    fprintf(out,"%d,%u,%u,%d,%d,%d,%d,%u,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        t,ll_hash(&live),ll_tide_hash(&live),a->id,a->holding,light,birth,generation,a->x,a->y,x,y,
        root(d2(a->x,a->y,x,y))-(rBody(a)+7),z,height,coast(),nearest,born,available,cost->piece,
        root(best),reach,a->grip,cost->grip,cost->carry);
}
int main(void){
    assert(ll_init_rules(&live,709,LL_RULE_WORKING_SHORE_V1));
    plain=live;
    assert(!fopen_s(&out,"Anchors.csv","w")&&out);
    fputs("tick,world,tide,actor,held,light,birth,generation,hx,hy,x,y,gap,elevation,height,coast,nearest,born,available,charged,reachDistance,pickup,pressure,grip,carry\n",out);
    const int times[]={9403,9404,9405,9501,9620,9621,9622,9717,10063,10064,10089,10090};
    for(int k=0;k<sizeof times/sizeof *times;k++){
        const int t=times[k];
        ll_step(&plain,t-plain.state.tick);
        while(live.state.tick<t)assert(ll_shore_step(&live,&observation)&&observation.scope.complete);
        if(t<9600)anchor(t,169,8986,6);
        else if(t<10000)anchor(t,304,9350,4);
        else anchor(t,199,8834,5);
    }
    assert(!ferror(out)&&!fclose(out));
    return 0;
}
