// Constructed copies exercise rare boundaries. Supply counts start at the
// empty pool. All subsequent spawns, decay, feeding and debit use native code.
static void clear_pool(unsigned rule,int n){
    static unsigned run=100;
    start_watch(71001,rule,NULL,0,0);
    assert(ll_init_rules(&observed,71001,rule));
    start_watch(71001,rule,&three,++run,0);
    // The direct contact fixtures skip step(), which normally refreshes
    // this transient value before any nutrition or visibility calculation.
    night=darkness();
    s.n=n;s.wipe=10000;
    memset(s.lights,0,sizeof s.lights);
    memset(observed.shore.generation,0,sizeof observed.shore.generation);
    memset(s.life+n,0,(MAX-n)*sizeof(Mote));
    memset(observed.tide.bodies+n,0,(MAX-n)*sizeof(TideBody));
    memset(observed.shore.pair+n,0,MAX-n);
    for(int i=0;i<n;i++){
        Mote *a=s.life+i;
        a->x=200;a->y=200;a->energy=50;a->motor[2]=0;a->think=5000;
        watch_birth(a,NULL);
    }
    for(int i=0;i<HAB_COUNT;i++)s.fertility[i]=1;
    inventory();
}
static int put_light(int type,float x,float y){
    int before=audit.allocated[type];
    spawnLight(type,x,y);
    assert(audit.allocated[type]==before+1);
    return audit.last;
}
static void supply_cases(void){
    clear_pool(100,0);
    int i=put_light(1,100,100);
    LLFoodItem old=*live_item(i);
    for(int k=1;k<FOOD;k++)put_light(2,1200,900);
    assert(ll_nudge(&observed,3,100,100)&&!s.lights[i].type&&!audit.tag[i].era);
    assert(ll_nudge(&observed,1,100,100));
    LLFoodItem fresh=*live_item(i);
    assert(s.tick==0&&fresh.slot==old.slot&&fresh.born==old.born&&fresh.generation==old.generation+1);
    assert(!ll_food_resolve(&audit.book,&old,fresh.slot,fresh.born,fresh.generation,fresh.tag));
    assert(audit.attempts[1]==9&&audit.allocated[1]==2&&audit.removed[1][BLIGHTED]==1);
    plain=observed;
    assert(ll_nudge(&observed,1,100,100)); // accepted bloom, all eight placements failed
    assert(!memcmp(s.lights,plain.state.lights,sizeof s.lights)&&!memcmp(&observed.shore,&plain.shore,sizeof plain.shore));
    assert(!memcmp(&fresh,live_item(i),sizeof fresh)&&s.rng!=plain.state.rng);
    assert(audit.attempts[1]==17&&audit.allocated[1]==2);
    budget("paused-full");
    printf("PASS paused slot %u born %u generations %u/%u, 17 attempts, 2 successes, 15 rejected\n",
           fresh.slot,fresh.born,old.generation,fresh.generation);

    clear_pool(100,0);
    assert(ll_nudge(&observed,1,100,100)&&audit.allocated[1]==8);
    ll_step(&observed,2*HZ);
    // Three ordinary rain rolls in the first two seconds, plus one repeat bloom.
    assert(audit.allocated[1]+audit.allocated[2]==12&&s.lights[audit.last].birth==2*HZ);
    budget("bloom");

    // A fractional rain reserve that crosses one only with the extra
    // frontier supply. Both paths still share a single allocator.
    for(int landed=0;landed<=1;landed++){
        clear_pool(100,0);
        s.tick=4000;s.firstLand=landed?3200:0;s.rain=.86f;
        ll_step(&observed,1);
        assert(audit.attempts[1]+audit.attempts[2]==landed);
        budget(landed?"frontier-rain":"ordinary-rain");
    }

    clear_pool(100,0);
    s.tick=7;
    int light=put_light(1,200,200),pearl=put_light(2,200,200);
    s.tick=87*HZ-1;
    assert(s.lights[light].type==1);
    ll_step(&observed,1);
    assert(!s.lights[light].type&&s.lights[pearl].type==2&&audit.removed[1][EXPIRED]==1);
    s.tick=113*HZ-1;
    ll_step(&observed,1);
    assert(!s.lights[pearl].type&&audit.removed[2][EXPIRED]==1);
    budget("expiry");

    clear_pool(1,1);
    s.life[0].ageLimit=0;
    ll_step(&observed,1);
    assert(!s.n&&audit.allocated[1]==1&&!observed.tide.falls&&live_item(audit.last)->born==1);
    budget("classic-drop");

    clear_pool(100,1);
    int survivor=put_light(1,1500,900);
    LLFoodItem original=*live_item(survivor);
    s.life[0].ageLimit=0;
    ll_step(&observed,1);
    assert(!s.n&&audit.allocated[1]==1&&observed.tide.falls==1);
    ll_step(&observed,3*HZ-1);
    assert(!s.n&&s.epoch==1);
    int before=audit.attempts[1]+audit.attempts[2];
    ll_step(&observed,1);
    assert(s.epoch==2&&s.n==30&&audit.attempts[1]+audit.attempts[2]==before+58);
    assert(!memcmp(&original,live_item(survivor),sizeof original));
    Mote *founder=s.life;
    founder->x=1500;founder->y=900;
    int first=audit.count;
    senseGrid();contact(founder);
    assert(audit.count>first&&!s.lights[survivor].type);
    const LLFoodMeal *m=audit.meal+first;
    assert(!memcmp(&m->item,&original,sizeof original)&&m->item.tag.era==1&&m->contact.era==2);
    budget("replacement");
    printf("PASS initial supply, rain, bloom, expiry, classic drop, replacement #%u era %u ate era %u slot %u\n",
           m->contact.actor,m->contact.era,m->item.tag.era,m->item.slot);
}

