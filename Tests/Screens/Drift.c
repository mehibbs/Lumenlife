#include "Scene.h"

static LLContext before,repeat;

static int drift(void){
    LLReedScene scene=scene_at(&sea);
    assert(shore_drift(&scene,&batch));
    return batch.stats.count;
}
static void conservation(void){
    arrange();
    for(int i=1;i<=FOOD;i++)single(i,120.f+i*4,600);
    sea.tide.falls=1;
    sea.tide.fall[0]=(TideFall){{11,0,600,600,10,.5f,1},PEAK,5};
    assert(ll_valid(&sea));
    before=sea;
    LLReedScene scene=scene_at(&sea);
    assert(drift()==FOOD&&batch.stats.shallow==FOOD&&!batch.stats.vetoed);
    assert(!memcmp(&before,&sea,sizeof sea));
    apply(&scene,&batch);
    assert(ll_valid(&sea));
    LLShoreHashes a,b;
    assert(ll_shore_hashes(&before,&a)&&ll_shore_hashes(&sea,&b)&&!memcmp(&a,&b,sizeof a));
    assert(ll_hash(&before)!=ll_hash(&sea)&&ll_tide_hash(&before)==ll_tide_hash(&sea));
    repeat=sea;
    for(int i=0;i<FOOD;i++){
        LLShoreLight key;
        float x,y;
        assert(ll_shore_light(&sea,i+1,&key,&x,&y));
        assert(key.slot==i+1&&key.generation==1&&key.born==PEAK);
        assert(x==before.state.lights[i].x+3.f/16&&y==600);
        assert(!flow_current(&scene,batch.move+i));
        s.lights[i].x=batch.move[i].x0;s.lights[i].y=batch.move[i].y0;
    }
    assert(!memcmp(&before,&sea,sizeof sea));
    assert(drift()==FOOD);
    apply(&scene,&batch);
    assert(!memcmp(&repeat,&sea,sizeof sea));
    printf("PASS %d singles, restoring XY restores all bytes, repeat hash %u, identity %u\n",
           FOOD,ll_hash(&sea),b.lights);
}

static void direction(void){
    arrange();
    single(1,600,600);
    assert(drift()==1&&batch.move[0].x1==600.1875f);
    ramp(10,0,-12);
    assert(drift()==1&&batch.move[0].y1==599.8125f);
    ramp(0,-10,-12);
    assert(drift()==1&&batch.move[0].x1==599.8125f);
    ramp(0,0,-12);
    assert(!drift()&&batch.stats.shallow==1);
    ramp(0,10,-25);
    assert(!drift()&&!batch.stats.shallow);
    ramp(0,10,0);
    assert(!drift()&&!batch.stats.shallow);
    ramp(0,10,1);
    assert(!drift()&&!batch.stats.shallow);
    ramp(0,10,-24);
    assert(drift()==1&&batch.stats.shallow==1);
    ramp(10,10,-12);
    double dx=0,dy=0;
    for(int i=0;i<512;i++){
        s.tick=PEAK+i;
        if(!drift()){assert(i==128||i==384);continue;}
        double x=batch.move[0].x1-600.,y=batch.move[0].y1-600.;
        assert(x==-y&&hypot(x,y)<=3./16);
        assert((x<0)==(i>128&&i<384));
        dx+=x;dy+=y;
    }
    assert(!dx&&!dy);
    puts("PASS gradient rotation, flat, waterline, nutrition bands, cap and zero signed cycle at fixed XY");
}

