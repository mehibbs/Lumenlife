// Retain the historical definition and numbering of stationary components.
// This translation unit uses the unmodified native observer on completed ticks.
#define main homes_main
#include "../Homes/Homes.c"
#undef main
#include "Readback.h"

enum { LAST=30*60*HZ };
typedef struct {
    int tick,id,walking;
    float x,y,angle,gathered;
} Sample;
_Static_assert(sizeof(Sample)==28,"Unexpected sample layout");

static void smoke(void){
    check_graph();
    ll_init_wild(&world,709);
    ll_step(&world,9600);
    assert(ll_hash(&world)==3312381551u&&ll_tide_hash(&world)==3506400662u&&!ll_social_hash(&world));
    ll_init_social(&world,709);
    ll_step(&world,9600);
    assert(ll_hash(&world)==2582052840u&&ll_tide_hash(&world)==2560111041u&&ll_social_hash(&world)==1353585997u);
    puts("PASS 709 at 9600 under both rules");
    readback();
}

static void survey(unsigned seed,int social){
    const char *arm=social?"social":"wild";
    groups=report("episodes",seed,arm,"episode,epoch,begin,end,count,x,y,censored,guestUses");
    users=report("visits",seed,arm,"tick,epoch,id,maker,frond,born,revision,placed,x,y,guest,episode,previous,away,nearby,placePrevious,placeAway");
    FILE *pieces=report("geometry",seed,arm,"episode,frond,born,revision,placed,maker,x,y,angle,half,width,a,b,c");
    FILE *checks=report("checks",seed,arm,"seed,social,tick,hash,tideHash,socialHash,epoch,population,births,deaths,firstSite,uses,shared,returns");
    char name[80];FILE *paths=NULL;
    sprintf_s(name,sizeof name,"paths-%u-%s.bin",seed,arm);
    assert(!fopen_s(&paths,name,"wb")&&paths);
    if(social)ll_init_social(&world,seed);else ll_init_wild(&world,seed);
    observe_people();
    for(int tick=1;tick<=LAST;tick++){
        ll_step(&world,1);
        assert(s.tick==tick);
        observe_people();
        const LLMaterials *m=&s.materials;
        int old=issued;
        if(m->count)components();
        if(old!=issued)for(int i=0;i<m->count;i++){
            if(group[i]<0||shelter[group[i]].key<=old)continue;
            const LLFrond *p=m->pieces+i;
            assert(!p->owner&&p->half<27.01f);
            fprintf(pieces,"%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d\n",
                shelter[group[i]].key,i+1,p->born,p->revision,p->placed,p->maker,
                p->x,p->y,p->angle,p->half,p->width,p->links[0],p->links[1],p->links[2]);
        }
        observe_users();
        Sample sample[MAX];
        for(int i=0;i<s.n;i++){
            Mote *a=s.life+i;
            assert(rBody(a)*(1.06f+.52f*a->reach)<26.f);
            sample[i]=(Sample){tick,a->id,a->walking,a->x,a->y,a->angle,tide_body(a)->gathered};
        }
        assert(fwrite(sample,sizeof *sample,s.n,paths)==(size_t)s.n);
        if(tick==1920||tick==9600||tick==11520||tick==LAST){
            assert(ll_valid(&world));
            fprintf(checks,"%u,%d,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d\n",seed,social,tick,ll_hash(&world),
                ll_tide_hash(&world),ll_social_hash(&world),s.epoch,s.n,s.births,s.deaths,m->firstSite,m->uses,m->shared,m->returns);
        }
    }
    for(int i=0;i<MAT_MAX;i++)finish(shelter+i,1);
    assert(!fclose(groups)&&!fclose(users)&&!fclose(pieces)&&!fclose(checks)&&!fclose(paths));
}

int main(int argc,char **argv){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    if(argc==1){smoke();return 0;}
    assert(argc==3&&HZ==16);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert((seed==71003||seed==71028)&&(!strcmp(argv[2],"0")||!strcmp(argv[2],"1")));
    survey(seed,atoi(argv[2]));
    return 0;
}