// Contact with no preceding sensory decision or feeding command. Two mouths
// overlap, and the first consumer can have room for all, some, or none.
static void contact_cases(void){
    clear_pool(100,2);
    Mote *a=s.life,*b=s.life+1;
    tide_body(a)->genes[TIDE_FANG]=tide_body(a)->genes[TIDE_ROT]=.5f;
    const float start[]={50,120,122};
    for(int k=0;k<3;k++){
        int i=put_light(1,200,200);
        a->energy=start[k];
        float first=b->energy;
        a->demo=0;
        senseGrid();contact(a);contact(b);
        assert(!s.lights[i].type&&b->energy==first&&a->meals==k+1&&!b->meals&&audit.count==k+1);
        const LLFoodMeal *m=audit.meal+k;
        assert(m->contact.actor==a->id&&m->item.slot==i+1&&m->before==start[k]);
        assert(fabsf(m->energy.ordinary-10.135f)<.000002f&&m->energy.ordinary==m->energy.offered);
        assert(m->energy.absorbed==(k==0?m->energy.offered:k==1?2.f:0.f));
        assert(fabsf(m->habitatDebit-.12f)<.000001f);
        assert(k<2?a->demo==2*HZ:a->demo==0);
        printf("  start %.0f, gross %.0f, ceiling %.3f, offered %.3f, absorbed %.3f, saturation %.3f, unconverted %.3f, debit %.3f\n",
               m->before,m->energy.gross,m->energy.ceiling,m->energy.offered,m->energy.absorbed,
               m->energy.saturation,m->energy.unconverted,m->habitatDebit);
    }
    assert(audit.zero==1&&!audit.decisions&&!audit.cue.decision.world.version);
    budget("automatic");
    for(int landed=0;landed<=1;landed++){
        clear_pool(100,1);
        s.tick=4000;s.firstLand=landed?3200:0;night=darkness();
        memset(topo,coast()+40,sizeof topo);
        put_light(1,a->x,a->y);
        senseGrid();contact(a);
        assert(audit.count==1&&audit.meal->energy.gross==(landed?15:13));
        assert(audit.meal->energy.base==audit.meal->energy.gross*.94f);
        budget(landed?"frontier-land":"ordinary-land");
    }
    clear_pool(100,2);
    int pearl=put_light(2,200,200);
    b->energy=0;
    senseGrid();contact(a);
    assert(s.lights[pearl].type==2&&!s.joins&&a->energy==50);
    b->energy=50;
    contact(a);
    assert(!s.lights[pearl].type&&s.joins==1&&a->energy>50&&b->energy>50);
    assert(!audit.all.arrivals&&!audit.count&&!a->meals&&!b->meals);
    a->motor[2]=-1;meet(a,b);
    assert(s.gifts==1);
    a->cool=b->guard=0;a->motor[2]=1;meet(a,b);
    assert(s.raids==1&&tide_body(a)->stolen>0);
    tide_death(b);
    assert(observed.tide.falls==1);
    tide_scavenge(a,rBody(a));
    assert(!observed.tide.falls&&tide_body(a)->recycled>0&&!audit.count);
    budget("other-intake");
    puts("PASS automatic first mouth, one debit at saturation, pearls, gifts, drains and remains separate");
}

