// Follow completed pickups separately from attempts and from carrying a
// reed across maturity. All first events and releases come from the replay.
typedef struct {
    int tick,piece,born,revision,release;
    double grip,carry;
} Episode;
typedef struct {
    int id,birth,adult;
    float reach,power;
    Episode start[2];
} Life;

// These regression values identify the same reed one turn earlier.
// We also discover every first completed pickup in the full recording.
static const int expected[][6]={
    {2263,2782,0,0,3854,76},
    {3978,4495,3992,81,4665,87},
    {4978,5496,5303,68,5505,55}
};

static void write_swap(FILE *out,int id,int piece,int arm,Trial test){
    LLGrowthTip tip=test.tip;
    fprintf(out,"%d,%d,%d,%s,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%.9g,%.9g,%.9g,%d,%d,%d\n",
        s.tick,id,piece,mode(arm),test.reach,change.d,tip.extension,tip.pickupRadius,tip.targetX,tip.targetY,
        test.offset,test.gap,test.selected,test.haul,test.grip,test.carry,test.pressure,test.pressed,
        test.owner,test.centrePass);
}

static void previous_turn(FILE *out,int id,int piece){
    get_prior();
    for(int arm=0;arm<ARMS;arm++){
        Trial test=replay_arm(id,piece,arm);
        const LLFrond *p=frozen.state.materials.pieces+piece-1;
        assert(p->born==3852&&!p->revision&&!test.owner);
        int reaches=s.tick==5504&&(arm==1||steps[arm]>0);
        assert(test.selected==(reaches?piece:0)&&test.haul==(reaches?LL_SHORE_HELD:0));
        assert(test.pressed==(s.tick==3991||s.tick==5504));
        if(id==56){
            assert(test.centrePass);
            if(s.tick==5504)assert((test.gap<0)==reaches);
            else assert(test.gap<0&&!test.pressed);
        }
        write_swap(out,id,piece,arm,test);
    }
}

static void comparison(FILE *poses,FILE *swaps,const Life *life,Episode *episode){
    LLShoreBody before,after;
    int id=life->id,tick=episode->tick,piece=episode->piece;
    assert(ll_shore_body(&prior,id,&before)&&before.scope.tick==tick-1&&!before.grip.activePair);
    assert(ll_shore_body(&sea,id,&after)&&after.scope.tick==tick&&after.grip.activePair==1);
    assert(after.grip.reed.slot==piece&&after.grip.reed.born==episode->born);
    // Native reach, parent's reach, then all eight nonzero instructions.
    for(int arm=0;arm<ARMS;arm++){
        Trial test=replay_arm(id,piece,arm);
        LLGrowthTip tip=test.tip;
        assert(test.selected==piece&&test.haul==LL_SHORE_HELD&&!test.owner&&test.centrePass);
        write_swap(swaps,id,piece,arm,test);
        if(!arm){
            activeContext=&frozen;
            Mote *a=actor(id);
            const LLFrond *p=s.materials.pieces+piece-1;
            assert(a&&a->birth==life->birth&&a->x==before.x&&a->y==before.y);
            assert(a->angle==after.angle&&s.tick==tick&&after.grip.grabOffset==test.offset);
            assert(legs(a)==4&&a->power==life->power&&a->reach==life->reach);
            assert(p->born==episode->born&&p->revision==episode->revision);
            LLFrond *loaded=sea.state.materials.pieces+piece-1;
            assert(after.grip.loadedX==loaded->x+cs(loaded->angle)*loaded->grabOffset);
            assert(after.grip.loadedY==loaded->y+sn(loaded->angle)*loaded->grabOffset);
            fprintf(poses,"%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,"
                "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,"
                "%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                tick,id,a->birth,life->adult,piece,p->born,p->revision,a->reach,a->power,
                before.x,before.y,before.angle,before.grip.handX,before.grip.handY,
                a->angle,age_stage(a),a->grip,tip.targetX,tip.targetY,
                p->x,p->y,p->angle,p->half,
                after.x,after.y,after.angle,after.grip.handX,after.grip.handY,after.grip.loadedX,after.grip.loadedY);
            activeContext=&sea;
            printf("71038 #%d t%d reed %d gap=%+.6f grip=%.8f carry=%.8f\n",
                id,tick,piece,test.gap,test.grip,test.carry);
        }
    }
}

