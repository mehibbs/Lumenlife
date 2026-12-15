// Isolated diagnostic. Freeze the neutral shaft location before varying
// allocation. The pickup test is separate from imposing the common load.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../../LumenCore/Core/shore_load.h"
#ifdef NDEBUG
#error Assertions required
#endif
static LLContext context;
static const char *ground[]={"water","edge","level","uphill","downhill"};
static const char *loads[]={"free","light","heavy"};
static int close_to(float a,float b){return fabsf(a-b)<=.00001f;}

static ShoreLoadBody fixture_body(int n,int adult,int bias){
    Mote *a=s.life;
    a->id=1;a->x=512;a->y=512;a->angle=0;a->reach=.5f;a->power=.5f;
    a->gene[0]=a->gene[2]=.5f;
    a->gene[5]=.5f+.4f*(n-3);
    a->birth=s.tick-adult*maturity(a);
    ShoreBodyMap front;
    ShoreLoadBody result;
    assert(shore_body_map(a,1,&front)&&front.pairs==n);
    assert(shore_load_build(a,&front,(float)bias,tide_juvenile(a),&result));
    float capacity=0;
    for(int i=0;i<n;i++)capacity+=result.pair[i].share;
    assert(close_to(capacity,1));
    return result;
}
static ShoreLoadPose pose(const ShoreLoadBody *b,int key,const LLFrond *reed,float dry,float rise,float cross){
    ShoreLoadPose out;
    assert(shore_load_pose(b,key,reed,dry,rise,cross,&out));
    const float held=key?b->pair[key-1].share:0;
    assert(close_to(out.support+out.stroke+held,1));
    assert(out.supportPairs==(dry>0?b->pairs-!!key:0));
    for(int i=0;i<b->pairs;i++){
        const float freeShare=i+1==key?0:b->pair[i].share;
        assert(close_to(out.foot[i].support,dry*freeShare));
        assert(close_to(out.foot[i].stroke,(1-dry)*freeShare));
    }
    assert(out.propulsion>0&&out.propulsion<=1&&out.slip>=0&&out.slip<1);
    if(key)assert(!out.foot[key-1].support&&!out.foot[key-1].stroke);
    if(!dry)assert(!out.supportPairs&&!out.tilt&&!out.slip);
    return out;
}
static void sample(FILE *out,int n,int adult,int terrain,int load,int key,int side){
    const float dry=terrain==0?0:terrain==1?.5f:1;
    const float rise=terrain==3?.6f:terrain==4?-.6f:0;
    const float cross=terrain>=3?.25f*side:0;
    ShoreLoadBody neutral=fixture_body(n,adult,0);
    LLFrond shaft={0};
    shaft.x=neutral.pair[key-1].targetX;shaft.y=neutral.y+side*neutral.radius;
    shaft.half=load==2?27:14;shaft.width=load==2?10:6;
    for(int bias=-1;bias<=1;bias++){
        ShoreLoadBody b=fixture_body(n,adult,bias);
        assert(shore_load_binding(&b,0,NULL)==0);
        const ShoreLoadPair *hand=b.pair+key-1;
        ShoreLoadContact gap={0};
        assert(shore_load_contact(&b,key,&shaft,1,&gap));
        // The orthogonal projection lies within the horizontal shaft.
        assert(fabsf(shaft.x-hand->targetX)<shaft.half);
        assert(gap.reachable==(fabsf(shaft.y-hand->targetY)<hand->pickupRadius));
        // Retain the original one-radius failure. Additional distances are
        // a sensitivity check with the same shaft and unaltered body.
        int probe[5];
        for(int j=0;j<5;j++){
            LLFrond other=shaft;
            other.y=b.y+side*(.5f+.25f*j)*b.radius;
            ShoreLoadContact observed={0};
            assert(shore_load_contact(&b,key,&other,1,&observed));
            probe[j]=observed.reachable;
            assert(probe[j]==(fabsf(other.y-hand->targetY)<hand->pickupRadius));
        }
        assert(probe[2]==gap.reachable);
        LLFrond held=shaft;
        held.y=b.y+.5f*side*b.radius;held.owner=b.id;
        int active=load?key:0;
        if(active)assert(shore_load_binding(&b,active,&gap)==active);
        ShoreLoadPose freePose=pose(&b,0,NULL,dry,rise,cross);
        ShoreLoadPose q=pose(&b,active,load?&held:NULL,dry,rise,cross);
        // Invert the longitudinal axis, allocation, grip and slope together.
        // Do not silently mirror only the reed or keep the same foot loaded.
        ShoreLoadBody inverse=fixture_body(n,adult,-bias);
        LLFrond flip=held;
        flip.x=2*b.x-held.x;
        ShoreLoadPose reversed=pose(&inverse,load?n+1-key:0,load?&flip:NULL,dry,-rise,cross);
        assert(close_to(q.propulsion,reversed.propulsion)&&close_to(q.slip,reversed.slip));
        assert(close_to(q.tilt,-reversed.tilt)&&close_to(q.centerForward,-reversed.centerForward));
        // Water is a negative control for terrain grade.
        if(!dry){
            ShoreLoadPose water=pose(&b,active,load?&held:NULL,dry,.6f,-.25f);
            assert(q.propulsion==water.propulsion&&q.stroke==water.stroke);
        }
        ShoreLoadPose released=pose(&b,0,NULL,dry,rise,cross);
        assert(!memcmp(&freePose,&released,sizeof released));
        fprintf(out,"motors,%d,%s,%s,%s,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
            "%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d\n",
            n,adult?"mature":"birth",ground[terrain],loads[load],key,side,bias,
            b.radius,dry,rise,cross,shaft.x,shaft.y,held.y,shaft.half,shaft.width,
            gap.reachable,hand->span,hand->share,q.support,q.stroke,q.load,q.tilt,q.slip,q.propulsion,q.centerSide,
            probe[0],probe[1],probe[3],probe[4]);
    }
}
int main(void){
    // Artificial input only. No seed, neural step, birth or gameplay effect.
    activeContext=&context;s.tick=800;s.n=1;
    FILE *out=NULL;
    assert(!fopen_s(&out,"Geometry.csv","w")&&out);
    fputs("mode,pairs,stage,terrain,load,pair,mirror,bias,radius,dry,rise,cross,x,y,heldY,half,width,"
          "reachable,span,share,support,stroke,weight,tilt,slip,propulsion,centerSide,r050,r075,r125,r150\n",out);
    for(int n=2;n<=4;n++)for(int age=0;age<=1;age++)
    for(int t=0;t<5;t++)for(int load=0;load<=2;load++)
    for(int key=1;key<=n;key++)for(int side=-1;side<=1;side+=2)sample(out,n,age,t,load,key,side);
    assert(!ferror(out)&&!fclose(out));
    puts("PASS isolated capacity, contact, fore-aft inversion, submerged grade and release checks");
    return 0;
}
