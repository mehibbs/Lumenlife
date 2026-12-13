// Read complete ticks of the native bridge. No laboratory switches or edits to the integrator.
#include <assert.h>
#include <limits.h>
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
#error Keep assertions enabled
#endif

enum { MINUTE=60*HZ, EARLY=12*MINUTE, PEOPLE=4096 };
static LLContext sea;
static int generation[PEOPLE],eraStart;
#ifdef FOLLOW_UP
static FILE *visitors;
#endif

// One row per sea. First occurrences are ticks (0 if absent).
#define FIELDS(X) \
    X(seed) X(social) X(tick) X(terrain) X(initial) X(bed) \
    X(world2) X(tide2) X(memory2) X(world10) X(tide10) X(memory10) \
    X(hash) X(tideHash) X(socialHash) X(epoch) X(births) X(deaths) X(bodyTicks) X(emptyTicks) \
    X(firstLand) X(deposit) X(firstReach) X(firstCarry) X(firstMove) X(firstPlaced) X(firstBuild) \
    X(firstUse) X(firstShared) X(firstJoint) X(firstThree) X(firstStill10) X(firstTwoPlaced) \
    X(firstTwoHands) X(firstOnePaid) X(firstTwoPaid) X(firstMovers) X(firstGuests) \
    X(firstSpan) X(firstAge) X(firstSite) X(firstYounger) X(firstReturn) X(firstRepeat) \
    X(reach) X(press) X(grips) X(moves) X(placements) X(joins) X(breaks) X(uses) X(shared) X(returns) \
    X(peakMovers) X(peakGuests) X(onlySize) X(onlyHeld) X(onlyMover) X(onlyGuest) \
    X(onlySpan) X(onlyAge) X(onlyGen) X(siteEpoch) X(siteMakers) X(siteUsers) X(siteAge) \
    X(siteStill) X(siteNext) X(siteLater30) X(siteMixed) X(siteYounger) X(sitePiece) X(siteMaker) X(siteUser) \
    X(episodes) X(standingTicks) X(still10) X(longestTicks) X(guestVisits) X(crossEra) \
    X(stableVisits) X(credited) X(multiple) X(returning) X(any30) X(homes)
#define DECLARE(name) unsigned name;
typedef struct { FIELDS(DECLARE) } Record;
static Record row;
#define FIRST(field) do { if(!row.field)row.field=s.tick; } while(0)
static unsigned digest(unsigned h,const void *data,size_t length){
    const byte *p=data;
    for(size_t i=0;i<length;i++)h=(h^p[i])*16777619u;
    return h;
}
static unsigned memory_hash(void){
#ifdef HISTORICAL
    return 0;
#else
    return ll_social_hash(&sea);
#endif
}

// An episode follows the physical group, independently of the game's camera test.
// The smallest piece number indexes storage. A new key invalidates previous visits.
typedef struct { int key,born,revision,links[MAT_LINKS]; float x,y,angle; } Stamp;
typedef struct { int key,epoch,start,end,count,guest,first,multiple,back,span,repeat,site; } Episode;
typedef struct { int key,visit,away; } Trip;
static Stamp stamps[MAT_MAX];
static Episode groups[MAT_MAX];
static Trip trips[MAT_MAX][PEOPLE];
static int anchor[MAT_MAX];
static int unchanged(const LLFrond *p,const Stamp *q,int key){
    return q->key==key&&q->born==p->born&&q->revision==p->revision&&q->x==p->x&&q->y==p->y&&
           q->angle==p->angle&&!memcmp(q->links,p->links,sizeof q->links);
}
static Episode *standing(const int *members,int n){
    int head=members[0];
    Episode *e=groups+head;
    int same=e->key&&e->epoch==s.epoch&&e->end==s.tick-1&&e->count==n;
    for(int j=0;j<n;j++){
        int k=members[j];
        anchor[k]=head;
        if(same&&!unchanged(s.materials.pieces+k,stamps+k,e->key))same=0;
    }
    if(!same){
        *e=(Episode){++row.episodes,s.epoch,s.tick,s.tick,n};
        for(int j=0;j<n;j++){
            int k=members[j];
            const LLFrond *p=s.materials.pieces+k;
            stamps[k]=(Stamp){e->key,p->born,p->revision,{p->links[0],p->links[1],p->links[2]},p->x,p->y,p->angle};
        }
    }
    e->end=s.tick;
    unsigned age=s.tick-e->start;
    row.standingTicks++;
    if(age>row.longestTicks)row.longestTicks=age;
    if(age==10*HZ){row.still10++;FIRST(firstStill10);}
    if(e->guest)for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        Trip *t=&trips[head][a->id];
        if(t->key!=e->key||t->away)continue;
        int k=0;
        for(;k<n;k++){
            const LLFrond *p=s.materials.pieces+members[k];
            if(d2(p->x,p->y,a->x,a->y)<=sq(72.f))break;
        }
        if(k==n)t->away=s.tick;
    }
    return e;
}

