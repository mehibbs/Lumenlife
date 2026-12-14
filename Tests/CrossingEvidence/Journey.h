// Include after the core for the native heading functions only. Read
// frozen footing records and the traveller's departure terrain.
#pragma once
#include "Banks.h"
#include "../../Source/ThirdParty/Lumen/LumeFooting.h"
enum { TRIP_LIMIT=96, TRIP_SAMPLE=32 };
enum TripEnd { TRIP_OPEN, TRIP_RETURN, TRIP_PASS, TRIP_DEATH, TRIP_LIMITED,
    TRIP_CUTOFF, TRIP_MISSING, TRIP_UNANCHORED };
enum TripIssue { TRIP_TIDE=1, TRIP_LOAD=2, TRIP_SHADE=4, TRIP_LOST=8, TRIP_TERRAIN=16 };
typedef struct { int epoch,id,born,revision,grab,placed,reason; } Departure;
typedef struct { int slot,born,revision,grab,joined,maker,placed; } Segment;
typedef struct { Segment one,two; int guest; } Connection;
typedef struct { int tick,bank,level; float x,y; } BankAnchor;
typedef struct {
    LLShoreScope scope;
    BankAnchor start;
    int id,birth,last,exitBank,end,flags,turned;
    LLShoreReed load;
    int wet,wetRelief,bearing,steps,choices,span,guest;
    float radius,x,y,energy0,energy1;
    double peak,distance,slip,cost,shade,wear;
    Connection candidate[LL_FOOTING_FEET];
} Journey;
typedef struct { double x,y; } PointXY;
static PointXY tip(const LLFootingBearing *b,int side){
    return (PointXY){b->pose.x+side*b->half*cs(b->pose.angle),b->pose.y+side*b->half*sn(b->pose.angle)};
}
static double separation2(PointXY p,PointXY q){
    double x=p.x-q.x,y=p.y-q.y;
    return x*x+y*y;
}
static double nearest2(PointXY a,PointXY b,PointXY p){
    double t=((b.x-a.x)*(p.x-a.x)+(b.y-a.y)*(p.y-a.y))/separation2(a,b);
    if(t<=0)return separation2(a,p);
    if(t>=1)return separation2(b,p);
    return separation2((PointXY){a.x+t*(b.x-a.x),a.y+t*(b.y-a.y)},p);
}
static double side_of(PointXY a,PointXY b,PointXY p){
    return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
}
static int touching(const LLFootingBearing *p,const LLFootingBearing *q){
    PointXY a=tip(p,-1),b=tip(p,1),c=tip(q,-1),d=tip(q,1);
    if(side_of(a,b,c)*side_of(a,b,d)<0&&side_of(c,d,a)*side_of(c,d,b)<0)return 1;
    double r=(p->width+q->width)*.5;
    return nearest2(a,b,c)<=r*r||nearest2(a,b,d)<=r*r||nearest2(c,d,a)<=r*r||nearest2(c,d,b)<=r*r;
}
static int linked(const LLFootingBearing *b,int other){
    return b->links[0]==other||b->links[1]==other||b->links[2]==other;
}
static Segment segment(const LLFootingBearing *b){
    return (Segment){b->reed.slot,b->reed.born,b->revision,b->grabTick,b->joined,b->maker,b->placed};
}
static int known_worker(const LLFootingBearing *b,const Departure *d,const Journey *j){
    return b->maker&&b->maker!=j->id&&b->revision&&b->placed>0&&b->placed<j->scope.tick&&
        d->epoch==j->scope.epoch&&d->id==b->maker&&d->born==b->reed.born&&d->revision==b->revision&&
        d->grab==b->grabTick&&d->placed==b->placed&&
        (d->reason==LL_SHORE_RELEASE_GRIP||d->reason==LL_SHORE_RELEASE_STRAIN);
}
static int tip_bank(const BankMap *map,const LLFootingBearing *b,int side){
    PointXY p=tip(b,side);
    return bank_at(map,(float)p.x,(float)p.y);
}
static int spans_banks(const BankMap *map,const LLFootingBearing *p,const LLFootingBearing *q,int start,int end){
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2){
        int a=tip_bank(map,p,i),b=tip_bank(map,q,j);
        if(a<=0||b<=0||a==b)continue;
        if((a==start&&(!end||b==end))||(b==start&&(!end||a==end)))return 1;
    }
    return 0;
}
static int survives(const Connection *c,const LLFootingTick *tick){
    int i=c->one.slot,j=c->two.slot;
    if(i<1||j<=i||j>tick->pieces)return 0;
    const LLFootingBearing *p=tick->bearing+i-1,*q=tick->bearing+j-1;
    Segment a=segment(p),b=segment(q);
    return !memcmp(&a,&c->one,sizeof a)&&!memcmp(&b,&c->two,sizeof b)&&!p->owner&&!q->owner&&
        p->joined&&q->joined&&p->wet>0&&q->wet>0&&p->wear0<1&&q->wear0<1&&
        linked(p,j)&&linked(q,i)&&touching(p,q);
}
static int bears_on(const LLFootingActor *a,const Connection *c,const LLFootingTick *tick){
    for(int k=0;k<LL_FOOTING_FEET;k++){
        const LLFootingFoot *f=a->foot+k;
        if(!(f->load>0&&f->support>0)||k/2+1==a->heldPair)continue;
        int i=c->one.slot,j=c->two.slot;
        if(!((f->piece==i&&f->peer==j)||(f->piece==j&&f->peer==i)))continue;
        const LLFootingBearing *b=tick->bearing+f->piece-1;
        if(b->peer!=f->peer||!(b->demand>0&&b->strength>0))continue;
        double r=.5*b->width;
        if(nearest2(tip(b,-1),tip(b,1),(PointXY){f->x,f->y})<=r*r)return 1;
    }
    return 0;
}
static void candidates(Journey *v,const BankMap *map,const LLFootingTick *tick,const LLFootingActor *a,
                       const Departure *release){
    if(!v->start.bank)return;
    for(int k=0;k<LL_FOOTING_FEET;k++){
        int i=a->foot[k].piece,j=a->foot[k].peer;
        if(!i||!j)continue;
        if(i>j){int tmp=i;i=j;j=tmp;}
        assert(i>0&&j<=tick->pieces&&i!=j);
        const LLFootingBearing *p=tick->bearing+i-1,*q=tick->bearing+j-1;
        assert(p->reed.slot==i&&q->reed.slot==j);
        Connection c={segment(p),segment(q),0};
        if(!survives(&c,tick)||!spans_banks(map,p,q,v->start.bank,0))continue;
        c.guest=known_worker(p,release+i-1,v)&&known_worker(q,release+j-1,v);
        int pos=0;
        while(pos<v->choices){
            const Connection *old=v->candidate+pos;
            if(i<old->one.slot||(i==old->one.slot&&j<=old->two.slot))break;
            pos++;
        }
        if(pos<v->choices&&v->candidate[pos].one.slot==i&&v->candidate[pos].two.slot==j)continue;
        for(int z=v->choices;z>pos;z--)v->candidate[z]=v->candidate[z-1];
        v->candidate[pos]=c;v->choices++;
    }
}
static void begin_trip(Journey *v,const LLFootingTick *tick,const LLFootingActor *a,BankAnchor start){
    *v=(Journey){0};
    v->scope=tick->scope;
    v->id=a->id;v->birth=a->birth;v->radius=a->radius;v->load=a->held;
    v->start=start;v->last=tick->scope.tick-1;v->energy0=a->energy0;
    if(start.bank<=0||start.tick>=tick->scope.tick||tick->scope.tick-start.tick>TRIP_LIMIT)v->start.bank=0;
}
static int trip_step(Journey *v,const BankMap *map,const LLFootingTick *tick,const LLFootingActor *a,
                     const Departure *release,int finalTick){
    assert(!v->end);
    const LLShoreScope *scope=&tick->scope;
    if(!a||!scope->complete||scope->tick!=v->last+1||scope->epoch!=v->scope.epoch||
       scope->seed!=v->scope.seed||scope->rules!=v->scope.rules||a->id!=v->id||a->birth!=v->birth)
        return v->end=TRIP_MISSING;
    assert(scope->version==LL_FOOTING_ABI&&v->start.level==map->level);
    if(tick->level!=map->level)v->flags|=TRIP_TIDE;
    if(a->held.slot!=v->load.slot||a->held.born!=v->load.born)v->flags|=TRIP_LOAD;
    int bank=bank_at(map,a->x0,a->y0);
    if(bank<0)v->flags|=TRIP_TERRAIN;
    int wet=bank==0,firm=bank>0&&a->dry>=.74f;
    int relieved=a->contact>0&&a->relief>0&&a->speed>a->baseSpeed;
    v->last=scope->tick;
    if(v->start.bank){
        double d=hypot(a->x0-v->start.x,a->y0-v->start.y);
        if(d>v->peak)v->peak=d;
        if(v->peak-d>=v->radius&&!v->turned)v->turned=scope->tick;
    }
    if(scope->tick==v->scope.tick){
        assert(wet||bank<0);
        if(relieved)candidates(v,map,tick,a,release);
    }
    int kept=0,lost=0;
    for(int k=0;k<v->choices;k++){
        Connection c=v->candidate[k];
        if(!survives(&c,tick)){lost=1;continue;}
        const LLFootingBearing *p=tick->bearing+c.one.slot-1,*q=tick->bearing+c.two.slot-1;
        if(!spans_banks(map,p,q,v->start.bank,firm?bank:0))continue;
        if(wet&&(!relieved||!bears_on(a,&c,tick)))continue;
        v->candidate[kept++]=c;
    }
    if(lost&&!kept)v->flags|=TRIP_LOST;
    v->choices=kept;
    // Arrival is already established at movement input. Never include
    // the time, energy or assistance of a step taken after arrival.
    if(firm){
        v->exitBank=bank;
        if(!v->start.bank)return v->end=TRIP_UNANCHORED;
        if(v->start.bank==bank)return v->end=TRIP_RETURN;
        v->span=v->choices>0&&v->wet>0&&v->wetRelief==v->wet&&!(v->flags&(TRIP_TIDE|TRIP_TERRAIN));
        v->guest=v->span&&v->candidate[0].guest;
        return v->end=TRIP_PASS;
    }
    if(!a->shadeKnown)v->flags|=TRIP_SHADE;
    else v->shade+=a->shade;
    v->steps++;v->wet+=wet;v->wetRelief+=wet&&relieved;
    v->bearing+=a->contact>0;
    if(a->contact>0)v->slip+=a->slip;
    v->distance+=hypot(a->x1-a->x0,a->y1-a->y0);
    v->wear+=a->wear;v->cost+=a->cost;v->energy1=a->energy1;v->x=a->x1;v->y=a->y1;
    if(a->died)v->end=TRIP_DEATH;
    else if(v->steps==TRIP_LIMIT)v->end=TRIP_LIMITED;
    else if(finalTick)v->end=TRIP_CUTOFF;
    return v->end;
}
static int guest_benefit(const Journey *on,const Journey *off,int matched){
    return matched&&on->end==TRIP_PASS&&off->end==TRIP_PASS&&on->exitBank==off->exitBank&&
        on->guest&&!on->flags&&!off->flags&&on->steps<off->steps&&on->cost<=off->cost&&
        on->id==off->id&&on->birth==off->birth&&on->start.bank==off->start.bank&&
        on->scope.seed==off->scope.seed&&on->scope.rules==off->scope.rules&&
        on->scope.epoch==off->scope.epoch&&on->scope.tick==off->scope.tick;
}
