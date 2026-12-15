#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../LumenCore/LumenCore.c"
#include "../../LumenCore/Core/shore_footing.h"
#include "../../Source/Lumenlife/CrossingBanks.h"
#ifdef NDEBUG
#error Enable assertions for the crossing fixtures
#endif

static LLContext sea,copy;
static int near_value(float a,float b){return fabsf(a-b)<.00001f;}

// The seed only initialises native storage. All subjects, terrain,
// material, controls and movement samples below are constructed.
static Mote *setup(uint rules){
    assert(ll_init_rules(&sea,709,rules));
    s.tick=9600;s.firstLand=4000;s.n=1;
    assert(coast()==120&&shoreBlend()==1);
    memset(topo,coast(),sizeof topo);
    Mote *a=s.life;
    memset(a,0,sizeof *a);
    a->id=1;a->x=900;a->y=600;a->energy=50;a->ageLimit=20000;
    a->gene[0]=a->gene[2]=a->gene[5]=a->reach=a->power=.5f;
    a->think=20000;
    sea.shore.pair[0]=SHORE_FRONT_PAIR;
    memset(tide_body(a),0,sizeof(TideBody));
    return a;
}

static LLFrond *reed(float x,float y){
    LLMaterials *m=&s.materials;
    assert(m->count<MAT_MAX);
    LLFrond *p=m->pieces+m->count++;
    *p=(LLFrond){0};
    p->x=p->settledX=x;p->y=p->settledY=y;
    p->half=22;p->width=10;p->wet=1;p->born=4000;
    p->maker=2;p->placed=5000;p->revision=1;
    return p;
}

static void bind_reed(int index){
    Mote maker={.id=s.materials.pieces[index].maker};
    mat_bind(index,&maker);
}

static void join_pair(float x,float y){
    reed(x,y);reed(x+44,y);
    bind_reed(s.materials.count-2);
    assert(s.materials.links&&materials_valid());
}

static LLFrond *carry(Mote *a,int pair){
    sea.shore.pair[0]=(byte)pair;
    float x,y;
    mat_hand(a,&x,&y);
    LLFrond *p=reed(x,y);
    p->angle=PI*.5f;p->half=20;p->width=8;
    a->grip=.5f;
    mat_grab(a,s.materials.count,0);
    return p;
}

static ShoreFootprint footprint(Mote *a){
    ShoreLoadBody body;
    ShoreLoadPose pose;
    ShoreFootprint f;
    assert(mat_body(a,&body)&&mat_balance(a,&body,&pose));
    const LLFrond *held=a->holding?s.materials.pieces+a->holding-1:NULL;
    assert(shore_footprint(&body,&pose,held,dryArea(a),&f));
    return f;
}

static ShoreFooting sample(const ShoreFootprint *f,int enabled,ShoreBearing *loads){
    ShoreFooting r;
    assert(shore_footing(&s.materials,f,1,enabled,&r,loads));
    return r;
}

static void load_and_decay(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    join_pair(900,609);
    ShoreBearing loads[MAT_MAX],off[MAT_MAX];
    ShoreFootprint f=footprint(a);
    assert(dryArea(a)==.5f&&legs(a)==3);
    copy=sea;
    ShoreFooting freeStep=sample(&f,1,loads),disabled=sample(&f,0,off);
    assert(!memcmp(&sea,&copy,sizeof sea));
    // One side of the animal rests on a shaft. All three positive-side
    // feet share half the grounded weight. The other three miss.
    for(int i=0;i<SHORE_FEET;i++)assert(freeStep.piece[i]==(i<6&&i%2==0));
    float expected=sq(rBody(a));
    assert(near_value(freeStep.contact,.25f)&&near_value(freeStep.relief,.125f));
    assert(!freeStep.slip&&fabsf(loads[0].demand-expected)<.0001f);
    assert(fabsf(loads[0].wear-.000018f*expected/440)<1.e-10f&&!loads[1].wear);
    assert(!memcmp(disabled.piece,freeStep.piece,sizeof freeStep.piece));
    assert(disabled.contact==freeStep.contact&&off[0].demand==loads[0].demand);
    assert(!disabled.relief&&!off[0].wear&&shore_footing_speed(43,.5f,1,&disabled)==43);
    assert(near_value(shore_footing_speed(43,.5f,1,&freeStep),43+57*.125f));

    LLFrond *p=s.materials.pieces;
    p[1].wear=.5f;
    ShoreFooting worn=sample(&f,1,loads);
    assert(near_value(worn.relief,.5f*freeStep.relief)&&near_value(worn.slip,.5f));
    p[1].wear=1;assert(!sample(&f,1,loads).contact&&!loads[0].wear);
    p[1].wear=0;p[0].wet=.25f;
    assert(near_value(sample(&f,1,loads).relief,.25f*freeStep.relief));
    p[0].wet=0;assert(!sample(&f,1,loads).contact);
    p[0].wet=1;
    LLFrond *held=carry(a,SHORE_FRONT_PAIR);
    f=footprint(a);
    ShoreFooting loaded=sample(&f,1,loads);
    assert(!f.foot[0].support&&!f.foot[1].support&&!loaded.piece[0]);
    assert(near_value(loaded.relief,1.f/12)&&loaded.relief<freeStep.relief);
    assert(fabsf(loads[0].demand-(expected+.25f*held->half*held->width))<.0001f);
    assert(loads[0].wear>0&&!loads[2].wear);
    ShoreBodyPose grip;
    assert(shore_body_pose(a,1,&grip)&&materials_drag(a)==1/(1+.135f*grip.load));
    printf("PASS edge relief %.6f free, %.6f carrying, %.6f half-worn. Loaded weight on reed %.4f\n",
           freeStep.relief,loaded.relief,worn.relief,loads[0].demand);
}