static void boundaries(void){
    arrange();
    single(1,1799.95f,600);single(2,119.95f,600);
    s.lights[2]=(Light){400,600,2,s.tick};sea.shore.generation[2]=1;
    LLReedScene scene=scene_at(&sea);
    assert(drift()==1&&batch.stats.singles==2&&batch.stats.vetoed==1);
    assert(batch.move[0].light==2);
    apply(&scene,&batch);
    senseGrid();
    assert(lightHead[grid(120,600)]==1&&lightHead[grid(119,600)]==-1);
    assert(s.lights[2].type==2&&s.lights[2].x==400);
    // Both ends of a sub-cell step can be wet with a dry seam between.
    ramp(0,0,-12);topo[60+60*GW]=(byte)(coast()+1);
    topo[59+60*GW]=topo[61+60*GW]=0;
    LLFlowMove path={0};
    path.x0=599.91f;path.x1=600.09f;path.y0=path.y1=600;
    assert(shore_height(&sea,path.x0,600)<0&&shore_height(&sea,path.x1,600)<0);
    assert(!flow_allowed(&scene,&path));
    s.lights[FOOD-1]=(Light){500,600,1,PEAK};
    assert(!shore_drift(&scene,&batch)&&!batch.stats.count);
    sea.shore.generation[FOOD-1]=1;
    s.lights[FOOD-1].x=NAN;
    assert(!shore_drift(&scene,&batch)&&!batch.stats.count);
    s.lights[FOOD-1].x=500;s.lights[FOOD-1].birth=PEAK+1;
    assert(!shore_drift(&scene,&batch)&&!batch.stats.count);
    assert(!shore_drift(NULL,&batch)&&!shore_drift(&scene,NULL));
    puts("PASS edge, grid crossing, pearl, dry seam and invalid late slot with no partial batch");
}

static void lifetime(void){
    arrange();
    // A single just one tick before removal and a pearl of the same age.
    s.tick=PEAK-1;
    single(1,600,600);single(2,650,600);
    s.lights[0].birth=s.lights[1].birth=PEAK-87*HZ+1;
    s.lights[1].type=2;
    s.n=0;s.wipe=PEAK+30;
    memset(sea.shore.pair,0,sizeof sea.shore.pair);
    assert(ll_valid(&sea));
    LLReedScene scene=scene_at(&sea);
    assert(drift()==1&&batch.move[0].expires==PEAK);
    apply(&scene,&batch);
    before=sea;
    ll_step(&sea,1);
    assert(!s.lights[0].type&&s.lights[1].type==2&&ll_valid(&sea)&&!drift());
    before.state.tick=PEAK;
    scene=scene_at(&before);
    assert(shore_drift(&scene,&batch)&&!batch.stats.count&&!batch.stats.singles);
    s.tick=1;s.lights[0].birth=0;s.lights[1]=(Light){0};
    memset(topo,240,sizeof topo);
    for(int x=0;x<GW;x++)topo[x+61*GW]=250;
    scene=scene_at(&before);
    assert(shore_drift(&scene,&batch));
    assert(batch.stats.count==1&&!batch.move[0].birth&&batch.move[0].expires==87*HZ);
    puts("PASS birth zero and strict whole-second expiry agree with native removal");
}

static void reuse(void){
    arrange();
    for(int i=1;i<=FOOD;i++){
        single(i,600,600);
        if(i!=23)s.lights[i-1].type=2;
    }
    LLReedScene scene=scene_at(&sea);
    assert(drift()==1&&batch.move[0].light==23);
    LLFlowMove stale=batch.move[0];
    assert(ll_nudge(&sea,3,600,600)&&!flow_current(&scene,&stale));
    assert(ll_nudge(&sea,1,600,600)&&s.lights[22].type==1);
    assert(sea.shore.generation[22]==2&&!flow_current(&scene,&stale));
    assert(ll_nudge(&sea,3,s.lights[22].x,s.lights[22].y));
    spawnLight(1,600,600);
    assert(s.lights[22].birth==stale.birth&&s.lights[22].x==stale.x0&&s.lights[22].y==stale.y0);
    assert(ll_valid(&sea)&&!flow_current(&scene,&stale));
    assert(drift()==1&&batch.move[0].generation==3&&flow_current(&scene,batch.move));
    puts("PASS blight, bloom and identical same-tick replacement reject stale attribution");
}
int main(void){
    conservation();
    direction();
    boundaries();
    lifetime();
    reuse();
    return 0;
}
