// Constructed, fixed-motor courses. Only the observer knows about banks.
enum Course { ACROSS, EAST_START, DISCONNECTED, REJOINED, TURN_BACK, ALONG_BANK,
              BEND, BREAK_LINK, OPEN_WATER, AQUATIC };
enum Support { NATIVE, DISABLED, MATCHED, PAY_WEAR };
enum { COURSE_LIMIT=128 };
typedef struct { int slot,born,revision,joined; } Member;
typedef struct {
    int start,entry,end,ticks,wet,supported,contacts;
    Member joint[2];
    float energy,effort,slip,wear,passive,yAtSection;
    float shade[COURSE_LIMIT][4][8];
} Trip;

// On the straight channel a dry line to just one map edge identifies a
// bank. Height is linear between grid columns at fixed y. No reed lookup.
static int bank(float x,float y){
    if(!land(x,y))return 0;
    int west=1,east=1;
    for(int i=0;i<GW;i++)if(!land(i*10.f,y)){
        if(i*10.f<x)west=0;
        if(i*10.f>x)east=0;
    }
    return east-west;
}
static int grounded(Mote *a){
    return dryArea(a)>=.74f?bank(a->x,a->y):0;
}

// Test just a single physical joint. Require opposite tips, a known guest
// and the same two instances throughout the wet part of this journey.
static int spans(Trip *t,int id,const ShoreFooting *r,const ShoreBearing *loads){
    if(!r->relief)return 0;
    for(int k=0;k<SHORE_FEET;k++)if(r->piece[k]){
        int one=r->piece[k],two=loads[one-1].peer;
        if(!two)continue;
        int west=0,east=0;
        if(one>two){int tmp=one;one=two;two=tmp;}
        Member key[2];
        for(int j=0;j<2;j++){
            int slot=j?two:one;
            const LLFrond *p=s.materials.pieces+slot-1;
            if(!p->maker||p->maker==id||!p->revision||!p->joined)return 0;
            key[j]=(Member){slot,p->born,p->revision,p->joined};
            for(int side=-1;side<=1;side+=2){
                int b=bank(p->x+side*p->half*cs(p->angle),p->y+side*p->half*sn(p->angle));
                west|=b<0;east|=b>0;
            }
        }
        if(!west||!east)continue;
        if(!t->joint[0].slot)memcpy(t->joint,key,sizeof key);
        if(!memcmp(t->joint,key,sizeof key))return 1;
    }
    return 0;
}

static int crossed(const Trip *t){return t->start&&t->entry&&t->end==-t->start;}
static int supported(const Trip *t){return crossed(t)&&t->wet&&t->supported==t->wet;}

// Two parallel rows, 11 units apart. Swapping the reciprocal links
// preserves every input to mat_shade. The new transverse joints have one
// unit of slack, within mat_bind tolerance but outside physical contact.
static void channel(enum Course course){
    int waterline=coast();
    for(int j=0;j<GH;j++)for(int i=0;i<GW;i++)
        topo[j*GW+i]=(byte)(waterline+((course==OPEN_WATER||course==AQUATIC)?-40:abs(i-90)<=2?-1:5));
    LLMaterials *m=&s.materials;
    if(course==REJOINED){
        // Break and restore the first pair before the second row arrives.
        // Its movement sample starts on the same tick as the intact course.
        s.tick-=2;
        join_pair(878,609);
        s.tick++;mat_unlink(0,1);
        s.tick++;bind_reed(0);
        assert(m->links==1&&m->repairs==1);
    }
    int first=m->count;
    for(int i=first;i<4;i++)reed(878+44*(i%2),609+11*(i/2));
    for(int i=first;i<4;i++){
        int other=i^(course==DISCONNECTED?2:1);
        LLFrond *p=m->pieces+i;
        assert(mat_touch(p,m->pieces+other,12));
        p->links[0]=other+1;p->joined=5000;
    }
    m->joins+=(4-first)/2;m->links+=(4-first)/2;
    assert(materials_valid());
}

