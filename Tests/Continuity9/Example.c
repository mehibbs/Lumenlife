// Recheck the selected handoff on the uninstrumented bridge. Each probe is
// exactly one tick from the real route, never the outcome of the last probe.
#define main historical_main
#include "../Homes/Homes.c"
#undef main
static LLContext probe;
static const Mote *who(const LLContext *c,int id){
    for(int i=0;i<c->state.n;i++)if(c->state.life[i].id==id)return c->state.life+i;
    return NULL;
}
static int linked(const LLFrond *p,int id){
    return p->links[0]==id||p->links[1]==id||p->links[2]==id;
}
static void handoff(void){
    FILE *file=NULL;
    assert(!fopen_s(&file,"Handoff.csv","w")&&file);
    fprintf(file,"seed,social,epoch,tick,user,maker,frond,born,revision,other,wear,noRenewal,credit,otherCredit,energy,otherEnergy,visit,alternativeFrond,alternativeCredit\n");
    ll_init_wild(&world,71003);
    int id[]={118,115};
    float old[2]={0};
    for(int t=1;t<=28800;t++){
        int measure=t>=13881&&t<=13894;
        if(t==12585){
            for(int k=0;k<2;k++){
                assert((t+id[k]-1)%HZ);
                old[k]=s.materials.pieces[id[k]-1].wear;
            }
        }
        if(measure){
            probe=world;
            for(int k=0;k<2;k++)probe.state.materials.pieces[id[k]-1].wear=old[k];
            ll_step(&probe,1);
        }
        ll_step(&world,1);
        const LLFrond *p=s.materials.pieces+117;
        if(t>=9410&&t<12585){
            assert(who(&world,105)->holding==118&&p->owner==105&&p->grabTick==9410);
        }
        if(t==12585){
            assert(!who(&world,105)&&!p->owner&&p->maker==105&&p->placed==t&&p->revision==2);
            assert(linked(p,115)&&s.materials.pieces[114].fixed==t&&p->fixed==t);
            for(int k=0;k<2;k++)assert(s.materials.pieces[id[k]-1].wear==old[k]*.79f);
        }
        if(t>12585&&t<=13894)for(int k=0;k<2;k++){
            int i=id[k]-1;
            const LLFrond *q=s.materials.pieces+i;
            assert(!q->owner&&q->fixed==12585&&q->grabTick<12585&&q->born==4058);
            if((t+i)%HZ==0)old[k]=mat_unit(old[k]+(.00049f+.00054f*(1-q->wet))/(1+.67f*mat_degree(q)));
            if(measure)assert(old[k]==probe.state.materials.pieces[i].wear);
        }
        if(measure){
            const Mote *u=who(&world,148),*v=who(&probe,148);
            assert(u&&v&&u->x==v->x&&u->y==v->y&&s.rng==probe.state.rng);
            const LLExposure *e=s.materials.visits+slot((Mote*)u);
            const LLExposure *f=probe.state.materials.visits+(v-probe.state.life);
            assert(f->actor==148&&(!v->assist||f->tick==t));
            float same=f->piece==118&&f->revision==2?v->assist:0;
            assert(e->actor==148&&e->piece==118&&e->tick==t&&e->revision==2);
            assert((e->visitTick==t)==(t==13894));
            fprintf(file,"71003,0,1,%d,148,105,118,4058,2,115,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%.9g\n",
                t,p->wear,old[0],u->assist,same,u->energy,v->energy,e->visitTick==t,
                v->assist?f->piece:0,v->assist);
        }
    }
    assert(ll_valid(&world)&&ll_hash(&world)==1790690459u&&ll_tide_hash(&world)==2516122503u);
    assert(!ferror(file)&&!fclose(file));
}
int main(void){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    check_graph();
    run(306,"usual");
    ll_init_wild(&world,709);ll_step(&world,9600);
    assert(ll_hash(&world)==3312381551u&&ll_tide_hash(&world)==3506400662u&&!ll_social_hash(&world));
    ll_init_social(&world,709);ll_step(&world,9600);
    assert(ll_hash(&world)==2582052840u&&ll_tide_hash(&world)==2560111041u&&ll_social_hash(&world)==1353585997u);
    handoff();
    puts("PASS native classic, wild and social hashes and the 71003 handoff");
    return 0;
}
