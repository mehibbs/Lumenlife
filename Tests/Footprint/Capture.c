// Observer only. The driver installs these callbacks in an ignored copy.
#include "Sample.h"
static LLContext world;
static LLRenewalTick eventsNow;
static Frame frame;
static FILE *frames,*journey,*visits,*replacements,*opportunities,*seas,*pickups;
static int seed,firstPool,firstInEra[SITE_COUNT];
static LLFrond retired[MAT_MAX];
typedef struct {
    int free,loose,virgin,reachLoose,reachVirgin,noPressure,positive,absent,distant,reachable;
    int competitor,pickups,loosePicks,virginPicks,changedStock,gained,lost;
} Access;
static Access accessRows[SITE_COUNT][2];
typedef struct {int site,tick,user,born,local,loose,fresh;} Pickup;
static Pickup carrying[MAT_MAX];
static int expected;
static struct {
    int seen,birth,held,born,winner,maker,qualified;
    float x0,y0,x,y,cover,raw,increment;
} subject;

static int active_site(int k){return seed==sites[k].seed&&s.epoch==sites[k].epoch;}
static int watching(const Mote *a){
    return seed==71014&&s.epoch==2&&s.tick>=22017&&s.tick<=22270&&a->id==312;
}
static void save_frame(int k,int kind,int fine,const LLRelease *release){
    frame.site=k;frame.epoch=s.epoch;frame.tick=s.tick;frame.kind=kind;frame.fine=fine;
    frame.level=coast();frame.count=s.materials.count;
    if(release){
        frame.release=*release;
        assert(release->joins<=MAT_LINKS);
        for(int j=0;j<release->joins;j++){
            const LLRenewalLink *l=eventsNow.link+release->firstLink+j;
            assert(l->kind==LL_RENEWAL_JOIN&&l->reed.slot==release->reed.slot);
            frame.peer[j]=l->peer;
        }
    }
    memcpy(frame.reeds,s.materials.pieces,sizeof frame.reeds);
    memcpy(frame.lights,s.lights,sizeof frame.lights);
    assert(fwrite(&frame,sizeof frame,1,frames)==1);
}
static void after_upkeep(void){
    if(firstPool||!s.materials.count)return;
    firstPool=s.tick;
    assert(s.materials.count==MAT_MAX&&!s.materials.grips&&!s.materials.links);
    for(int k=0;k<SITE_COUNT;k++)if(seed==sites[k].seed)save_frame(k,LOOSE,1,NULL);
}
static void before_return(const LLFrond *p,int i){
    if(p->born){
        assert(!p->owner&&!mat_degree(p)&&p->wear>=1);
        retired[i]=*p;
    }
}
static void after_return(const LLFrond *p,int i){
    const LLFrond *q=retired+i;
    if(q->born)fprintf(replacements,"%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g\n",
        seed,s.epoch,s.tick,i+1,q->born,q->revision,q->x,q->y,p->x,p->y);
}
static void access_at(Mote *a){
    assert(!expected);
    if(watching(a)){subject.x0=a->x;subject.y0=a->y;}
    if(a->holding)return;
    for(int k=0;k<SITE_COUNT;k++){
        const Site *d=sites+k;
        if(!active_site(k)||!inside(d,a->x,a->y))continue;
        Access *v=&accessRows[k][s.tick>=d->enrol];
        float x,y,radius=6.f+9.f*a->reach;
        mat_hand(a,&x,&y);
        int loose=0,fresh=0,nearLoose=0,nearFresh=0,alternative=0,changed=0;
        for(int j=0;j<s.materials.count;j++){
            const LLFrond *p=s.materials.pieces+j;
            if(p->owner||mat_degree(p))continue;
            int local=inside(d,p->x,p->y);
            int within=local&&mat_separation(x,y,p)<sq(radius);
            loose|=local;nearLoose|=within;
            if(p->grabTick)continue;
            fresh|=local;nearFresh|=within;
            if(retired[j].born){
                LLFrond returned=*p;
                returned.x=retired[j].x;returned.y=retired[j].y;
                int here=inside(d,returned.x,returned.y);
                alternative|=here&&mat_separation(x,y,&returned)<sq(radius);
                changed|=here||local;
            }else alternative|=within;
        }
        v->free++;v->loose+=loose;v->virgin+=fresh;
        v->reachLoose+=nearLoose;v->reachVirgin+=nearFresh;
        if(a->grip<=.15f){v->noPressure+=nearFresh;continue;}
        v->positive++;v->absent+=!fresh;v->distant+=fresh&&!nearFresh;v->reachable+=nearFresh;
        v->changedStock+=changed;v->gained+=alternative&&!nearFresh;v->lost+=!alternative&&nearFresh;
        float dx=0,dy=0;
        int nearest=mat_nearest(a,radius,&dx,&dy);
        assert(nearest>=0||!nearFresh);
        if(nearest>=0){
            const LLFrond *p=s.materials.pieces+nearest;
            int localLoose=!mat_degree(p)&&inside(d,p->x,p->y);
            int localFresh=localLoose&&!p->grabTick;
            v->pickups++;v->loosePicks+=localLoose;v->virginPicks+=localFresh;
            v->competitor+=nearFresh&&!localFresh;
            expected=nearest+1;
        }
    }
}
static void on_grab(Mote *a,int piece){
    for(int k=0;k<SITE_COUNT;k++){
        const Site *d=sites+k;
        if(!active_site(k)||!inside(d,a->x,a->y))continue;
        assert(piece==expected&&!carrying[piece-1].tick);
        expected=0;
        const LLFrond *p=s.materials.pieces+piece-1;
        int local=inside(d,p->x,p->y),loose=local&&!mat_degree(p);
        carrying[piece-1]=(Pickup){k,s.tick,a->id,p->born,local,loose,loose&&!p->grabTick};
    }
}
static void close_pickup(int i,const LLRelease *r){
    Pickup *p=carrying+i;
    if(!p->tick)return;
    const Site *d=sites+p->site;
    if(r)assert(r->heldSince==p->tick&&r->mover==p->user&&r->reed.born==p->born);
    else assert(s.materials.pieces[i].owner==p->user);
    fprintf(pickups,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u\n",
        seed,d->number,d->epoch,p->tick,p->user,i+1,p->born,p->local,p->loose,p->fresh,
        r?s.tick:0,r?inside(d,r->end.x,r->end.y):0,r?r->newRevision>r->oldRevision:0,
        r?r->joins:0,r?r->flags:0u);
    p->tick=0;
}
static void shade_at(Mote *a,float cost,float high,int best){
    const LLFrond *p=best<0?NULL:s.materials.pieces+best;
    const LLRenewalShade *g=a->assist>0?eventsNow.shade+eventsNow.shades-1:NULL;
    if(g){
        assert(p&&g->user==a->id&&g->increment==a->assist&&g->reed.slot==best+1);
        if(g->qualified&&g->guest&&p->grabTick<=p->placed)for(int k=0;k<SITE_COUNT;k++){
            const Site *d=sites+k;
            if(!active_site(k)||!inside(d,p->x,p->y)||!inside(d,a->x,a->y))continue;
            fprintf(visits,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g\n",seed,d->number,s.epoch,s.tick,
                best+1,p->born,p->revision,p->placed,p->maker,a->id,g->accumulated);
        }
    }
    if(watching(a)){
        subject.seen=1;subject.birth=a->birth;subject.held=a->holding;
        subject.born=a->holding?s.materials.pieces[a->holding-1].born:0;
        subject.winner=best+1;subject.maker=p?p->maker:0;subject.qualified=g?g->qualified:0;
        subject.x=a->x;subject.y=a->y;subject.cover=high;
        subject.raw=cost-cost*(1-high);subject.increment=a->assist;
    }
}
static void completed(void){
    if(!firstPool)return;
    assert(!expected);
    for(int j=0;j<eventsNow.releases;j++){
        const LLRelease *r=eventsNow.release+j;
        close_pickup(r->reed.slot-1,r);
    }
    if(seed==71014&&s.tick>=22017&&s.tick<=22270){
        int i=0;
        while(i<s.n&&!watching(s.life+i))i++;
        assert(subject.seen&&i<s.n);
        const Mote *a=s.life+i;
        fprintf(journey,"%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g\n",
            seed,s.epoch,s.tick,subject.birth,subject.x0,subject.y0,subject.x,subject.y,a->x,a->y,
            subject.held,subject.born,subject.winner,subject.maker,subject.qualified,
            subject.cover,subject.raw,subject.increment);
        subject.seen=0;
    }
    for(int k=0;k<SITE_COUNT;k++)if(active_site(k)){
        const Site *d=sites+k;
        int t=s.tick;
        int named=seed==71014?(t==22017||t==22151||t==22198||t==22270):
            (t==11994||t==11995||t==12508||t==12686||t==12687||t==13216);
        int fine=!firstInEra[k]||named||t==d->enrol||t==END_TICK;
        if(!firstInEra[k])firstInEra[k]=t;
        if(fine||!(t%160))save_frame(k,SNAP,fine,NULL);
        for(int j=0;j<eventsNow.releases;j++){
            const LLRelease *r=eventsNow.release+j;
            if(r->newRevision>r->oldRevision&&inside(d,r->end.x,r->end.y))
                save_frame(k,ADDITION,0,r);
        }
    }
}
static void run(int key){
    seed=key;firstPool=0;
    memset(retired,0,sizeof retired);
    ll_init_wild(&world,seed);
    for(int t=1;t<=END_TICK;t++){
        assert(ll_renewal_step(&world,&eventsNow)&&eventsNow.scope.complete&&eventsNow.scope.tick==t);
        if(!(t%160))assert(ll_valid(&world));
        completed();
    }
    assert(firstPool&&ll_valid(&world)&&!ll_social_hash(&world));
    for(int i=0;i<MAT_MAX;i++)close_pickup(i,NULL);
    assert(ll_hash(&world)==(seed==71014?349002343u:3840665893u));
    assert(ll_tide_hash(&world)==(seed==71014?1802752402u:3980185867u));
    fprintf(seas,"%d,%d,%d,%d,%u,%u,%u,%u,%d,%d\n",seed,firstPool,s.epoch,s.tick,
        ll_hash(&world),ll_tide_hash(&world),ll_social_hash(&world),s.rng,s.materials.grips,s.materials.placements);
    FILE *file=open_file(seed==71014?"71014.bin":"71012.bin","wb");
    assert(fwrite(&world,sizeof world,1,file)==1);finish(file);
    printf("Captured %d through %d, hashes %u %u\n",seed,s.tick,ll_hash(&world),ll_tide_hash(&world));
}
int main(void){
    frames=open_file("Frames.bin","wb");
    pickups=table("Pickups.csv","seed,site,epoch,start,user,piece,born,local,loose,ungathered,release,inside,placed,joins,flags");
    journey=table("Journey.csv","seed,epoch,tick,birth,x0,y0,costX,costY,x1,y1,held,heldBorn,winner,maker,qualified,discount,raw,increment");
    visits=table("Guests.csv","seed,site,epoch,tick,piece,born,revision,placed,maker,user,credit");
    replacements=table("Returns.csv","seed,epoch,tick,piece,oldBorn,oldRevision,oldX,oldY,newX,newY");
    seas=table("Seas.csv","seed,firstPool,epoch,tick,world,tide,social,rng,grips,placements");
    opportunities=table("Access.csv","seed,site,epoch,enrolled,free,loose,ungathered,reachLoose,reachUngathered,lowGripInReach,positive,absent,distant,reachable,competitor,pickups,loosePicks,ungatheredPicks,returnExposed,gained,lost");
    run(71014);run(71012);
    for(int k=0;k<SITE_COUNT;k++)for(int j=0;j<2;j++){
        const Site *d=sites+k;
        const Access *v=&accessRows[k][j];
        fprintf(opportunities,"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            d->seed,d->number,d->epoch,j,v->free,v->loose,v->virgin,v->reachLoose,v->reachVirgin,
            v->noPressure,v->positive,v->absent,v->distant,v->reachable,v->competitor,
            v->pickups,v->loosePicks,v->virginPicks,v->changedStock,v->gained,v->lost);
    }
    finish(frames);finish(journey);finish(visits);finish(replacements);finish(seas);finish(opportunities);finish(pickups);
    return 0;
}
