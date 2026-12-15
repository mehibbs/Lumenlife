// Compare against the original rule 100 front hand and a separate
// double-precision material calculation. No engine hooks in this build.
#include <assert.h>
#include <stdio.h>
#include "../../LumenCore/LumenCore.c"
#include "../../LumenCore/Core/growth.h"
#ifdef NDEBUG
#error Enable assertions
#endif

static void close_value(double x,double y){
    assert(fabs(x-y)<=1e-6*fmax(1.,fmax(fabs(x),fabs(y))));
}

void growth_geometry(void){
    static LLContext world;
    assert(ll_init_rules(&world,71001,LL_RULE_WORKING_SHORE_V1));
    s.tick=5000;
    Mote *a=s.life;
    a->x=480;a->y=360;
    unsigned draws=s.rng;
    int samples=0;
    for(int pairs=2;pairs<=4;pairs++){
        a->gene[2]=a->gene[5]=.2f+.3f*(pairs-2);
        int adult=maturity(a);
        int ages[]={0,1,adult/2,adult-1,adult,adult+1};
        for(int i=0;i<6;i++)for(int heading=-8;heading<=8;heading++)
        for(int pace=0;pace<=2;pace++)for(int reach=0;reach<=2;reach++){
            a->birth=s.tick-ages[i];
            a->angle=PI*heading/8.f;
            a->gene[0]=pace*.5f;
            a->reach=reach==0?.03f:reach==1?.5f:.97f;
            ShoreBodyMap map;
            assert(shore_body_map(a,SHORE_FRONT_PAIR,&map)&&map.pairs==pairs);
            float hx,hy;
            mat_hand(a,&hx,&hy);
            float stage=mn(1,(float)ages[i]/adult);
            double length=map.radius*(1.06+.52*a->reach-(.49+.105*a->gene[0]));
            double width=6.+9.*a->reach;
            LLGrowthTip last={0};
            for(int step=-4;step<=4;step++){
                float d=step/32.f,fx=cs(a->angle),fy=sn(a->angle);
                LLGrowthTip tip;
                assert(ll_growth_tip(a->x,a->y,fx,fy,map.radius,map.hip[0].forward,
                                     a->reach,stage,d,&tip));
                double scale=1.+fmin(1.,(double)ages[i]/adult)*d;
                double arm=map.radius*(1.06+.52*a->reach)+length*(scale-1.);
                close_value(tip.scale,scale);
                close_value(tip.extension,length*scale);
                close_value(tip.pickupRadius,width/sqrt(scale));
                close_value((double)tip.extension*tip.pickupRadius*tip.pickupRadius,length*width*width);
                close_value(tip.targetX,a->x+arm*fx);
                close_value(tip.targetY,a->y+arm*fy);
                if(!step||!ages[i]){
                    assert(!memcmp(&tip.targetX,&hx,sizeof hx)&&!memcmp(&tip.targetY,&hy,sizeof hy));
                    assert(!memcmp(&tip.pickupRadius,&map.pickupRadius,sizeof(float)));
                }
                if(step>-4&&ages[i])assert(tip.extension>last.extension&&tip.pickupRadius<last.pickupRadius);
                last=tip;
                ++samples;
            }
        }
    }
    assert(s.rng==draws);
    printf("PASS %d shapes, 2-4 pairs, all nine instructions, fixed area budget and exact neutral targets\n",samples);
}