// Constrained copy of the movement arithmetic for these subjects only.
// No decisions, walls, influence zones, social updates or other actors.
// The disabled route must reproduce native move() byte for byte.
static void crossing_step(Mote *a,enum Support mode,Trip *t,int wet){
    float x=a->x,y=a->y,dry=dryArea(a),pace=.93f+.67f*a->motor[1];
    int on=a->walking?dry>.36f:dry>=.74f;
    a->angle=diff(a->angle+.085f*a->motor[0]);
    float foot=a->gene[5],swift=a->gene[0],bulk=a->gene[2];
    float speed=(28+38*swift)*(1.08f-.19f*bulk)*pace;
    speed*=tide_swim(a,pace);
    speed=locomotion(a,speed,on,dry);
    speed*=materials_drag(a);

    ShoreFootprint f=footprint(a);
    ShoreBearing loads[MAT_MAX];
    ShoreFooting r=sample(&f,mode!=DISABLED,loads);
    speed=shore_footing_speed(speed,dry,shoreBlend(),&r);
    if(wet)t->supported+=spans(t,a->id,&r,loads);
    t->contacts+=r.contact>0;t->slip+=r.slip;

    a->vx+=.31f*(cs(a->angle)*speed-a->vx);a->vy+=.31f*(sn(a->angle)*speed-a->vy);
    a->x=x+a->vx/HZ;a->y=y+a->vy/HZ;
    travel(a,x,y);
    float cost=(.243f+.225f*swift*swift*pace*pace+.13f*bulk+(on?.094f*(1-foot):.064f*foot))/HZ;
    cost+=tide_cost(a);
    cost*=1-.24f*a->stance;
    cost=materials_cost(a,cost);
    a->energy-=cost;a->reward-=cost;
    // Keep shade identical in matched comparisons. Test actual cumulative
    // wear separately, paying after ordinary shade and before mat_finish.
    for(int i=0;i<s.materials.count;i++){
        LLFrond *p=s.materials.pieces+i;
        t->wear+=loads[i].wear;
        if(mode==PAY_WEAR)p->wear=mat_unit(p->wear+loads[i].wear);
    }
}

static Trip journey(enum Course course,int loaded,enum Support mode){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    channel(course);
    int water=course==OPEN_WATER||course==AQUATIC;
    if(course==AQUATIC)a->gene[5]=.05f;
    a->x=course==EAST_START?945:course==ALONG_BANK?865:855;
    a->angle=course==EAST_START?PI:course==ALONG_BANK?PI*.5f:0;
    a->walking=land(a->x,a->y);a->stance=(float)a->walking;
    if(loaded)carry(a,1);
    uint rng=s.rng;
    Trip t={0};
    t.start=grounded(a);
    assert(t.start==(water?0:course==EAST_START?1:-1));
    LLShoreTick charge;
    int limitTicks=water?32:course==ALONG_BANK?48:COURSE_LIMIT;
    for(int i=0;i<limitTicks;i++){
        s.tick++;night=darkness();
        LLFrond *p=s.materials.pieces;
        float prior=p[0].wear+p[1].wear+p[2].wear+p[3].wear;
        materials_begin();
        t.passive+=p[0].wear+p[1].wear+p[2].wear+p[3].wear-prior;
        // Same turn schedule whether or not a link is lost.
        if(course==BREAK_LINK&&i==32){
            assert(t.entry&&!t.end);
            mat_unlink(0,1);
            assert(mat_shade(mat_separation(a->x,a->y,p),p->width,p->wet,mat_degree(p),p->wear)>0);
        }
        if(course==BEND||course==BREAK_LINK)
            a->motor[0]=i>=33&&i<36?.7f:i>=40&&i<43?-.7f:0;
        if(course==TURN_BACK)a->motor[0]=i>=30&&i<67?1.f:0;
        for(int j=0;j<4;j++){
            assert(!p[j].owner);
            float inputs[]={p[j].x,p[j].y,p[j].angle,p[j].half,p[j].width,p[j].wet,p[j].wear,(float)mat_degree(p+j)};
            memcpy(t.shade[i][j],inputs,sizeof inputs);
        }
        float x=a->x,y=a->y;
        int wet=!land(x,y);
        if(wet&&t.start&&!t.entry)t.entry=i+1;
        t.wet+=wet;
        charge.efforts=0;shoreRecord=&charge;
        if(mode==NATIVE)move(a);
        else crossing_step(a,mode,&t,wet);
        shoreRecord=NULL;
        assert(charge.efforts==1&&charge.effort[0].id==a->id);
        t.effort+=charge.effort[0].grip+charge.effort[0].carry;
        mat_finish();
        assert(materials_valid()&&!!a->holding==loaded);
        // Interpolate a measurement at a common transect, never a position.
        if(x<920&&a->x>=920)t.yAtSection=y+(a->y-y)*((920-x)/(a->x-x));
        t.ticks=i+1;
        if(t.entry&&(t.end=grounded(a)))break;
    }
    assert(s.rng==rng);
    t.energy=50-a->energy;
    return t;
}

