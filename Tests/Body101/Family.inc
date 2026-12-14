// Deliberately matched native births. No competition or claim of selection.
// A fixed-age measurement uses the animal's actual genes and hand traits.
typedef struct {
    int id,parent,pick[3];
    uint rng;
    LLShoreBirth birth;
    ShoreLoadBody body;
    ShoreLoadPose pose;
} Carrier;

static Mote *offspring(Mote *parent){
    Mote *child=s.life+s.n;
    parent->energy=108;
    spawn(child,parent,parent->clan);
    s.n++;
    assert(child->birth==s.tick&&child->parent==parent->id);
    return child;
}

static void lineage(uint rules,Carrier rows[3]){
    assert(ll_init_rules(&sea,709,rules));
    Mote *a=s.life+29;
    for(int k=0;k<3;k++){
        if(k)a=offspring(a);
        s.tick=a->birth+maturity(a);
        a->x=480;a->y=360;a->angle=0;
        a->motor[0]=0;a->motor[1]=.5f;a->grip=.8f;
        LLShoreBody view;
        assert(ll_shore_body(&sea,a->id,&view)&&view.growth==1&&view.birth.hasBias);
        Carrier *r=rows+k;
        r->id=a->id;r->parent=a->parent;r->birth=view.birth;r->rng=s.rng;
        float applied=rules==LL_RULE_WORKING_SHORE_V2?r->birth.bias:0;
        r->body=develop(a,applied);
        assert(view.poseValid&&view.appliedBias==applied);
        for(int i=0;i<r->body.pairs;i++){
            assert(view.pair[i].capacity==r->body.pair[i].share);
            assert(view.pair[i].span==r->body.pair[i].span);
            assert(view.pair[i].power==r->body.pair[i].strength);
        }
        // Three perpendicular shafts presented separately. The nearest
        // course also measures the same load on matched flat ground.
        const float gap[]={14,24,36};
        LLFrond reed=shaft(&r->body,1);
        for(int j=0;j<3;j++){
            reed.owner=0;
            reed.x=a->x+gap[j];
            r->pick[j]=pickup(&r->body,&reed,a->grip);
            if(!j){
                reed.owner=a->id;
                assert(shore_load_pose(&r->body,r->pick[j],r->pick[j]?&reed:NULL,1,0,0,&r->pose));
            }
        }
        assert(s.rng==r->rng);
    }
}

static void matched_births(void){
    Carrier fixed[3]={0},marker[3]={0},live[3]={0};
    lineage(LL_RULE_SHORE_FIXED,fixed);
    lineage(LL_RULE_SHORE_MARKER,marker);
    lineage(LL_RULE_WORKING_SHORE_V2,live);
    for(int k=0;k<3;k++){
        const Carrier *f=fixed+k,*m=marker+k,*r=live+k;
        assert(f->id==m->id&&m->id==r->id&&r->id==30+k);
        assert(r->parent==(k?live[k-1].id:0));
        assert(!f->birth.bias&&!f->birth.mutationKey&&f->rng==m->rng&&m->rng==r->rng);
        assert(!memcmp(&m->birth,&r->birth,sizeof m->birth));
        assert(!memcmp(&f->body,&m->body,sizeof f->body)&&!memcmp(f->pick,m->pick,sizeof f->pick));
        assert(!memcmp(&f->pose,&m->pose,sizeof f->pose));
        assert(f->birth.reach==r->birth.reach&&f->birth.power==r->birth.power);
        float inherited=k?live[k-1].birth.bias:0;
        float raw=inherited+r->birth.mutation;
        assert(r->birth.bias==(raw>1?2-raw:raw< -1?-2-raw:raw));
        assert(r->body.pair[0].span!=m->body.pair[0].span);
        assert(r->pick[0]==1&&!r->pick[1]&&!r->pick[2]);
        printf("Life %d parent %d draw %u bias % .6f span %.5f (neutral %.5f) grip keys 14/24/36 %d/%d/%d speed %.5f (neutral %.5f)\n",
            r->id,r->parent,r->birth.mutationKey,r->birth.bias,r->body.pair[0].span,m->body.pair[0].span,
            r->pick[0],r->pick[1],r->pick[2],r->pose.propulsion,m->pose.propulsion);
    }
    puts("PASS matched native family, equal mutation keys, neutral and marker mechanics identical");
}

