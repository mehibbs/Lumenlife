// Standalone native observer. Read only completed ticks of the historical bridge.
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
#error This study requires assertions
#endif

enum { PEOPLE=4096, MIN_SIZE=3, SECOND=16 };
typedef struct {
    int entry,parent,root,epoch,gen,death,seen;
    int previous,away;
} Person;
typedef struct {
    int key,begin,end,epoch,count,paid;
    float x,y;
    int visited[PEOPLE],left[PEOPLE];
} Episode;
typedef struct {int group,born,revision,link[3];float x,y,angle;} Stamp;
static LLContext world;
static Person person[PEOPLE];
static Episode shelter[MAT_MAX];
static Stamp prior[MAT_MAX];
static int group[MAT_MAX];
static int issued,admitted,eraAtSite,lastUse,lastShared,classic;
static FILE *plain,*users,*records,*groups;

static FILE *report(const char *what,unsigned seed,const char *arm,const char *header){
    char name[100];FILE *file=NULL;
    sprintf_s(name,sizeof name,"%s-%u-%s.csv",what,seed,arm);
    assert(!fopen_s(&file,name,"w")&&file);
    fprintf(file,"%s\n",header);
    return file;
}
static void observe_people(void){
    assert(s.serial<PEOPLE);
    for(int i=0;i<s.n;i++){
        Mote *a=s.life+i;
        Person *p=person+a->id;
        if(!p->root){
            p->parent=a->parent;p->entry=s.tick;p->gen=a->gen;p->epoch=s.epoch;
            p->root=a->parent?person[a->parent].root:a->id;
            assert(p->root&&person[p->root].epoch==p->epoch);
            admitted++;
        }
        assert(p->epoch==s.epoch&&!p->death);
        p->seen=s.tick;
    }
    assert(admitted==s.serial);
}
static void departed(int head,int *members,int count){
    Episode *e=shelter+head;
    if(!e->paid)return;
    for(int k=0;k<s.n;k++){
        Mote *a=s.life+k;
        if(!e->visited[a->id]||e->left[a->id])continue;
        int away=1;
        for(int j=0;j<count;j++){
            const LLFrond *p=s.materials.pieces+members[j];
            if(d2(a->x,a->y,p->x,p->y)<=sq(72.f)){away=0;break;}
        }
        if(away)e->left[a->id]=s.tick;
    }
}
static void finish(Episode *e,int censored){
    if(!e->key)return;
    fprintf(groups,"%d,%d,%d,%d,%d,%.6f,%.6f,%d,%d\n",e->key,e->epoch,e->begin,e->end,e->count,e->x,e->y,censored,e->paid);
    e->key=0;
}
// A component is identified by its least piece number. Each member must still
// belong to it with the same identity, links, position, revision and orientation.
static void components(void){
    const LLMaterials *m=&s.materials;
    int seen[MAT_MAX]={0},queue[MAT_MAX];
    memset(group,-1,sizeof group);
    for(int i=0;i<m->count;i++){
        if(seen[i]||!mat_degree(m->pieces+i))continue;
        Episode *e=shelter+i;
        int count=1,held=0,stable=e->key&&e->epoch==s.epoch&&e->end==s.tick-1;
        float x=0,y=0;
        queue[0]=i;seen[i]=1;
        for(int h=0;h<count;h++){
            int slot=queue[h];
            const LLFrond *p=m->pieces+slot;
            const Stamp *b=prior+slot;
            held|=p->owner!=0;
            x+=p->x;y+=p->y;
            if(stable&&(b->group!=i||b->born!=p->born||b->revision!=p->revision||
               b->x!=p->x||b->y!=p->y||b->angle!=p->angle||memcmp(b->link,p->links,sizeof b->link)))stable=0;
            for(int j=0;j<3;j++){
                int k=p->links[j]-1;
                if(k<0)continue;
                assert(k<m->count);
                if(seen[k])continue;
                assert(count<MAT_MAX);
                queue[count++]=k;seen[k]=1;
            }
        }
        if(held||count<MIN_SIZE)continue;
        if(!stable||count!=e->count){
            finish(e,0);
            memset(e,0,sizeof *e);
            e->key=++issued;e->begin=s.tick;e->epoch=s.epoch;e->count=count;
            e->x=x/count;e->y=y/count;
        }
        e->end=s.tick;
        for(int h=0;h<count;h++)group[queue[h]]=i;
        departed(i,queue,count);
    }
    for(int i=0;i<m->count;i++){
        if(shelter[i].key&&shelter[i].end<s.tick)finish(shelter+i,0);
        const LLFrond *p=m->pieces+i;
        Stamp *r=prior+i;
        r->group=group[i];r->born=p->born;r->revision=p->revision;
        r->x=p->x;r->y=p->y;r->angle=p->angle;
        memcpy(r->link,p->links,sizeof r->link);
    }
}
static void observe_users(void){
    const LLMaterials *m=&s.materials;
    if(!m->count)return;
    if(m->firstSite==s.tick)eraAtSite=s.epoch;
    if(eraAtSite==s.epoch){
        for(int j=0;j<s.n;j++){
            const Mote *a=s.life+j;
            Person *p=person+a->id;
            if(p->previous&&!p->away&&d2(a->x,a->y,m->siteX,m->siteY)>sq(144.f))p->away=s.tick;
        }
    }
    if(lastUse==m->uses)return;
    for(int k=0;k<MAT_VISITORS;k++){
        const LLExposure *v=m->visits+k;
        if(v->visitTick!=s.tick)continue;
        int i=v->visited-1,id=v->actor;
        assert(i>=0&&i<m->count&&id>0&&id<=s.serial);
        const LLFrond *p=m->pieces+i;
        assert(p->born==v->visitBorn&&p->revision==v->visitRevision&&p->maker>0&&p->placed<s.tick);
        assert(person[id].epoch==s.epoch);
        lastUse++;
        int maker=p->maker,anchor=group[i],key=0,prev=0,away=0,nearby=0,placePrev=0,placeAway=0;
        if(id!=maker)lastShared++;
        int shared=id!=maker&&person[maker].epoch==s.epoch;
        if(shared&&anchor>=0&&shelter[anchor].begin<s.tick){
            Episode *e=shelter+anchor;
            key=e->key;prev=e->visited[id];away=e->left[id];
            e->paid++;e->visited[id]=s.tick;e->left[id]=0;
        }
        if(shared&&eraAtSite==s.epoch&&d2(p->x,p->y,m->siteX,m->siteY)<=sq(96.f)){
            nearby=1;
            Person *u=person+id;
            placePrev=u->previous;placeAway=u->away;
            u->previous=s.tick;u->away=0;
        }
        if(classic&&s.tick==8941&&id==73)assert(maker==65&&i==40&&person[65].death==8929);
        fprintf(users,"%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%d,%d,%d,%d,%d,%d,%d\n",
            s.tick,s.epoch,id,maker,i+1,p->born,p->revision,p->placed,p->x,p->y,shared,key,prev,away,nearby,placePrev,placeAway);
    }
    assert(lastUse==m->uses&&lastShared==m->shared);
}
static void run(uint seed,const char *arm){
    classic=seed==306;
    int end=(classic?12:30)*60*HZ;
    issued=admitted=eraAtSite=lastUse=lastShared=0;
    memset(person,0,sizeof person);memset(shelter,0,sizeof shelter);memset(prior,0,sizeof prior);
    plain=report("world",seed,arm,"seed,arm,tick,hash,tideHash,epoch,births,deaths,population,firstSite,siteEra,x,y,placements,uses,shared,returns,repairs,episodes,empty,bodyTicks");
    records=report("people",seed,arm,"id,epoch,parent,root,gen,entry,death");
    users=report("visits",seed,arm,"tick,epoch,user,maker,frond,born,revision,placed,x,y,guest,episode,previous,away,nearby,placePrevious,placeAway");
    groups=report("groups",seed,arm,"episode,epoch,begin,end,pieces,x,y,censored,visits");
    if(classic)ll_init_shore(&world,seed);else ll_init_wild(&world,seed);
    observe_people();
    if(!strcmp(arm,"frozen"))s.handControl=HAND_FROZEN;
    if(!strcmp(arm,"noGrip"))s.materials.controls=MAT_NO_GRIP;
    long long bodyTicks=0;
    int empty=0;
    for(int t=1;t<=end;t++){
        int deaths=s.deaths;
        ll_step(&world,1);
        observe_people();
        bodyTicks+=s.n;empty+=!s.n;
        if(deaths!=s.deaths){
            for(int i=1;i<=s.serial;i++)if(person[i].seen<t&&!person[i].death){person[i].death=t;deaths++;}
            assert(deaths==s.deaths);
        }
        if(s.materials.count)components();
        observe_users();
        if(t%960==0){
            assert(ll_valid(&world));
            if(s.handControl&HAND_FROZEN)for(int k=0;k<s.n;k++){
                const LLPalm *h=&s.life[k].palm;
                assert(!memcmp(h->policy,h->origin,sizeof h->policy));
            }
        }
    }
    for(int i=0;i<MAT_MAX;i++)finish(shelter+i,1);
    for(int i=1;i<=s.serial;i++){
        Person *p=person+i;
        fprintf(records,"%d,%d,%d,%d,%d,%d,%d\n",i,p->epoch,p->parent,p->root,p->gen,p->entry,p->death);
    }
    const LLMaterials *m=&s.materials;
    if(classic)assert(m->firstSite==8941&&ll_hash(&world)==1634034152u&&m->sitePiece==41);
    if(m->controls&MAT_NO_GRIP)assert(!m->uses&&!m->placements&&!m->firstSite&&!m->grips&&!issued);
    fprintf(plain,"%u,%s,%d,%u,%u,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%d,%d,%d,%d,%d,%d,%d,%lld\n",seed,arm,s.tick,
        ll_hash(&world),ll_tide_hash(&world),s.epoch,s.births,s.deaths,s.n,m->firstSite,eraAtSite,m->siteX,m->siteY,
        m->placements,m->uses,m->shared,m->returns,m->repairs,issued,empty,bodyTicks);
    assert(!fclose(plain)&&!fclose(users)&&!fclose(records)&&!fclose(groups));
}
// A synthetic graph verifies the observer across changes to a live component.
static void check_graph(void){
    ll_init_wild(&world,71001);
    assert(!fopen_s(&groups,"NUL","w")&&groups);
    LLMaterials *m=&s.materials;
    LLFrond *p=m->pieces;
    m->count=4;s.n=1;
    p[0].links[0]=2;p[1].links[0]=1;
    p[1].links[1]=3;p[2].links[0]=2;
    s.tick++;components();
    assert(shelter[0].key==1&&shelter[0].count==3);
    shelter[0].paid=1;shelter[0].visited[1]=1;
    s.life[0].x=72;s.life[0].y=0;
    s.tick++;components();
    assert(!shelter[0].left[1]&&shelter[0].key==1);
    s.life[0].x=73;
    s.tick++;components();
    assert(shelter[0].left[1]==s.tick&&shelter[0].key==1);
    p[2].revision++;s.tick++;components();
    assert(shelter[0].key==2&&!shelter[0].visited[1]);
    p[0].born++;s.tick++;components();assert(shelter[0].key==3);
    p[0].x+=.01f;s.tick++;components();assert(shelter[0].key==4);
    p[0].owner=1;s.tick++;components();assert(!shelter[0].key);
    p[0].owner=0;s.tick++;components();assert(shelter[0].key==5);
    p[2].links[1]=4;p[3].links[0]=3;s.tick++;components();
    assert(shelter[0].key==6&&shelter[0].count==4);
    p[2].links[1]=0;p[3].links[0]=0;s.tick++;components();
    assert(shelter[0].key==7&&shelter[0].count==3);
    s.epoch++;s.tick++;components();assert(shelter[0].key==8);
    assert(!fclose(groups));
    puts("PASS stationary membership, departure, replacement, movement, hauling, merge, split and new era");
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2&&HZ==SECOND);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    assert(seed==306||(seed>=71001&&seed<=71048));
    if(seed==306)check_graph();
    run(seed,"usual");
    if(seed!=306){run(seed,"frozen");run(seed,"noGrip");}
    return 0;
}
