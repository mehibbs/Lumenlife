#include "Reference.h"

static LLFlowMove query(int mode,const LLFlowMask *omit){
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,s.materials.pieces,s.materials.count,mode,omit,&batch));
    assert(batch.stats.count>0);
    if(mode==FLOW_ALL)reference(&scene,omit,&batch);
    return batch.move[0];
}
static void controls(void){
    arrange();
    single(4,600,600);single(FOOD,600,600);
    LLFrond *p=reed(604.125f,600,.5f*PI);
    LLReedScene scene=scene_at(&sea);
    assert(shore_flow(&scene,p,1,FLOW_STILL,NULL,&batch)&&!batch.stats.count);
    LLFlowMove freeStep=query(FLOW_CURRENT,NULL);
    assert(freeStep.x1==600.1875f&&!freeStep.piece);
    LLFlowMove wild=query(FLOW_UNWORKED,NULL),all=query(FLOW_ALL,NULL);
    assert(wild.kind==FLOW_UNTOUCHED&&wild.piece==1&&!memcmp(&all,&wild,sizeof all));
    assert(fabs(all.fraction-2./3)<1e-6&&fabs(all.x1-600.125)<.0001&&all.y1==600);
    p->builder=2;
    assert(!query(FLOW_UNWORKED,NULL).piece&&query(FLOW_ALL,NULL).kind==FLOW_LINKED);
    p->builder=0;
    // A short grab and release creates no placement revision.
    Mote *a=s.life;
    s.tick=PEAK-4;mat_grab(a,1,0);s.tick=PEAK;
    assert(!query(FLOW_ALL,NULL).piece);
    s.tick--;mat_release(a,p);s.tick++;
    assert(!p->revision&&!query(FLOW_UNWORKED,NULL).piece);
    LLFlowMove handled=query(FLOW_ALL,NULL);
    assert(handled.kind==FLOW_HANDLED&&handled.x1==wild.x1);
    LLFlowMask stale=mask_for(&handled);
    // Same final geometry after a real placement. No bonus for a maker.
    p->x-=12;s.tick-=1;mat_grab(a,1,0);p->x+=12;mat_release(a,p);s.tick++;
    assert(ll_valid(&sea)&&p->revision==1&&!query(FLOW_UNWORKED,NULL).piece);
    LLFlowMove placed=query(FLOW_ALL,NULL);
    assert(placed.kind==FLOW_PLACED&&placed.x1==wild.x1&&placed.fraction==wild.fraction);
    LLFlowMove other=batch.move[1];
    LLFlowMask mask=mask_for(&placed);
    LLFlowMove omitted=query(FLOW_ALL,&mask);
    assert(!memcmp(&freeStep,&omitted,sizeof freeStep)&&!memcmp(&other,batch.move+1,sizeof other));
    assert(!shore_flow(&scene,p,1,FLOW_ALL,&stale,&batch)&&!batch.stats.count);
    sea.shore.generation[3]++;
    assert(!shore_flow(&scene,p,1,FLOW_ALL,&mask,&batch));
    sea.shore.generation[3]--;
    p->grabTick++;
    assert(!shore_flow(&scene,p,1,FLOW_ALL,&mask,&batch));
    assert(query(FLOW_ALL,NULL).kind==FLOW_HANDLED);
    p->grabTick--;p->born++;
    assert(!shore_flow(&scene,p,1,FLOW_ALL,&mask,&batch));
    p->wet=NAN;
    assert(!shore_flow(&scene,p,1,FLOW_ALL,NULL,&batch)&&!batch.stats.count);
    assert(!shore_flow(&scene,p,MAT_MAX+1,FLOW_ALL,NULL,&batch));
    assert(!shore_flow(&scene,NULL,1,FLOW_ALL,NULL,&batch));
    assert(!shore_flow(&scene,p,1,FLOW_UNWORKED,&mask,&batch));
    puts("PASS still, current, untouched, linked, held, short grab, placement, single-pair mask and stale keys");
}
static void ends(void){
    for(int sign=-1;sign<=1;sign+=2){
        arrange();
        if(sign<0)s.tick+=256;
        single(1,600,600);
        LLFrond *p=reed(600+sign*24.125f,600,0);
        LLFlowMove hit=query(FLOW_ALL,NULL);
        assert(hit.piece==1&&hit.x1==600+sign*.125f&&hit.radius==4);
        p->wear=.5f;
        assert(!query(FLOW_ALL,NULL).piece);
        p->x=600+sign*22.125f;
        assert(query(FLOW_ALL,NULL).radius==2);
        p->wear=0;p->wet=.5f;
        assert(query(FLOW_ALL,NULL).radius==2);
        p->wet=0;
        assert(!query(FLOW_ALL,NULL).piece);
        p->wet=1;p->wear=1;
        assert(!query(FLOW_ALL,NULL).piece);
        p->wear=0;
        ramp(0,10,-1);
        assert(!query(FLOW_ALL,NULL).piece);
        p->x=600+sign*21.125f;
        assert(query(FLOW_ALL,NULL).radius==1);
    }
    arrange();
    single(1,599.9f,604);
    LLFrond *p=reed(620,600,0);
    assert(!query(FLOW_ALL,NULL).piece); // Exact tangency.
    s.lights[0].y=nextafterf(604,600);
    assert(query(FLOW_ALL,NULL).piece);
    s.lights[0].y=nextafterf(604,610);
    assert(!query(FLOW_ALL,NULL).piece);
    s.lights[0].y=600;
    assert(query(FLOW_ALL,NULL).fraction==0&&batch.stats.stalled==1);
    p->x=579.5f;
    assert(!query(FLOW_ALL,NULL).piece); // Separating overlap.
    p->x=600;
    assert(!query(FLOW_ALL,NULL).piece); // Coincident spine.
    ramp(0,10,-2);
    p->x=620;p->y=603;
    assert(!query(FLOW_ALL,NULL).piece); // Dry spine above a wet light.
    puts("PASS both tips, wear, wetness, immersion, tangent neighbours and receding overlaps");
}
static void competing(void){
    arrange();
    single(1,600,600);
    LLFrond *a=reed(624.125f,600,0),*b=reed(624.0625f,600,0);
    LLFlowMove hit=query(FLOW_ALL,NULL);
    assert(hit.piece==2&&hit.contenders==2&&hit.x1==600.0625f);
    LLFlowMask mask=mask_for(&hit);
    assert(query(FLOW_ALL,&mask).piece==1);
    b->x=a->x;
    assert(query(FLOW_ALL,NULL).piece==1);
    for(int sign=-1;sign<=1;sign+=2){
        arrange();single(1,600,600);
        reed(605.7f,600,sign*PI*.25f);
        LLFlowMove slide=query(FLOW_ALL,NULL);
        assert(slide.piece==1&&slide.x1>600&&slide.x1<slide.freeX&&sign*(slide.y1-600)>.06f);
        reed(600,600+sign*4.03125f,0);
        LLFlowMove jam=query(FLOW_ALL,NULL);
        assert(jam.piece==1&&jam.contenders==1&&jam.limit==FLOW_JAM);
        assert(jam.x1==600&&jam.y1==600&&batch.stats.jams==1&&batch.stats.stalled==1);
    }
    arrange();
    single(1,600,0);
    for(int i=0;i<GW;i++){
        topo[i]=(byte)(coast()-12);topo[i+GW]=(byte)(coast()-2);
    }
    reed(605.7f,0,-PI*.25f);
    LLFlowMove edge=query(FLOW_ALL,NULL);
    assert(edge.limit==FLOW_BOUNDARY&&edge.x1==600&&edge.y1==0&&batch.stats.vetoed==1);
    puts("PASS first entry, exact ties, alternative obstruction, mirrored slide and second-reed jam");
}
static void repeated(void){
    arrange();
    single(1,600,600);reed(604.125f,600,PI*.5f);
    for(int t=0;t<=129;t++){
        s.tick=PEAK+t;
        LLReedScene scene=scene_at(&sea);
        assert(shore_flow(&scene,s.materials.pieces,1,FLOW_ALL,NULL,&batch));
        reference(&scene,NULL,&batch);
        if(t==128){assert(!batch.stats.count);continue;}
        assert(batch.stats.count==1&&batch.move[0].limit==FLOW_CLEAR);
        apply(&scene,&batch);
        if(t<128){
            assert(batch.stats.contacts==1&&s.lights[0].y==600);
            assert(fabs(s.lights[0].x-600.125)<.0001);
        }else assert(!batch.stats.contacts&&s.lights[0].x<600.124f);
    }
    puts("PASS 128 head-on contacts without lateral creep, slack water and release on reversal");
}
static void capacity(void){
    arrange();
    for(int j=0;j<GH;j++)for(int i=0;i<GW;i++){
        int d=(j+6)%12-6;
        topo[j*GW+i]=(byte)(coast()-12+(d<0?-10:d>0?10:0));
    }
    // Cross both grid axes with shafts and rounded tips of varied sizes.
    for(int i=0;i<FOOD;i++){
        float x=119.9375f+120*(i%14),y=120.f*(1+i/14%9);
        single(i+1,x,y);
        if(i>=MAT_MAX)continue;
        float angle=.26f+.14f*(i%19),radius=3.f+i%3,half=14.f+i%14;
        float along=i%3?half*(i%3==1?-1:1):0;
        float distance=radius+((i*7)%13-2)*.02f;
        LLFrond *p=reed(x+distance*sinf(angle)+along*cosf(angle),
                        y-distance*cosf(angle)+along*sinf(angle),angle);
        p->width=2*radius;p->half=half;
    }
    query(FLOW_ALL,NULL);
    assert(batch.stats.count==FOOD&&batch.stats.contacts>100&&batch.stats.contacts<FOOD);
    assert(batch.stats.visits<FOOD*MAT_MAX/10);
    printf("PASS exhaustive mixed scene, %d contacts, %d grid visits, %d narrow tests\n",
           batch.stats.contacts,batch.stats.visits,batch.stats.pairs);
    arrange();
    for(int i=0;i<FOOD;i++)single(i+1,600,600);
    for(int i=0;i<MAT_MAX;i++)reed(624.125f,600,0);
    query(FLOW_ALL,NULL);
    assert(batch.stats.visits==2*MAT_MAX*FOOD&&batch.stats.contacts==FOOD);
    for(int i=0;i<FOOD;i++)assert(batch.move[i].piece==1&&batch.move[i].contenders==MAT_MAX);
    printf("PASS exhaustive saturation, %d visits, %zu bytes per batch, %zu per grid\n",
           batch.stats.visits,sizeof batch,sizeof(LLFlowGrid));
}
int main(void){
    controls();
    ends();
    competing();
    repeated();
    capacity();
    return 0;
}
