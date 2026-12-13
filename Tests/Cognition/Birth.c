// Follow a bud in its actual sea. Each branch starts after the entire
// admission tick, including any other births and slot removals.
#define LL_LAB 1
#include "Common.h"
#include "Garden.h"
static LLContext sea,branch;
static FILE *births,*checks,*patches;
static struct {int tick;LLContext world;} pending[4];
static int verified;

static void remember_twin(void){
    for(int i=0;i<4;i++)if(!pending[i].tick){
        pending[i].tick=s.tick;pending[i].world=branch;
        return;
    }
    assert(0);
}
static void check_twins(void){
    for(int i=0;i<4;i++)if(pending[i].tick==s.tick){
        assert(!memcmp(&sea,&pending[i].world,sizeof sea));
        pending[i].tick=0;verified++;
    }
}
static void compare(int frozen){
    const int id=enrolled,social=sea.social.enabled,start=s.tick,epoch=s.epoch;
    Mote *child=find_id(id);
    assert(child&&child->birth==start&&child->parent&&child->ageLimit<240*HZ);
    if(!frozen)retain_donor(child,slot(child));
    float savedNight=night;
    for(int mask=0;mask<=FULL;mask++){
        branch=sea;activeContext=&branch;night=savedNight;
        Mote *a=find_id(id);
        SocialBody *extra=social?social_body(a):NULL;
        set_policy(a,extra,&omitted,&noSocialMotor,FULL^mask);
        if(mask==FULL||frozen)assert(!memcmp(&branch,&sea,sizeof branch));
        // Restore just the omitted groups on a scratch animal. Every other
        // byte of the admitted child and its social history must be intact.
        Mote restored=*a;
        SocialBody scratch=branch.social.bodies[slot(a)];
        set_policy(&restored,&scratch,child,sea.social.bodies+slot(a),FULL^mask);
        assert(!memcmp(&restored,child,sizeof restored));
        assert(!memcmp(&scratch,sea.social.bodies+slot(a),sizeof scratch));
        memset(depth,0,sizeof depth);
        focal=id;depth[id]=1;children=0;
        lab.byId[id]=0;
        const int ends[]={30,120,240};
        for(int j=0;j<(deep&&!frozen?3:1);j++){
            ll_step(&branch,start+ends[j]*HZ-s.tick);
            assert(ll_valid(&branch));
            if(mask==(frozen?0:FULL))remember_twin();
            if(frozen){
                assert(!memcmp(&branch,&pending[0].world,sizeof branch));
                continue;
            }
            Mote *live=find_id(id);
            int grandchildren=0;
            for(int k=0;k<s.n;k++)grandchildren+=depth[s.life[k].id]==3;
            if(j==2)assert(!live);
            assert(!live||live->kids==children);
            fprintf(births,"%u,%d,%d,%d,%d,%d,%d,%d,%d,%.8f,%.8f,%d,%d,%d\n",
                sea.seed,social,epoch,start,id,child->parent,child->gen,mask,ends[j],
                lab.byId[id],live?live->energy:0,!!live,children,grandchildren);
        }
        focal=0;
    }
    if(frozen)pending[0].tick=0;
    activeContext=&sea;night=savedNight;enrolled=0;
}
static void run(uint seed,int social,int frozen){
    configure(frozen?"frozen":"active");
    duration=(social?30:60)*MINUTE;
    lastMinute=lastBlock=-1;verified=0;
    memset(donors,0,sizeof donors);
    begin(&sea,seed,social);
    for(int t=1;t<=duration+240*HZ;t++){
        observing=1;ll_step(&sea,1);observing=0;
        check_twins();
        if(enrolled){
            compare(frozen);
            if(frozen)return;
        }
        if(t==30*MINUTE||t==duration){
            assert(ll_valid(&sea));
            fprintf(checks,"%u,%d,%d,%u,%u,%u,%d,%d,%d,%d,%d\n",seed,social,t,ll_hash(&sea),
                ll_tide_hash(&sea),ll_social_hash(&sea),s.epoch,s.n,s.births,s.deaths,verified);
        }
    }
    assert(!frozen&&verified);
    for(int i=0;i<4;i++)assert(!pending[i].tick);
    garden(patches,seed,social);
}
int main(int argc,char **argv){
    int repeat=argc==3&&!strcmp(argv[2],"repeat");
    assert(argc==2||repeat);
    uint seed=(uint)atoi(argv[1]);assert(seed>=71001&&seed<=71048);
    if(repeat)assert(seed>71024);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    uint saved=ll_fp_begin();
    births=table("Birth",seed,"seed,social,epoch,tick,id,parent,gen,mask,seconds,food,energy,alive,buds,grandchildren");
    checks=table("Checks",seed,"seed,social,tick,hash,tideHash,socialHash,epoch,n,births,deaths,twinsThroughTick");
    patches=table("Garden",seed,"seed,social,epoch,earlyTick,earlyId,lateTick,lateId,body,policy,keep,frozen,side,patch,practice,food");
    for(int social=repeat;social<=(repeat||seed<=71024);social++){
        if(seed==71001)run(seed,social,1);
        run(seed,social,0);
    }
    assert(!fclose(births)&&!fclose(checks)&&!fclose(patches));
    ll_fp_end(saved);
    return 0;
}
