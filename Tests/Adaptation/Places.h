// Passive negative control. Query only positions and transfers already seen.
enum { FOLLOW=30*HZ };
typedef struct {float x,y;} Point;
typedef struct {
    int epoch,tick,id,peer,last,away,visit,control,death;
    Point site,unused;
    float distance;
} Watch;
static Point used[16384];
static int usedCount,usedEpoch,siteCount;
static Watch watches[LIMIT];
static void remember_site(LLBeat e){
    if(usedEpoch!=s.epoch){usedEpoch=s.epoch;usedCount=0;}
    assert(usedCount<sizeof used/sizeof *used);
    used[usedCount++]=(Point){e.x,e.y};
}
static int vacant(Point p,const Mote *self){
    for(int i=0;i<s.n;i++){
        const Mote *a=s.life+i;
        if(a!=self&&d2(p.x,p.y,a->x,a->y)<=sq(40))return 0;
    }
    return 1;
}
static void offer_site(const Mote *a,const Mote *peer,const Pair *p){
    Watch *w=watches+a->id;
    if(w->tick||s.tick>STOP-FOLLOW)return;
    float dx=p->x-a->x,dy=p->y-a->y,d=sq(dx)+sq(dy);
    if(d<=sq(300))return;
    // Reflect the old site across the current heading. Require the same
    // shore class and similar elevation at equal range, with no prior
    // exchange in the comparison disk in this era.
    float x=cs(a->angle),y=sn(a->angle),proj=2*(dx*x+dy*y)/(x*x+y*y);
    Point other={a->x+x*proj-dx,a->y+y*proj-dy},site={p->x,p->y};
    if(other.x<22||other.x>W-22||other.y<22||other.y>H-22||
        d2(p->x,p->y,other.x,other.y)<=sq(80)||
        land(p->x,p->y)!=land(other.x,other.y)||
        fabsf(elevation(p->x,p->y)-elevation(other.x,other.y))>12||
        !vacant(other,NULL)||!vacant(site,NULL))return;
    for(int i=0;i<usedCount;i++)
        if(d2(used[i].x,used[i].y,other.x,other.y)<=sq(40))return;
    assert(fabsf(root(d)-root(d2(a->x,a->y,other.x,other.y)))<.01f);
    *w=(Watch){s.epoch,s.tick,a->id,peer->id,p->last,p->away,0,0,0,site,other,root(d)};
    siteCount++;
}
static void follow_sites(void){
    for(int id=1;id<=s.serial;id++){
        Watch *w=watches+id;
        if(!w->tick||w->death||s.tick>w->tick+FOLLOW)continue;
        Mote *a=living(id),*peer=living(w->peer);
        if(!a){w->death=s.tick;continue;}
        assert(s.epoch==w->epoch);
        if(peer&&d2(a->x,a->y,peer->x,peer->y)<=sq(300))continue;
        if(!w->visit&&d2(a->x,a->y,w->site.x,w->site.y)<=sq(40)&&vacant(w->site,a))
            w->visit=s.tick;
        if(!w->control&&d2(a->x,a->y,w->unused.x,w->unused.y)<=sq(40)&&vacant(w->unused,a))
            w->control=s.tick;
    }
}
static void write_sites(uint seed){
    FILE *f=open_csv(seed,"Places","seed,epoch,tick,id,peer,last,away,distance,x,y,otherX,otherY,visit,control,death");
    for(int id=1;id<=s.serial;id++){
        Watch *w=watches+id;
        if(w->tick)fprintf(f,"%u,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d\n",
            seed,w->epoch,w->tick,id,w->peer,w->last,w->away,w->distance,w->site.x,w->site.y,
            w->unused.x,w->unused.y,w->visit,w->control,w->death);
    }
    assert(!fclose(f));
}
