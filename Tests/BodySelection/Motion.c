// Single-move probes. Each allocation starts with the very same policy,
// motor history, terrain, shaft and random state. No population outcomes.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "Pose.h"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext scene;
static FILE *out;
static const char *terrain[]={"water","edge","level","uphill","downhill"};
static const char *loadName[]={"free","light","heavy"};
static void trial(const Mote *source,const TideBody *physiology,uint draws,
                  int policy,int pairs,int adult,int grade,int load,int key,int mirror){
    // Elevation is an integer lattice spaced ten XY units apart. Keep
    // both mirrored slopes exact on that lattice.
    int height=grade==0?-36:grade==1?0:24;
    int rise=grade==3?6:grade==4?-6:0,cross=grade>=3?3*mirror:0;
    for(int y=56;y<=64;y++)for(int x=86;x<=94;x++)
        topo[y*GW+x]=(byte)(coast()+height+rise*(x-90)+cross*(y-60));
    Mote base=*source;
    base.x=900;base.y=600;base.angle=0;base.vx=base.vy=0;
    base.gene[0]=base.gene[2]=.5f;base.gene[5]=.5f+.4f*(pairs-3);
    base.reach=base.power=.5f;base.energy=64;
    base.birth=s.tick-adult*maturity(&base);
    base.think=policy?s.tick:s.tick+1;base.walking=grade>=2;
    base.stance=grade==0?0:grade==1?.5f:1;
    base.motor[0]=0;base.motor[1]=.5f;base.grip=.5f;
    s.life[0]=base;scene.shore.bias[0]=0;
    ShoreLoadBody neutral;
    assert(mat_body(s.life,&neutral)&&neutral.pairs==pairs);
    const float x=neutral.pair[key-1].targetX;
    uint after=0;
    for(int bias=-1;bias<=1;bias++){
        Mote *a=s.life;
        *a=base;s.rng=draws;scene.tide.bodies[0]=*physiology;
        scene.shore.bias[0]=(float)bias;scene.shore.pair[0]=(byte)(load?key:0);
        ShoreLoadBody body;
        assert(mat_body(a,&body));
        LLFrond probe={.x=x,.y=a->y+mirror*body.radius,.half=load==2?27:14,.width=load==2?10:6};
        ShoreLoadContact contact={0};
        assert(shore_load_contact(&body,key,&probe,1,&contact));
        s.materials=(LLMaterials){0};
        s.materials.count=1;
        LLFrond *p=s.materials.pieces;
        *p=probe;p->born=s.tick;p->wet=.7f;
        if(load){
            p->y=a->y+.5f*mirror*body.radius;p->owner=a->id;p->grabTick=s.tick;a->holding=1;
        }else p->x+=240; // no adjacent object can change the unloaded test
        senseGrid();materials_begin();
        LLShoreBody view;
        assert(ll_shore_body(&scene,a->id,&view)&&view.poseValid&&pose_valid(&view));
        assert(view.grip.activePair==(load?key:0));
        move(a);
        if(bias==-1)after=s.rng;
        assert(s.rng==after&&a->holding==!!load);
        if(!policy)assert(s.rng==draws&&a->motor[0]==0&&a->motor[1]==.5f&&a->grip==.5f);
        fprintf(out,"%s,%d,%s,%s,%s,%d,%d,%d,%.9g,%.9g,%d,%d,%d,%u,%u,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            policy?"policy":"motors",pairs,adult?"mature":"birth",terrain[grade],loadName[load],key,mirror,bias,
            p->x,p->y,height,rise,cross,draws,after,contact.reachable,body.pair[key-1].span,
            root(d2(a->x,a->y,base.x,base.y)),view.slip,base.energy-a->energy,
            a->motor[0],a->motor[1],a->grip);
    }
}
int main(void){
    assert(ll_init_rules(&scene,71001,LL_RULE_WORKING_SHORE_V2));
    const Mote source=s.life[0];
    const TideBody physiology=scene.tide.bodies[0];
    const uint draws=s.rng;
    s.n=1;s.tick=5001;s.firstLand=3400;night=darkness();
    memset(s.lights,0,sizeof s.lights);
    assert(!fopen_s(&out,"Motion.csv","w")&&out);
    fputs("mode,pairs,stage,terrain,load,pair,mirror,bias,x,y,height,rise,cross,rng,after,reachable,"
          "span,travel,slip,cost,turn,pace,grip\n",out);
    for(int policy=0;policy<=1;policy++)for(int n=2;n<=4;n++)
    for(int adult=0;adult<=1;adult++)for(int t=0;t<5;t++)for(int load=0;load<=2;load++)
    for(int key=1;key<=n;key++)for(int side=-1;side<=1;side+=2)
        trial(&source,&physiology,draws,policy,n,adult,t,load,key,side);
    assert(!ferror(out)&&!fclose(out));
    return 0;
}
