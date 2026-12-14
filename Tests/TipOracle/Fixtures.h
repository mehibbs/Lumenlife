// Constructed inputs have no history. Keep these out of every sea table.
static LLFrond shaft(float x,float y){
    LLFrond r={0};
    r.x=r.liftX=x;r.y=r.liftY=y;
    r.half=16;r.width=8;r.wet=.5f;
    return r;
}
static Hit try_set(LLBlueprintBody *b,int key1,int spread,LLFrond *all,int n){
    Nearby nearSet;
    collect(&nearSet,all,n,b->x,b->y);
    Pads p=pads(b,17,key1,spread);
    Hit expected=first_hit(&p,&nearSet);
    verify_choice(b,&p,spread,all,n,expected,.8f);
    return expected;
}
static LLTipStep try_held(LLBlueprintBody *b,LLFrond r,int spread,float offset,float pressure,int stop){
    Pads p=pads(b,17,8,spread);
    LLTipPose pose=reported_pose(b,&p,spread);
    Hit first={1,0,17,0,0,offset};
    r.grabOffset=offset;r.owner=b->id;r.grabTick=b->scope.tick-1;
    LLTipAnchor anchor={1,r.born,r.revision,r.owner,r.grabTick,17,offset};
    return check_modes(b,&p,&pose,&r,first,&anchor,pressure,stop,1);
}
static void fixtures(void){
    LLBlueprintBody b={0};
    b.id=who=17;b.scope.tick=10;b.pair=b.tip=1;b.pairs=3;
    b.x=225;b.y=320;b.fx=1;b.radius=10;b.stage=1;
    b.hipForward=.5f;b.reach=2.f/3;b.power=.5f;
    grow(&b,0);
    CHECK(b.pickupRadius==12);
    LLFrond sample=shaft(b.targetX,b.targetY);
    Hit centre=try_set(&b,0,0,&sample,1);
    CHECK(centre.slot==1&&exact_float(centre.along,0.f));
    CHECK(try_set(&b,8,0,&sample,1).key==8);
    LLTipStep rest=try_held(&b,sample,0,0,.8f,0);
    CHECK(!rest.forceX&&!rest.forceY&&!rest.moment&&!rest.after.torque);
    LLTipStep balanced=try_held(&b,sample,2,0,.8f,0);
    CHECK(balanced.secondary.key==8&&!balanced.forceX&&!balanced.forceY&&!balanced.moment);
    LLFrond edge=sample;
    edge.y+=12;
    CHECK(!try_set(&b,0,0,&edge,1).slot);
    edge.y=nextafterf(edge.y,0.f);
    CHECK(try_set(&b,0,0,&edge,1).slot==1);
    edge.y=nextafterf(sample.y+12,1000.f);
    CHECK(!try_set(&b,0,0,&edge,1).slot);
    edge=sample;edge.x+=20;
    CHECK(try_set(&b,0,0,&edge,1).along==-edge.half);
    edge.x-=40;
    CHECK(try_set(&b,0,0,&edge,1).along==edge.half);
    LLFrond rivals[]={sample,sample};
    CHECK(try_set(&b,8,1,rivals,2).slot==2);
    rivals[1].owner=91;
    CHECK(try_set(&b,8,-1,rivals,2).slot==1);
    rivals[1]=sample;rivals[1].angle=1.5707963f;
    CHECK(try_set(&b,0,0,rivals,2).slot==2);
    rivals[0].x=239;rivals[1].x=241;
    rivals[1].angle=0;
    CHECK(try_set(&b,0,0,rivals,2).slot==1);

    LLTipPose pose;
    LLTipAnchor primary;
    CHECK(ll_tip_pose(&b,1,17,0,0,&pose));
    rivals[1].owner=17;
    CHECK(ll_tip_primary(&pose,rivals,2,&primary)&&!primary.key);
    CHECK(ll_tip_primary(&pose,&sample,1,&primary)&&primary.key==17);
    LLFrond held=sample;
    CHECK(!ll_tip_grab(&pose,&held,&primary,.15f));
    CHECK(ll_tip_grab(&pose,&held,&primary,nextafterf(.15f,1)));
    LLTipStep invalid;
    held.born++;
    CHECK(!ll_tip_solve(&pose,&held,&primary,.8f,0,LL_TIP_ACTIVE,&invalid));
    held.born--;held.revision++;
    CHECK(!ll_tip_solve(&pose,&held,&primary,.8f,0,LL_TIP_ACTIVE,&invalid));
    held.revision--;held.grabTick--;
    CHECK(!ll_tip_solve(&pose,&held,&primary,.8f,0,LL_TIP_ACTIVE,&invalid));
    held.grabTick++;
    pose.tip[0].x=NAN;
    CHECK(!ll_tip_primary(&pose,&sample,1,&primary));
    CHECK(!ll_tip_pose(&b,2,17,17,1,&pose)&&!ll_tip_pose(&b,2,17,8,5,&pose));

    CHECK(try_held(&b,sample,0,0,-.14f,0).release==LL_SHORE_HELD);
    CHECK(try_held(&b,sample,1,0,nextafterf(-.14f,-1),0).release==LL_SHORE_RELEASE_GRIP);
    CHECK(try_held(&b,sample,1,0,.8f,LL_SHORE_RELEASE_DEATH).release==LL_SHORE_RELEASE_DEATH);
    CHECK(try_held(&b,sample,1,0,.8f,LL_SHORE_RELEASE_DISABLED).effort==0);
    edge=sample;edge.y+=34.5f;
    CHECK(try_held(&b,edge,0,0,.8f,0).release==LL_SHORE_HELD);
    edge.y=nextafterf(edge.y,1000.f);
    CHECK(try_held(&b,edge,0,0,.8f,0).release==LL_SHORE_RELEASE_STRAIN);
    edge=sample;edge.y+=10;
    CHECK(!try_held(&b,edge,4,0,.8f,0).secondary.key);
    CHECK(try_held(&b,edge,-4,0,.8f,0).secondary.key==8);
    edge=sample;edge.x-=16;edge.y-=25;edge.wear=.999999f;
    LLTipStep positive=try_held(&b,edge,1,16,.8f,0);
    edge.y+=50;
    LLTipStep negative=try_held(&b,edge,-1,16,.8f,0);
    CHECK(positive.after.torque==.175f&&negative.after.torque==-.175f);
    CHECK(positive.after.wear==1&&positive.forceY==-negative.forceY);
    CHECK(positive.moment==-negative.moment&&positive.forceX==negative.forceX);

    int count=0;
    for(int pair=2;pair<=4;pair++)for(int growth=-4;growth<=4;growth++)
    for(int age=0;age<=2;age++)for(int k=-4;k<=4;k++)for(int links=0;links<=3;links++){
        b.pairs=pair;b.stage=.5f*age;
        b.radius=(pair==2?7.4f:pair==3?10.f:16.4f)*(.65f+.35f*b.stage);
        b.reach=pair==2?.03f:pair==3?.5f:.97f;
        grow(&b,growth);
        LLFrond r=shaft(b.targetX+links,b.targetY-3);
        r.angle=.54f*k;r.wet=links/3.f;r.torque=-.12f;r.slipX=.5f;r.slipY=-.9f;
        r.width=links?10.f:6.f;r.half=links?27.f:14.f;
        for(int j=0;j<links;j++)r.links[j]=j+2;
        try_set(&b,8,k,&r,1);
        try_held(&b,r,k,.25f*r.half,.61f,0);
        count++;
    }
    printf("Verified %d constructed pose and pull combinations plus boundaries\n",count);
}
