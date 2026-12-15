// Matched natural re-encounters with and without one partner-specific sensory input.
#ifdef NDEBUG
#error Tests require assertions
#endif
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
#include "LumenCore/LumenCore.c"

static LLContext field,twin,replay,sham;
static int interactions,opportunities,checks,checked[2],ties,admitted;
static FILE *rows;

static void register_lives(void){
    assert(s.serial<LAST_ID);
    if(s.serial==admitted)return;
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(a->id<=admitted)continue;
        parent[a->id]=a->parent;
        roots[a->id]=a->parent?roots[a->parent]:a->id;
        assert(roots[a->id]);
    }
    for(int id=admitted+1;id<=s.serial;id++)assert(roots[id]);
    admitted=s.serial;
}
static void note(int a,int b,int flag){
    assert(a>0&&a<LAST_ID&&b>0&&b<LAST_ID&&a!=b);
    if(parent[a]==b||parent[b]==a)return;
    Pair *p=&history[a][b];
    if(!p->last)opportunities++;
    if(p->last!=s.tick)p->kind=0;
    p->last=s.tick;p->away=0;
    p->kind|=flag;
}
static void observe_events(int head){
    Tide *t=&field.tide;
    for(int i=head;i!=t->head;i=(i+1)%LL_BEATS){
        LLBeat e=t->beats[i];assert(e.tick==s.tick);
        if(e.kind==LL_SHARE){note(e.a,e.b,SHARED);note(e.b,e.a,SHARED);}
        else if(e.kind==LL_GIVE){note(e.a,e.b,GAVE);note(e.b,e.a,RECEIVED);}
        else if(e.kind==LL_TAKE||e.kind==LL_PURSUIT){note(e.a,e.b,TOOK);note(e.b,e.a,LOST);}
        else continue;
        interactions++;
    }
    if(s.tick%(HZ/2))return;
    for(int i=0;i<s.n;i++)for(int j=i+1;j<s.n;j++){
        Mote *a=s.life+i,*b=s.life+j;
        Pair *p=&history[a->id][b->id];
        if(p->last&&!p->away&&s.tick>p->last&&d2(a->x,a->y,b->x,b->y)>=sq(144)){
            p->away=history[b->id][a->id].away=s.tick;
        }
    }
}
static void score_events(int head){
    Tide *t=&replay.tide;
    for(int i=head;i!=t->head;i=(i+1)%LL_BEATS){
        LLBeat e=t->beats[i];assert(e.tick==s.tick);
        int direct=e.a==focus.a&&e.b==focus.b,back=e.a==focus.b&&e.b==focus.a;
        if(e.kind==LL_GIVE&&e.a==focus.a){
            if(direct){result.gift=1;result.amount+=e.value;}
            else result.otherGift=1;
        }
        if(e.kind==LL_SHARE&&(direct||back))result.shared=1;
        if(e.kind==LL_TAKE||e.kind==LL_PURSUIT){
            if(direct)result.take=1;
            if(back)result.loss=1;
        }
    }
}
static Result branch(int intervention){
    assert(twin.state.tick==focus.tick-1);
    replay=twin;
    mode=intervention;triggered=0;result=(Result){0};
    for(int k=0;k<WINDOW;k++){
        int head=replay.tide.head;
        ll_step(&replay,1);
        if(!k){
            assert(triggered);
            if(mode==PASS)assert(!memcmp(&field,&replay,sizeof field));
        }
        score_events(head);
    }
    assert(s.tick==focus.tick+WINDOW-1);
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        if(a->id==focus.a){result.alive=1;result.energy=a->energy;}
        if(a->id==focus.b){result.peerAlive=1;result.peerEnergy=a->energy;}
    }
    mode=QUIET;
    if(intervention==PASS&&!checked[focus.tie>0]){
        sham=twin;ll_step(&sham,WINDOW);
        assert(!memcmp(&sham,&replay,sizeof replay));
        checked[focus.tie>0]=1;checks++;
    }
    return result;
}
static void compare(unsigned seed){
    Result x=branch(PASS),y=branch(MASK);
    assert(x.reads>=1&&y.reads>=1);
    fprintf(rows,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%d,%d,%.9g,%.9g,%d,%d,"
        "%.9g,%.9g,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d",
        seed,focus.epoch,focus.tick,focus.a,focus.b,focus.rootA,focus.rootB,focus.last,focus.kind,
        focus.away,focus.tie,focus.other,focus.distance,x.gift,y.gift,x.amount,y.amount,
        x.shared,y.shared,x.energy,y.energy,x.alive,y.alive,x.otherGift,y.otherGift,
        x.take,y.take,x.loss,y.loss,x.action,y.action,x.peerEnergy,y.peerEnergy,
        x.peerAlive,y.peerAlive,x.reads,y.reads);
    if(swapInput)fprintf(rows,",%d,%.9g",focus.donor,focus.replacement);
    fputc('\n',rows);
    ties++;
}
static FILE *open_table(const char *label,unsigned seed,const char *columns){
    char name[64];FILE *out=NULL;
    sprintf_s(name,sizeof name,"%s-%u.csv",label,seed);
    assert(!fopen_s(&out,name,"w")&&out);
    fprintf(out,"%s\n",columns);
    return out;
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2||argc==3);
    uint seed=(uint)strtoul(argv[1],NULL,10);
    assert(seed>=71001&&seed<=71048);
    swapInput=argc==3;
    if(swapInput)assert(seed<=71024&&!strcmp(argv[2],"swap"));
    char header[512];
    sprintf_s(header,sizeof header,"seed,epoch,tick,a,b,rootA,rootB,priorTick,priorKinds,awayTick,affinity,partnerAffinity,distance,"
        "gift,maskGift,giftEnergy,maskGiftEnergy,shared,maskShared,energy,maskEnergy,alive,maskAlive,otherGift,maskOtherGift,"
        "take,maskTake,loss,maskLoss,action,maskAction,peerEnergy,maskPeerEnergy,peerAlive,maskPeerAlive,reads,maskReads%s",
        swapInput?",donor,replacement":"");
    rows=open_table("scenes",seed,header);
    ll_init_wild(&twin,seed);
    ll_init_wild(&field,seed);register_lives();
    for(int tick=1;tick<=STOP_TICK;tick++){
        int head=field.tide.head;
        count=0;mode=COLLECT;
        ll_step(&field,1);
        mode=QUIET;
        register_lives();
        observe_events(head);
        float oldNight=night;
        for(int i=0;i<count;i++){focus=scenes[i];compare(seed);}
        night=oldNight;
        ll_step(&twin,1);
    }
    assert(!fclose(rows));
    assert(ll_valid(&field)&&ll_valid(&twin)&&!memcmp(&field,&twin,sizeof twin));
    assert(interactions==s.raids+s.gifts+s.joins);
    FILE *audit=open_table("check",seed,"seed,tick,epoch,population,births,deaths,drains,gifts,shares,orderedPairs,reunions,scenes,shams,hash,tideHash");
    fprintf(audit,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u\n",seed,s.tick,s.epoch,s.n,s.births,s.deaths,
        s.raids,s.gifts,s.joins,opportunities,firstSeen,ties,checks,ll_hash(&field),ll_tide_hash(&field));
    assert(!fclose(audit));
    return 0;
}
