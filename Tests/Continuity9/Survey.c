// Reuse the historical episode, visit and life census against this checkout's
// native core. Each process follows exactly one sea. Hooks see a private build.
#define main historical_main
#include "../Homes/Homes.c"
#undef main

static FILE *members,*joins,*clean,*camera,*credit,*encounters;
static LLContext shadow;
static int founding,trigger,nJoins,nRepairs,nClean;
typedef struct {int epoch,episode,born,revision,piece,start,paid;float energy;} Receipt;
static Receipt receipt[PEOPLE];
static double effort[MAT_MAX];

// The camera can inherit a frond, its age or its credits from a previous
// population. Replay the predicate on a scratch copy with an era boundary.
static void milestone(void){
    const LLMaterials *m=&world.state.materials;
    if(!m->links||!m->shared||(trigger&&m->firstSite!=s.tick))return;
    if(s.epoch==1 && !m->firstSite)return;
    shadow.state.tick=s.tick;
    shadow.state.materials=*m;
    LLMaterials *q=&shadow.state.materials;
    q->firstSite=0;
    for(int i=0;i<q->count;i++){
        LLFrond *p=q->pieces+i;
        if(p->joined && p->joined<founding)p->joined=founding;
        if(p->placed<founding || p->foreignTick<founding ||
           person[p->maker].epoch!=s.epoch || person[p->foreignUser].epoch!=s.epoch){
            p->foreignTick=0;p->jointSaved=0;
        }
    }
    activeContext=&shadow;mat_sites();activeContext=&world;
    if(m->firstSite==s.tick || q->firstSite){
        fprintf(camera,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",s.epoch,founding,s.tick,
            m->firstSite==s.tick,q->firstSite!=0,m->firstSite==s.tick?m->sitePiece:0,
            q->firstSite?q->sitePiece:0,q->firstSite?q->siteAge:0,
            m->firstSite==s.tick?m->siteAge:0,m->firstSite==s.tick?m->siteMakers:0,
            q->firstSite?q->siteMakers:0,m->firstSite==s.tick?m->siteUsers:0,
            q->firstSite?q->siteUsers:0,q->firstSite?q->siteFirst:0);
        if(m->firstSite==s.tick){
            int h=group[m->sitePiece-1];
            assert(h>=0);
            for(int i=0;i<m->count;i++)if(group[i]==h){
                const LLFrond *p=m->pieces+i;
                fprintf(credit,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g\n",
                    s.tick,s.epoch,shelter[h].key,i+1,p->born,p->revision,p->maker,person[p->maker].epoch,
                    p->placed,p->joined,p->foreignUser,p->foreignTick,p->jointSaved);
            }
        }
    }
    if(s.epoch==1)assert(q->firstSite==m->firstSite);
    if(q->firstSite)trigger=s.tick;
}

static void paid_tick(Mote *a,int i,float saved){
    LLFrond *p=s.materials.pieces+i;
    LLExposure *v=s.materials.visits+slot(a);
    int h=group[i],ep=h>=0?shelter[h].key:0;
    assert(a->id<PEOPLE);
    Receipt *u=receipt+a->id;
    // Called just after the native accumulator resets, before adding saved.
    // Do not transfer a partial credit to a different standing structure.
    if(!v->energy || !ep || ep!=u->episode || u->epoch!=s.epoch ||
       u->born!=p->born || u->revision!=p->revision || u->piece!=i+1)
        *u=(Receipt){s.epoch,ep,p->born,p->revision,i+1,s.tick};
    u->energy+=saved;
    if(!v->paid && v->energy+saved>=.056f)u->paid=s.tick;
}

static void carry_cost(Mote *a,float amount){
    if(!a->holding)return;
    int i=a->holding-1;
    if(s.materials.pieces[i].grabTick==s.tick)effort[i]=0;
    effort[i]+=amount;
}

static void on_link(int i,int j,Mote *a,int repair){
    LLFrond *p=s.materials.pieces+i,*q=s.materials.pieces+j;
    assert(p->maker==a->id && p->placed==s.tick && p->grabTick<=s.tick);
    nJoins++;nRepairs+=repair;
    fprintf(joins,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        s.tick,s.epoch,a->id,i+1,p->born,p->revision,j+1,q->born,q->revision,repair,p->grabTick,
        p->x,p->y,q->x,q->y,p->wear,q->wear,effort[i],root(d2(p->liftX,p->liftY,p->x,p->y)));
}