static void follow(LLShoreTick *record,Life *life){
    for(int k=0;k<2;k++){
        Episode *e=life->start+k;
        if(!e->tick||e->release)continue;
        const LLShoreHaul *haul=NULL;
        const LLShoreEffort *bill=NULL;
        for(int j=0;j<record->hauls;j++)if(record->haul[j].holder==life->id)haul=record->haul+j;
        for(int j=0;j<record->efforts;j++)if(record->effort[j].id==life->id)bill=record->effort+j;
        assert(haul&&haul->reed.slot==e->piece&&haul->reed.born==e->born&&haul->pair==1);
        assert(bill&&bill->piece==e->piece&&bill->carry>0);
        e->grip+=bill->grip;
        e->carry+=bill->carry;
        if(haul->release==LL_SHORE_HELD){
            assert(haul->revision==e->revision&&actor(life->id)->holding==e->piece);
            continue;
        }
        assert(haul->release==LL_SHORE_RELEASE_GRIP&&s.tick>e->tick);
        assert(actor(life->id)&&!actor(life->id)->holding);
        e->release=s.tick;
        printf("Release #%d reed %d t%d cause=%d, cumulative grip=%.9f carry=%.9f\n",
            life->id,e->piece,e->release,haul->release,e->grip,e->carry);
    }
}

static void family(void){
    Life line[3]={{46},{51},{56}};
    FILE *poses=NULL,*swaps=NULL,*matches=NULL;
    assert(!fopen_s(&matches,"Matched.csv","w"));
    fputs("mode,d,result,tick,id,reed,born,revision,reach,swapReach,gap,swapGap,grip,carry,swapCarry,haul,swapHaul\n",matches);
    assert(!fopen_s(&poses,"Poses.csv","w")&&!fopen_s(&swaps,"Swaps.csv","w"));
    fputs("tick,id,birth,mature,reed,born,revision,reach,power,"
          "previousX,previousY,previousAngle,previousHandX,previousHandY,"
          "turnAngle,stage,pressure,tipX,tipY,reedX,reedY,reedAngle,half,"
          "afterX,afterY,afterAngle,afterHandX,afterHandY,loadedX,loadedY\n",poses);
    fputs("tick,id,reed,mode,reach,d,extension,radius,tipX,tipY,offset,gap,selected,haul,grip,carry,"
          "pressure,pressed,owner,centrePass\n",swaps);
    assert(ll_init_rules(&sea,71038,LL_RULE_WORKING_SHORE_V1));
    growth_reference(&sea,sizeof sea,0,NULL);
    int releases=0;
    while(s.tick<5507){
        LLShoreTick record;
        assert(ll_shore_step(&sea,&record)&&record.scope.complete&&s.epoch==1);
        check_examples(matches);
        releases=0;
        for(int i=0;i<3;i++){
            Life *life=line+i;
            for(int k=2;k<=4;k+=2)if(s.tick+1==expected[i][k])
                previous_turn(swaps,life->id,expected[i][k+1]);
            Mote *a=actor(life->id);
            if(a&&!life->birth){
                assert(a->birth==s.tick&&a->parent>0&&legs(a)==4&&!a->holding);
                life->birth=a->birth;
                life->adult=a->birth+maturity(a);
                life->reach=a->reach;
                life->power=a->power;
                if(i)assert(a->parent==line[i-1].id&&a->originReach==line[i-1].reach);
            }
            if(a&&a->holding){
                const LLFrond *p=s.materials.pieces+a->holding-1;
                Episode *e=life->start+(s.tick>=life->adult);
                if(!e->tick&&p->grabTick==s.tick){
                    assert(p->owner==life->id&&p->born==3852);
                    *e=(Episode){s.tick,a->holding,p->born,p->revision};
                    get_prior();
                    comparison(poses,swaps,life,e);
                }
            }
            follow(&record,life);
            releases+=!!life->start[0].release+!!life->start[1].release;
        }
    }
    assert(releases==5&&ll_valid(&sea));
    assert(!ferror(matches)&&!fclose(matches));
    totals();
    growth_reference(&sea,sizeof sea,s.tick,NULL);
    const int ends[][2]={{0,3932},{4017,4743},{5351,5507}};
    for(int i=0;i<3;i++){
        Life *a=line+i;
        const int *row=expected[i];
        assert(a->birth==row[0]&&a->adult==row[1]);
        for(int k=0;k<2;k++){
            assert(a->start[k].tick==row[2+2*k]&&a->start[k].piece==row[3+2*k]);
            assert(a->start[k].release==ends[i][k]);
        }
        if(i)assert(line[i-1].start[1].tick<a->birth);
    }
    assert(!ferror(poses)&&!ferror(swaps)&&!fclose(poses)&&!fclose(swaps));
    printf("PASS sea 71038, #46 -> #51 -> #56, five first grips through release, %u-byte match at t%d\n",
           ll_size(),s.tick);
}