// Negative control. With no food and less than a tick's metabolic reserve,
// the first founder cannot continue its line. The replacement in its slot
// must not supply that founder's body to a later read.
static void depleted_line(void){
    const uint rules[]={LL_RULE_SHORE_FIXED,LL_RULE_SHORE_MARKER,LL_RULE_WORKING_SHORE_V2};
    for(int j=0;j<3;j++){
        assert(ll_init_rules(&sea,709,rules[j]));
        memset(s.lights,0,sizeof s.lights);
        Mote *a=s.life;
        a->energy=.001f;a->think=s.tick+6;
        LLShoreBody view;
        assert(ll_shore_body(&sea,1,&view)&&view.birth.hasBias&&!a->kids);
        ll_step(&sea,1);
        assert(ll_valid(&sea)&&a->id!=1&&!ll_shore_body(&sea,1,&view)&&!view.birth.version);
        for(int i=0;i<s.n;i++)assert(s.life[i].parent!=1);
    }
    puts("PASS depleted founder lost without offspring in all three controls, no pose after slot reuse");
}

// The neutral target also exists in rule 100. Use its original pickup,
// spring and release with the body model's pair and speed multiplier.
// This narrow fixture bypasses the learner, terrain and feeding.
static void carry(Mote *a,int ticks){
    while(ticks--){
        s.tick++;
        materials_begin();
        ShoreLoadBody b=develop(a,0);
        LLFrond *p=s.materials.pieces;
        int key=sea.shore.pair[slot(a)];
        ShoreLoadPose pose;
        assert(shore_load_pose(&b,key,p,1,0,0,&pose)&&key>1);
        assert(!pose.foot[key-1].support&&!pose.foot[key-1].stroke);
        float speed=(28+38*a->gene[0])*(1.08f-.19f*a->gene[2])*(.93f+.67f*a->motor[1]);
        float x=a->x;
        a->vx+=.31f*(speed*pose.propulsion-a->vx);
        a->x+=a->vx/HZ;
        travel(a,x,a->y);
        mat_haul(a);
        assert(a->holding==1&&p->owner==a->id&&a->x>x);
    }
}

static void finish_carry(Mote *a){
    carry(a,6);
    s.tick++;
    materials_begin();
    a->grip=-.5f;
    mat_haul(a);
    assert(!a->holding&&!s.materials.pieces[0].owner);
    ShoreLoadBody b=develop(a,0);
    ShoreLoadPose freePose;
    assert(shore_load_pose(&b,0,NULL,1,0,0,&freePose));
    assert(freePose.supportPairs==b.pairs&&freePose.propulsion==1&&!freePose.tilt);
    s.tick=a->birth+maturity(a);
    Mote *grand=offspring(a);
    assert(grand->id==32&&grand->parent==31&&ll_valid(&sea));
}

static void replay_carry(void){
    static LLContext saved,expected;
    assert(ll_init_rules(&sea,709,LL_RULE_WORKING_SHORE_V1));
    s.tick=50*HZ;s.firstLand=HZ;
    Mote *a=offspring(s.life+29);
    a->x=480;a->y=360;a->angle=0;
    a->motor[0]=0;a->motor[1]=.5f;a->grip=.8f;
    ShoreLoadBody newborn=develop(a,0);
    s.materials.count=1;
    LLFrond *p=s.materials.pieces;
    *p=shaft(&newborn,newborn.pairs);
    p->born=s.tick;p->y+=4;p->owner=0;
    materials_begin();
    int key=pickup(&newborn,p,a->grip);
    assert(key==newborn.pairs);
    sea.shore.pair[slot(a)]=(byte)key;
    assert(materials_drag(a)<1&&a->holding==1&&p->owner==a->id);
    carry(a,4);
    LLShoreGrip atSave,again;
    assert(ll_shore_grip(&sea,a->id,&atSave)&&atSave.activePair==key&&ll_valid(&sea));
    saved=sea;
    finish_carry(a);
    expected=sea;
    sea=saved;
    assert(ll_shore_grip(&sea,a->id,&again)&&!memcmp(&again,&atSave,sizeof again));
    finish_carry(a);
    assert(!memcmp(&expected,&sea,sizeof sea));
    printf("PASS controlled birth 31, pair %d of %d, travel %.5f, identical mid-carry replay through release and birth 32\n",
           key,newborn.pairs,a->travel);
}