static void structures(void){
    const LLMaterials *m=&s.materials;
    for(int i=0;i<m->count;i++){
        int h=group[i];
        if(h<0 || shelter[h].begin!=s.tick)continue;
        const LLFrond *p=m->pieces+i;
        fprintf(members,"%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%d,%d,%d,%d,%d\n",
            shelter[h].key,i+1,p->born,p->revision,p->maker,p->placed,p->fixed,
            p->x,p->y,p->links[0],p->links[1],p->links[2],p->previousWorker,p->builder);
    }
    if(lastUse==m->uses)return;
    for(int k=0;k<MAT_VISITORS;k++){
        const LLExposure *v=m->visits+k;
        if(v->visitTick!=s.tick)continue;
        int i=v->visited-1,h=group[i];
        const Receipt *u=receipt+v->actor;
        assert(u->paid==s.tick);
        int valid=h>=0 && u->episode==shelter[h].key && u->epoch==s.epoch &&
            u->energy>=.056f && u->start>shelter[h].begin;
        nClean+=valid;
        fprintf(clean,"%d,%d,%d,%d,%.9g,%d\n",s.tick,v->actor,i+1,u->start,u->energy,valid);
    }
}
static void survey(int seed,int social,const char *arm){
    if(social)ll_init_social(&world,seed);else ll_init_wild(&world,seed);
    if(!strcmp(arm,"frozen"))s.handControl=HAND_FROZEN;
    else if(!strcmp(arm,"noGrip"))s.materials.controls=MAT_NO_GRIP;
    else assert(!strcmp(arm,"usual"));
    char tag[30];
    sprintf_s(tag,sizeof tag,"%d-%s",social,arm);
    plain=report("world",seed,tag,"seed,social,arm,tick,hash,tideHash,socialHash,epoch,births,deaths,population,firstSite,siteEra,x,y,placements,uses,shared,returns,repairs,episodes,empty,bodyTicks,joins,cleanUses");
    records=report("people",seed,tag,"id,epoch,parent,root,gen,entry,death");
    users=report("visits",seed,tag,"tick,epoch,user,maker,frond,born,revision,placed,x,y,guest,episode,previous,away,nearby,placePrevious,placeAway");
    groups=report("groups",seed,tag,"episode,epoch,begin,end,pieces,x,y,censored,visits");
    members=report("members",seed,tag,"episode,frond,born,revision,maker,placed,fixed,x,y,l1,l2,l3,previousWorker,builder");
    joins=report("joins",seed,tag,"tick,epoch,maker,p,bp,rp,q,bq,rq,repair,grab,x,y,qx,qy,wp,wq,effort,distance");
    clean=report("clean",seed,tag,"tick,user,frond,start,saved,valid");
    camera=report("camera",seed,tag,"epoch,founding,tick,raw,local,original,piece,age,rawAge,rawMakers,localMakers,rawUsers,localUsers,localFirst");
    credit=report("credit",seed,tag,"tick,epoch,episode,frond,born,revision,maker,makerEra,placed,joined,user,foreignTick,paid");
    encounters=report("encounters",seed,tag,"tick,epoch,kind,a,b,credit,x,y");
    observe_people();
    int empty=0;
    long long bodyTicks=0;
    for(int t=1;t<=28800;t++){
        int deaths=s.deaths,epoch=s.epoch,head=world.tide.head;
        ll_step(&world,1);
        if(epoch!=s.epoch){assert(s.epoch==epoch+1);founding=t;trigger=0;}
        observe_people();
        bodyTicks+=s.n;empty+=!s.n;
        if(deaths!=s.deaths){
            for(int i=1;i<=s.serial;i++)if(person[i].seen<t&&!person[i].death){person[i].death=t;deaths++;}
            assert(deaths==s.deaths);
        }
        if(s.materials.count){
            components();structures();observe_users();milestone();
        }
        for(int i=head;i!=world.tide.head;i=(i+1)%LL_BEATS){
            LLBeat e=world.tide.beats[i];
            if(e.kind==LL_GIVE||e.kind==LL_TAKE||e.kind==LL_SHARE||e.kind==LL_PURSUIT)
                fprintf(encounters,"%d,%d,%d,%d,%d,%.9g,%.9g,%.9g\n",e.tick,s.epoch,e.kind,e.a,e.b,e.value,e.x,e.y);
        }
        if(t%960==0){
            assert(ll_valid(&world));
            if(s.handControl&HAND_FROZEN)for(int k=0;k<s.n;k++){
                const LLPalm *h=&s.life[k].palm;
                assert(!memcmp(h->policy,h->origin,sizeof h->policy));
            }
        }
        if(t==1920||t==9600||t==11520||t==28800){
            const LLMaterials *m=&s.materials;
            assert(nJoins==m->joins&&nRepairs==m->repairs);
            if(m->controls&MAT_NO_GRIP)assert(!m->grips&&!m->uses&&!m->placements&&!issued);
            fprintf(plain,"%d,%d,%s,%d,%u,%u,%u,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%d,%d,%d,%d,%d,%d,%d,%lld,%d,%d\n",
                seed,social,arm,t,ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world),s.epoch,
                s.births,s.deaths,s.n,m->firstSite,eraAtSite,m->siteX,m->siteY,m->placements,m->uses,
                m->shared,m->returns,m->repairs,issued,empty,bodyTicks,m->joins,nClean);
        }
    }
    for(int i=0;i<MAT_MAX;i++)finish(shelter+i,1);
    for(int i=1;i<=s.serial;i++){
        Person *p=person+i;
        fprintf(records,"%d,%d,%d,%d,%d,%d,%d\n",i,p->epoch,p->parent,p->root,p->gen,p->entry,p->death);
    }
    FILE *files[]={plain,records,users,groups,members,joins,clean,camera,credit,encounters};
    for(int i=0;i<sizeof files/sizeof *files;i++){assert(!ferror(files[i]));assert(!fclose(files[i]));}
}
int main(int argc,char **argv){
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    assert(argc==4);
    int seed=atoi(argv[1]),social=atoi(argv[2]);
    assert(seed>=71001&&seed<=71048&&(social==0||social==1));
    survey(seed,social,argv[3]);
    return 0;
}