// Count contributions on the *current* graph, including earlier credits retained
// through a change of neighbours. This is intentionally different from standing().
static void components(void){
    const LLMaterials *m=&s.materials;
    int members[MAT_MAX],workers[MAT_MAX],guests[MAT_MAX];
    byte seen[MAT_MAX]={0};
    memset(anchor,-1,sizeof anchor);
    for(int i=0;i<m->count;i++){
        if(seen[i]||!mat_degree(m->pieces+i))continue;
        int n=1,held=0,placed=0,hand=0,different=0,paid=0,nw=0,nu=0,mixed=0,younger=0;
        int oldest=s.tick,first=s.tick,last=0,minGen=INT_MAX,maxGen=0;
        members[0]=i;seen[i]=1;
        for(int j=0;j<n;j++){
            const LLFrond *p=m->pieces+members[j];
            held|=p->owner!=0;
            if(p->maker){
                placed++;
                if(!hand)hand=p->maker;
                if(hand!=p->maker)different=1;
            }
            if(p->joined<oldest)oldest=p->joined;
            if(p->maker&&p->foreignTick&&p->foreignTick>=p->joined&&p->jointSaved>=.056f){
                paid++;
                nw=mat_distinct(workers,nw,p->maker);
                nu=mat_distinct(guests,nu,p->foreignUser);
                if(p->gen<minGen)minGen=p->gen;
                if(p->gen>maxGen)maxGen=p->gen;
                if(p->foreignGen>maxGen)maxGen=p->foreignGen;
                if(p->foreignTick<first)first=p->foreignTick;
                if(p->foreignTick>last)last=p->foreignTick;
                mixed|=p->maker<eraStart||p->foreignUser<eraStart;
                younger|=p->maker>=eraStart&&p->foreignUser>=eraStart&&p->foreignGen>p->gen;
            }
            for(int k=0;k<MAT_LINKS;k++){
                int q=p->links[k]-1;
                if(q>=0&&!seen[q]){assert(q<m->count&&n<m->count);members[n++]=q;seen[q]=1;}
            }
        }
        if(paid)FIRST(firstJoint);
        Episode *e=NULL;
        if(n>=3&&!held){
            e=standing(members,n);
            FIRST(firstThree);
            if((unsigned)nw>row.peakMovers)row.peakMovers=nw;
            if((unsigned)nu>row.peakGuests)row.peakGuests=nu;
            if(different)FIRST(firstTwoHands);
            if(placed>=2){
                FIRST(firstTwoPlaced);
                if(paid)FIRST(firstOnePaid);
            }
        }
        if(paid<2)continue;
        // Each step below requires simultaneous evidence in a single component.
        int span=last-first>=3*HZ,age=s.tick-oldest>=10*HZ,gen=maxGen>minGen;
        if(e){
            FIRST(firstTwoPaid);
            if(nw>=2){
                FIRST(firstMovers);
                if(nu>=2){
                    FIRST(firstGuests);
                    if(span)FIRST(firstSpan);
                    if(span&&age)FIRST(firstAge);
                }
            }
        }
        int missing=(n<3)+held+(nw<2)+(nu<2)+!span+!age+!gen;
        if(missing==1){
            row.onlySize|=n<3;row.onlyHeld|=held;row.onlyMover|=nw<2;row.onlyGuest|=nu<2;
            row.onlySpan|=!span;row.onlyAge|=!age;row.onlyGen|=!gen;
        }
        if(!missing&&!row.firstSite){
            assert(e&&m->firstSite==s.tick&&m->siteMakers==nw&&m->siteUsers==nu&&m->siteCount==n);
            assert(m->siteFirst==first&&m->siteLast==last&&m->siteAge==s.tick-oldest);
            e->site=s.tick;
            FIRST(firstSite);
            row.siteEpoch=s.epoch;row.siteMixed=mixed;row.siteYounger=younger;
            row.siteStill=s.tick-e->start;
        }
    }
    assert(row.firstSite==(unsigned)m->firstSite);
}