static void imbalance(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    a->gene[5]=.1f;
    assert(legs(a)==2);
    join_pair(900,609);
    ShoreBearing loads[MAT_MAX];
    ShoreFootprint freeFeet=footprint(a);
    LLFrond *held=carry(a,1);
    ShoreFootprint f=footprint(a);
    ShoreFooting step=sample(&f,1,loads);
    assert(step.contact>0&&step.slip>0&&near_value(step.slip,f.slip));
    assert(near_value(step.relief,.5f*step.contact*(1-f.slip)));
    mat_release(a,held);
    ShoreFootprint released=footprint(a);
    assert(!memcmp(&released,&freeFeet,sizeof released));
    a->birth=s.tick;
    ShoreFootprint young=footprint(a);
    assert(young.weight<freeFeet.weight&&sample(&young,1,loads).contact>0);
    printf("PASS two-pair carrier slip %.6f, release restored both pairs, lighter juvenile\n",step.slip);
}

static void geometry(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    join_pair(900,609);
    ShoreFootprint f=footprint(a);
    ShoreBearing loads[MAT_MAX];
    LLFrond *p=s.materials.pieces;
    p[1].x+=11; // One unit of air inside the native link tolerance.
    assert(mat_touch(p,p+1,12)&&!mat_touch(p,p+1,10));
    assert(!sample(&f,1,loads).contact&&!loads[0].wear);
    p[1].x-=11;
    p[1].owner=2;assert(!sample(&f,1,loads).contact);
    p[1].owner=0;p[0].owner=2;assert(!sample(&f,1,loads).contact);
    p[0].owner=0;
    ShoreFooting r=sample(&f,1,loads);
    float wear=loads[0].wear;
    reed(900,609);
    bind_reed(2);
    ShoreFooting pile=sample(&f,1,loads);
    assert(!memcmp(&r,&pile,sizeof r)&&loads[0].wear==wear&&!loads[2].demand);
    // Isolate round cap and side boundaries with a single contact probe.
    f=(ShoreFootprint){.id=1,.weight=10,.support=.5f};
    f.foot[0]=(ShoreSole){873.01f,609,.5f};
    assert(sample(&f,1,loads).piece[0]==1);
    f.foot[0].x=872.99f;assert(!sample(&f,1,loads).contact);
    f.foot[0]=(ShoreSole){900,614,.5f};assert(sample(&f,1,loads).piece[0]==1);
    f.foot[0].y+=.01f;assert(!sample(&f,1,loads).contact);
    p[0].angle=p[1].angle=p[2].angle=PI*.5f;
    p[1].x=900;p[1].y=653;
    f.foot[0]=(ShoreSole){900,592,.5f};assert(sample(&f,1,loads).piece[0]==1);
    f.foot[0].x+=6;assert(!sample(&f,1,loads).contact);
    puts("PASS real gaps, held pieces, stacked tie, finite tips, sides and rotated shafts");
}