static void sweep_case(void){
    clear_pool(100,1);
    s.tick=4000;s.firstLand=3700;night=darkness();
    int i=put_light(1,224.5f,200);
    LLFoodItem original=*live_item(i);
    Light *p=s.lights+i;
    // The native solver vetoes a nutrition-band crossing. Use the same
    // stroke on flat relief to cross a bilinear fertility footprint seam.
    memset(topo,coast()-27,sizeof topo);
    topo[20*GW+23]=(byte)(coast()-22);
    LLReedSweep sweep={s.tick,1,REED_HELD,20,8,{224.5f,200,0,3020,1},{227.5f,200,0,3020,1}};
    LLReedScene scene={s.tick,lightHead,lightNext,activeContext,shore_light,shore_height};
    LLReedStats stats;
    LLReedMove move;
    senseGrid();
    assert(!reed_contacts(&sweep,1,&scene,&move,1,&stats)&&stats.blocked==1);
    memset(topo,coast()-25,sizeof topo);
    assert(reed_contacts(&sweep,1,&scene,&move,1,&stats)==1);
    assert(move.light==i+1&&move.birth==p->birth&&move.generation==original.generation);
    assert(move.expires==(p->birth/HZ+87)*HZ&&move.x0<225&&move.x1>225);
    p->x=move.x1;p->y=move.y1;
    assert(!memcmp(&original,live_item(i),sizeof original)&&!audit.count);
    // Let a later waterline change the value. Deplete the new footprint
    // exactly once and never charge the old one.
    s.tick+=10*HZ;night=darkness();
    assert(reed_band(elevation(p->x,p->y)-coast())==2);
    float before[HAB_COUNT],expected[HAB_COUNT];
    memcpy(before,s.fertility,sizeof before);
    habitat_used(p->x,p->y,1);
    memcpy(expected,s.fertility,sizeof expected);
    memcpy(s.fertility,before,sizeof before);
    habitat_used(original.originX,original.originY,1);
    assert(memcmp(expected,s.fertility,sizeof expected));
    memcpy(s.fertility,before,sizeof before);
    Mote *a=s.life;
    a->x=p->x;a->y=p->y;
    senseGrid();contact(a);
    const LLFoodMeal *m=audit.meal;
    assert(audit.count==1&&!memcmp(&m->item,&original,sizeof original)&&m->x==move.x1);
    assert(m->energy.base==10.f*1.16f&&!memcmp(expected,s.fertility,sizeof expected));
    budget("swept");
    printf("PASS band crossing veto, allowed push %.1f to %.1f, expires %d, new habitat base %.3f\n",
           move.x0,move.x1,move.expires,m->energy.base);
}

// C writes a bounded fixture for the C++ reader. Select the first occupied
// third-source slot on a fixed grid. No additional supply on a miss.
static void archive_case(void){
    clear_pool(100,2);
    Mote *a=s.life,*b=s.life+1;
    float input[F]={0};
    senseGrid();sense(a,input);
    assert(audit.cue.state==LL_FOOD_ABSENT);
    for(int j=0;j<32;j++)put_light(1,100.f+200*(j%8),100.f+200*(j/8));
    int i=0;
    while(i<FOOD&&audit.tag[i].source!=THIRD)i++;
    assert(i<FOOD);
    Light *p=s.lights+i;
    a->x=p->x-2;a->y=p->y;
    b->x=a->x;b->y=a->y;
    tide_death(b);
    senseGrid();sense(a,input);
    assert(audit.cue.state==LL_FOOD_REMAINS&&audit.cue.nearest.slot==i+1&&audit.occluded==1);
    tide_clear(0);
    memset(input,0,sizeof input);sense(a,input);
    LLFoodCue cue=audit.cue;
    assert(cue.state==LL_FOOD_MASKED&&cue.attenuation>0&&cue.signal==0&&cue.nearest.slot==i+1);
    contact(a);
    assert(audit.count==1&&!memcmp(&cue.nearest,&audit.meal[0].item,sizeof cue.nearest));
    assert(audit.meal[0].energy.base==10);
    FoodArchive record={audit.book,cue,audit.meal[0]};
    FILE *file=NULL;
    assert(!fopen_s(&file,"Receipt.bin","wb"));
    assert(fwrite(&record,sizeof record,1,file)==1&&!fclose(file));
    budget("archive");
    puts("PASS missing cue, hidden label, remains overriding a light and native third-source meal");
}