static void visits(void){
    const LLMaterials *m=&s.materials;
    if(row.uses==(unsigned)m->uses)return;
    for(int k=0;k<MAT_VISITORS;k++){
        const LLExposure *v=m->visits+k;
        if(v->visitTick!=s.tick)continue;
        int i=v->visited-1,id=v->actor;
        assert(i>=0&&i<m->count&&id>=eraStart&&id<=s.serial);
        const LLFrond *p=m->pieces+i;
        assert(p->born==v->visitBorn&&p->revision==v->visitRevision&&p->placed<s.tick&&p->maker>0);
        row.uses++;
        if(id==p->maker)continue;
        row.shared++;
        if(p->maker<eraStart){row.crossEra++;continue;}
        row.guestVisits++;
        int head=anchor[i];
        if(head<0)continue;
        Episode *e=groups+head;
        if(e->start==s.tick)continue;
        assert(e->epoch==s.epoch&&e->end==s.tick&&generation[id]>0);
        row.stableVisits++;
        if(generation[id]>p->gen)FIRST(firstYounger);
        if(e->site&&s.tick>e->site){
            FIRST(siteNext);
            if(s.tick-e->site>=30*HZ)FIRST(siteLater30);
        }
        if(!e->guest){e->guest=id;e->first=s.tick;row.credited++;}
        if(id!=e->guest&&!e->multiple){row.multiple++;e->multiple=1;}
        Trip *t=&trips[head][id];
#ifdef FOLLOW_UP
        if(visitors)fprintf(visitors,"%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            row.seed,row.social,s.epoch,s.tick,e->key,e->start,e->count,i+1,p->born,p->revision,p->placed,
            p->maker,p->gen,id,generation[id],t->key==e->key?t->visit:0,t->key==e->key?t->away:0);
#endif
        if(t->key==e->key&&t->away&&s.tick-t->visit>6*HZ){
            assert(t->visit<t->away&&t->away<s.tick);
            if(!e->back){row.returning++;e->back=1;FIRST(firstReturn);}
        }
        *t=(Trip){e->key,s.tick,0};
        if(e->multiple&&!e->span&&s.tick-e->first>=30*HZ){e->span=1;row.any30++;}
        if(e->span&&e->back&&!e->repeat){e->repeat=1;row.homes++;FIRST(firstRepeat);}
    }
    assert(row.uses==(unsigned)m->uses&&row.shared==(unsigned)m->shared);
}