static void crowd(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    join_pair(900,609);
    ShoreFootprint f[MAX],reversed[MAX];
    ShoreFooting out[MAX],again[MAX];
    ShoreBearing loads[MAT_MAX],other[MAT_MAX];
    for(int i=1;i<MAX;i++){
        a->gene[2]=.25f+.5f*i/MAX;
        f[i]=footprint(a);f[i].id=i+1;
    }
    a->gene[2]=.5f;
    carry(a,1);
    f[0]=footprint(a);
    ShoreFooting alone=sample(f,1,loads);
    float single=loads[0].wear;
    for(int i=0;i<MAX;i++)reversed[MAX-1-i]=f[i];
    copy=sea;
    assert(shore_footing(&s.materials,f,MAX,1,out,loads));
    assert(shore_footing(&s.materials,reversed,MAX,1,again,other));
    assert(!memcmp(&copy,&sea,sizeof sea)&&!memcmp(loads,other,3*sizeof *loads));
    assert(loads[0].wear>single&&out[0].relief>0&&out[0].relief<alone.relief);
    double borne=0;
    for(int i=0;i<MAX;i++){
        assert(!memcmp(out+i,again+MAX-1-i,sizeof *out));
        assert(out[i].slip>0&&out[i].slip<1);
        borne+=f[i].weight/f[i].support*2*out[i].relief;
    }
    assert(fabs(borne-440)<.001); // Capacity cannot grow with the queue.
    printf("PASS %d simultaneous footprints including a carrier, reversed slots identical. Borne %.4f, wear %.8f\n",
           MAX,borne,loads[0].wear);
}

static void invalid_inputs(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    ShoreFootprint f[2]={footprint(a)};
    ShoreFooting out[2];
    ShoreBearing loads[MAT_MAX];
    LLMaterials *m=&s.materials;
    assert(shore_footing(m,NULL,0,1,NULL,NULL));
    assert(!sample(f,1,loads).contact);
    join_pair(900,609);
    f[1]=f[0];
    assert(!shore_footing(m,f,2,1,out,loads));
    assert(!shore_footing(m,f,MAX+1,1,out,loads));
    f[0].foot[0].x=NAN;assert(!shore_footing(m,f,1,1,out,loads));
    f[0]=f[1];m->pieces[0].wet=NAN;assert(!shore_footing(m,f,1,1,out,loads));
    m->pieces[0].wet=1;
    memset(m->pieces[0].links,0,sizeof m->pieces[0].links);
    assert(!shore_footing(m,f,1,1,out,loads));
    m->pieces[0].links[0]=MAT_MAX+1;assert(!shore_footing(m,f,1,1,out,loads));
    puts("PASS empty samples and rejection of duplicate users, non-finite positions, damage to links and capacity overflow");
}

static void stress101(void){
    Mote *a=setup(LL_RULE_WORKING_SHORE_V2);
    join_pair(900,609);
    sea.shore.bias[0]=.7f;
    carry(a,2);
    ShoreFootprint f=footprint(a);
    LLShoreBody shown;
    assert(ll_shore_body(&sea,a->id,&shown)&&shown.poseValid&&shown.grip.activePair==2);
    for(int i=0;i<legs(a);i++)for(int j=0;j<2;j++){
        ShoreSole foot=f.foot[2*i+j];
        if(i==1){assert(!foot.support);continue;}
        assert(foot.x==shown.pair[i].x[j]&&foot.y==shown.pair[i].y[j]);
        assert(foot.support==shown.pair[i].support[j]);
    }
    ShoreBearing loads[MAT_MAX];
    ShoreFooting step=sample(&f,1,loads);
    assert(step.relief>0&&!step.piece[2]&&!step.piece[3]);
    puts("PASS separate rule 101 stress, middle grip excluded, remaining feet match native projection");
}

#include "Passage.inc"

static void native_banks(void){
    static CrossingBanks banks;
    Mote *a=setup(LL_RULE_WORKING_SHORE_V1);
    channel(ACROSS);
    assert(crossing_banks(&banks,topo,sizeof topo,coast(),a->x,a->y));
    for(int i=0;i<161;i++){
        a->x=860+.5f*i;a->y=539.24f+.371f*i;
        a->gene[2]=.01f*(i%100);
        CrossingPoint point={s.tick,s.epoch,a->id,a->birth,a->x,a->y,rBody(a),a->angle};
        float dry,above;
        int key=crossing_ground(&banks,&point,&dry);
        assert(key==crossing_bank_at(&banks,a->x,a->y,&above));
        assert((key>0)==land(a->x,a->y)&&above==elevation(a->x,a->y)-coast());
        assert(dry==dryArea(a));
    }
    puts("PASS frozen map agrees with native elevation and dry area at 161 terrain samples");
}

int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    unsigned int saved=ll_fp_begin();
    load_and_decay();
    imbalance();
    geometry();
    crowd();
    invalid_inputs();
    native_banks();
    passage(0);
    passage(1);
    directions();
    interruption();
    recovery();
    attribution();
    swimming(OPEN_WATER,0);
    swimming(OPEN_WATER,1);
    swimming(AQUATIC,0);
    swimming(AQUATIC,1);
    stress101();
    printf("Transient bytes per footprint %zu, result %zu, per reed %zu\n",
           sizeof(ShoreFootprint),sizeof(ShoreFooting),sizeof(ShoreBearing));
    ll_fp_end(saved);
    return 0;
}