static void same_shade(const Trip *a,const Trip *b){
    int steps=a->ticks<b->ticks?a->ticks:b->ticks;
    assert(!memcmp(a->shade,b->shade,steps*sizeof a->shade[0]));
}

static void passage(int loaded){
    Trip native=journey(ACROSS,loaded,NATIVE);
    copy=sea;
    Trip off=journey(ACROSS,loaded,DISABLED);
    assert(!memcmp(&copy,&sea,sizeof sea)&&off.ticks==native.ticks);
    Trip gap=journey(DISCONNECTED,loaded,MATCHED);
    assert(!memcmp(&copy.state.life[0],s.life,sizeof(Mote)));
    Trip on=journey(ACROSS,loaded,MATCHED);
    same_shade(&off,&on);same_shade(&off,&gap);
    assert(crossed(&off)&&!supported(&off)&&off.contacts&&!off.wear);
    assert(crossed(&gap)&&!supported(&gap)&&!gap.contacts&&!gap.wear);
    assert(supported(&on)&&on.wear>0&&on.slip>0);
    assert(on.ticks<off.ticks&&on.energy<off.energy);
    assert(loaded?(on.effort>0&&on.effort<off.effort):(!off.effort&&!on.effort));
    Trip restored=journey(REJOINED,loaded,MATCHED);
    same_shade(&on,&restored);
    assert(supported(&restored)&&on.ticks==restored.ticks&&on.energy==restored.energy);
    Trip paid=journey(ACROSS,loaded,PAY_WEAR);
    LLFrond *p=s.materials.pieces;
    assert(supported(&paid)&&paid.wear>0&&paid.passive>0);
    assert(fabsf(p[0].wear+p[1].wear+p[2].wear+p[3].wear-paid.passive-paid.wear)<1.e-7f);
    assert(paid.slip>on.slip);
    printf("PASS %s off/on %d/%d ticks, energy %.6f/%.6f, grip+carry %.6f/%.6f, wet support %d/%d, mean slip %.6f, paid wear %.8f\n",
           loaded?"carrying":"free",off.ticks,on.ticks,off.energy,on.energy,off.effort,on.effort,
           on.supported,on.wet,on.slip/on.contacts,paid.wear);
}

static void directions(void){
    Trip east=journey(EAST_START,0,MATCHED);
    assert(supported(&east)&&east.start==1&&east.end==-1);
    Trip back=journey(TURN_BACK,0,MATCHED);
    assert(back.entry&&back.supported>0&&back.end==back.start&&!crossed(&back));
    Trip along=journey(ALONG_BANK,0,MATCHED);
    assert(!along.entry&&!crossed(&along)&&s.materials.saved>0);
    printf("PASS reverse crossing, retreat after %d wet samples, bank-only shade saving %.6f\n",
           back.wet,s.materials.saved);
}