static void observe(void){
    const LLMaterials *m=&s.materials;
    if(!row.deposit){
        FIRST(deposit);
        row.bed=2166136261u;
        for(int i=0;i<m->count;i++){
            const LLFrond *p=m->pieces+i;
            const float origin[]={p->originX,p->originY,p->originAngle,p->half,p->width};
            row.bed=digest(row.bed,origin,sizeof origin);
        }
    }
    // Decisions visible at tick end. The arm rotates before the actual grip check.
    for(int j=0;j<s.n;j++){
        const Mote *a=s.life+j;
        if(a->think==s.tick+6&&a->palm.decisions&&!a->palm.local[5]&&a->palm.local[6]>0){
            FIRST(firstReach);row.reach++;row.press+=a->grip>.15f;
        }
    }
    if(m->placements)FIRST(firstPlaced);
    components();
    visits();
}
static void run(unsigned seed,int social,int end){
    memset(&row,0,sizeof row);memset(groups,0,sizeof groups);
    memset(stamps,0,sizeof stamps);memset(trips,0,sizeof trips);
    row.seed=seed;row.social=social;
#ifdef FOLLOW_UP
    if((seed==91795&&!social)||(seed==91925&&social)){
        char name[64];
        sprintf_s(name,sizeof name,"Visits-%u.csv",seed);
        assert(!fopen_s(&visitors,name,"w")&&visitors);
        fputs("seed,social,epoch,tick,episode,start,pieces,frond,born,revision,placed,mover,moverGen,guest,guestGen,previous,away\n",visitors);
    }
#endif
#ifdef HISTORICAL
    assert(!social);
    ll_init_wild(&sea,seed);
#else
    if(social)ll_init_social(&sea,seed);else ll_init_wild(&sea,seed);
    assert(ll_is_social(&sea)==social);
#endif
    row.terrain=digest(2166136261u,sea.terrain,sizeof sea.terrain);
    row.initial=ll_hash(&sea);
    eraStart=1;
    for(int j=0;j<s.n;j++)generation[s.life[j].id]=s.life[j].gen;
    for(int t=1;t<=end;t++){
        int prev=s.serial,epoch=s.epoch;
        row.bodyTicks+=s.n;
        ll_step(&sea,1);
        assert(s.tick==t&&s.serial<PEOPLE&&s.serial-s.deaths==s.n);
        if(s.epoch!=epoch)eraStart=prev+1;
        if(s.serial!=prev)for(int j=0;j<s.n;j++)generation[s.life[j].id]=s.life[j].gen;
        row.emptyTicks+=!s.n;
        if(s.materials.count)observe();
        if(t==2*MINUTE){row.world2=ll_hash(&sea);row.tide2=ll_tide_hash(&sea);row.memory2=memory_hash();}
        if(t==10*MINUTE){row.world10=ll_hash(&sea);row.tide10=ll_tide_hash(&sea);row.memory10=memory_hash();}
        if(t!=EARLY&&t!=end)continue;
        assert(ll_valid(&sea));
        row.tick=t;row.hash=ll_hash(&sea);row.tideHash=ll_tide_hash(&sea);row.socialHash=memory_hash();
        row.epoch=s.epoch;row.births=s.births;row.deaths=s.deaths;row.firstLand=s.firstLand;
        const LLMaterials *m=&s.materials;
        row.firstCarry=m->firstCarry;row.firstMove=m->firstMove;row.firstBuild=m->firstBuild;
        row.firstUse=m->firstUse;row.firstShared=m->firstShared;
        row.grips=m->grips;row.moves=m->moves;row.placements=m->placements;
        row.joins=m->joins;row.breaks=m->breaks;row.returns=m->returns;
        row.siteMakers=m->siteMakers;row.siteUsers=m->siteUsers;row.siteAge=m->siteAge;
        row.sitePiece=m->sitePiece;row.siteMaker=m->siteMaker;row.siteUser=m->siteUser;
#define VALUE(name) printf("%u,",row.name);
        FIELDS(VALUE)
        printf("%u\n",s.n);
    }
#ifdef FOLLOW_UP
    if(visitors){assert(!fclose(visitors));visitors=NULL;}
#endif
}
int main(int argc,char **argv){
#ifdef _WIN32
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
#endif
    assert(argc==2&&HZ==16);
    unsigned seed=(unsigned)strtoul(argv[1],NULL,10);
    int study=seed>=91001&&seed<=92024;
    assert(study||seed==709||(seed>=71001&&seed<=71048));
#define LABEL(name) #name ","
    puts(FIELDS(LABEL) "population");
    int end=study?EARLY:seed==709?10*MINUTE:30*MINUTE;
#ifdef FOLLOW_UP
    assert(seed==91795||seed==91925);
    end=30*MINUTE;
#endif
    run(seed,0,end);
#ifndef HISTORICAL
    run(seed,1,end);
#endif
    return 0;
}