static void interruption(void){
    Trip intact=journey(BEND,0,MATCHED);
    Trip broken=journey(BREAK_LINK,0,MATCHED);
    Trip off=journey(BEND,0,DISABLED);
    Trip brokenOff=journey(BREAK_LINK,0,DISABLED);
    same_shade(&intact,&off);same_shade(&broken,&brokenOff);
    assert(supported(&intact)&&crossed(&broken)&&!supported(&broken));
    assert(broken.supported>0&&broken.supported<broken.wet);
    assert(broken.yAtSection&&intact.yAtSection&&fabsf(broken.yAtSection-intact.yAtSection)>.001f);
    // Native unlink changes shade strength. In the disabled comparison
    // it must leave the actual track alone, even though the debit changes.
    assert(off.yAtSection==brokenOff.yAtSection&&off.ticks==brokenOff.ticks&&off.energy!=brokenOff.energy);
    printf("PASS link broken during travel, intact/broken y at x=920 %.5f/%.5f, disabled %.5f/%.5f, supported %d/%d wet samples\n",
           intact.yAtSection,broken.yAtSection,off.yAtSection,brokenOff.yAtSection,broken.supported,broken.wet);
}

static void recovery(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    join_pair(878,609);
    LLFrond *p=s.materials.pieces;
    p->wear=.4f;
    ShoreFootprint f=footprint(a);
    ShoreBearing loads[MAT_MAX];
    ShoreFooting before=sample(&f,1,loads);
    mat_unlink(0,1);
    assert(!sample(&f,1,loads).contact&&!loads[0].wear&&!loads[1].wear);
    s.tick++;
    bind_reed(0);
    ShoreFooting restored=sample(&f,1,loads);
    assert(s.materials.repairs==1&&restored.relief>before.relief&&before.relief>0);
    p->wear=nextafterf(1.f,0.f);
    assert(sample(&f,1,loads).contact>0&&loads[0].wear==1-p->wear);
    p->wear+=loads[0].wear;p[1].wear+=loads[1].wear;
    mat_finish();
    assert(!s.materials.links&&s.materials.breaks==2&&materials_valid());
    assert(!sample(&f,1,loads).contact);
    puts("PASS native unlink, rebind, bounded last debit and failure through wear");
}

static void attribution(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    channel(ACROSS);
    ShoreFootprint f=footprint(a);
    ShoreBearing loads[MAT_MAX];
    ShoreFooting r=sample(&f,1,loads);
    Trip t={0};
    assert(spans(&t,a->id,&r,loads));
    LLFrond *p=s.materials.pieces;
    assert(!spans(&t,p->maker,&r,loads));
    p->maker=0;assert(!spans(&t,a->id,&r,loads));p->maker=2;
    p->born++;assert(!spans(&t,a->id,&r,loads));p->born--;
    p->revision++;assert(!spans(&t,a->id,&r,loads));p->revision--;
    p->joined++;assert(!spans(&t,a->id,&r,loads));p->joined--;
    // The same reeds above a wholly dry plain do not span distinct banks.
    memset(topo,coast()+5,sizeof topo);
    assert(!bank(855,600)&&!bank(945,600)&&!spans(&t,a->id,&r,loads));
    f=footprint(a);
    assert(!sample(&f,1,loads).contact);
    puts("PASS guest, unknown maker, replacement, revision, rejoin and dry ground controls");
}

static void swimming(enum Course course,int loaded){
    Trip native=journey(course,loaded,NATIVE);
    copy=sea;
    Trip live=journey(course,loaded,PAY_WEAR);
    assert(!memcmp(&copy,&sea,sizeof sea)&&live.energy==native.energy);
    // Both bodies must pass the joint and reach the common transect.
    assert(!live.entry&&!live.contacts&&!live.wear&&live.wet==32&&live.yAtSection>0);
    printf("PASS open-water %d-pair %s, native state identical over %d ticks, travel %.4f, energy spent %.6f\n",
           legs(s.life),loaded?"carrier":"swimmer",live.ticks,s.life[0].travel,live.energy);
}
