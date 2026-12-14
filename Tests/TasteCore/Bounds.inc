// Constructed operations outside the pilot accounting. Keep the real
// gain, death, compaction, replacement, nudge and supply paths.
static void replacement(void){
    assert(ll_init_rules(&live,71013,LL_RULE_TASTE));
    for(int i=0;i<live.state.n;i++)live.state.life[i].ageLimit=0;
    ll_step(&live,1);
    assert(ll_valid(&live)&&!live.state.n&&live.state.wipe==49);
    assert(ll_taste_frame(&live,&frame)&&!frame.count&&frame.epoch==1);
    resumed=live;
    ll_step(&live,48);
    for(int i=0;i<48;i++)assert(ll_taste_step(&resumed,&tape,NULL)&&tape.scope.complete);
    assert(!memcmp(&live,&resumed,sizeof live)&&ll_valid(&live));
    assert(ll_taste_frame(&live,&frame)&&frame.epoch==2&&frame.count==30);
    int old=0,fresh=0;
    for(int i=0;i<frame.numFood;i++){
        const LLTasteFood *p=frame.food+i;
        if(!p->profile)continue;
        old+=p->era==1;
        fresh+=p->era==2;
    }
    for(int i=0;i<frame.count;i++){
        const LLTasteActor *a=frame.actors+i;
        assert(a->id>30&&!a->units&&!a->parentUnits);
    }
    assert(old&&fresh);
    printf("PASS replacement at 49 with %d older and %d new solitary lights\n",old,fresh);
}

static void reuse(void){
    assert(ll_init_rules(&live,71038,LL_RULE_TASTE));
    for(int i=58;i<FOOD;i++)spawnLight(1,900,600);
    assert(ll_valid(&live)&&ll_taste_frame(&live,&frame)&&frame.numFood==FOOD);
    uint prior=0,after=0;
    assert(ll_taste_hash(&live,&prior));
    spawnLight(1,900,600);
    assert(ll_taste_hash(&live,&after)&&after==prior);
    assert(ll_nudge(&live,3,900,600)&&ll_valid(&live));
    assert(ll_taste_frame(&live,&frame)&&frame.numFood<=58);
    int survivors=frame.numFood;
    resumed=live;
    assert(ll_nudge(&live,1,900,600)&&ll_valid(&live));
    assert(ll_nudge(&resumed,1,900,600)&&!memcmp(&live,&resumed,sizeof live));
    assert(ll_taste_frame(&live,&frame)&&frame.numFood==survivors+8);
    int reused=0;
    for(int i=0;i<frame.numFood;i++){
        const LLTasteFood *p=frame.food+i;
        assert(!p->born&&p->era==1);
        if(p->generation==2){
            assert(p->profile&&p->source);
            reused++;
        }
    }
    assert(reused==8);
    puts("PASS full pool rejection, paused blight, bloom and same-tick generation reuse");
}

static void last_meal(void){
    assert(ll_init_rules(&live,71038,LL_RULE_TASTE));
    ll_step(&live,1001);
    int index=0;
    while(index<live.state.n&&live.state.life[index].id!=32)index++;
    assert(index<live.state.n-1);
    live.state.life[index].ageLimit=0;
    const LLTasteActor moved=live.social.taste.actors[live.state.n-1];
    assert(ll_taste_step(&live,&tape,&nativeShore)&&tape.scope.complete);
    assert(tape.meals>0&&tape.meal[0].id==32&&tape.meal[0].absorbed>0);
    assert(ll_valid(&live)&&ll_taste_frame(&live,&frame)&&frame.tick==1002);
    assert(frame.actors[index].id==moved.id&&frame.actors[index].units==moved.units);
    for(int i=0;i<frame.count;i++)assert(frame.actors[i].id!=32);
    puts("PASS credit before death, retained tape and compacted living slots");
}

static void rejected(void){
    uint check=1;
    resumed=live;
    assert(!ll_valid(&live)&&!ll_taste_hash(&live,&check)&&check==0);
    assert(!ll_taste_step(&live,&tape,&nativeShore)&&!tape.scope.complete&&!nativeShore.scope.complete);
    ll_step(&live,1);
    assert(!memcmp(&live,&resumed,sizeof live));
}
static void corruption(void){
    assert(ll_init_rules(&reference,71001,LL_RULE_TASTE));
    int light=0;
    while(light<FOOD&&reference.state.lights[light].type!=1)light++;
    assert(light<FOOD);
    for(int test=0;test<14;test++){
        live=reference;
        TasteState *state=&live.social.taste;
        LLTasteActor *actor=state->actors;
        LLFoodTag *tag=state->tags+light;
        switch(test){
        case 0:state->version++;break;
        case 1:state->book.table.profile[0].partA--;break;
        case 2:actor->id++;break;
        case 3:actor->parentUnits=1;break;
        case 4:actor->units=-1;break;
        case 5:actor->flecks++;break;
        case 6:actor->grainEnergy=NAN;break;
        case 7:state->actors[MAX-1].birth=-1;break;
        case 8:tag->era++;break;
        case 9:tag->source=0;break;
        case 10:tag->profile=0;break;
        case 11:live.social.enabled=1;break;
        case 12:live.shore.rules=110;break;
        case 13:
            tag->source=tag->source==WEST?EAST:WEST;
            tag->profile=tag->profile==FLECK?GRAIN:FLECK;
            break;
        }
        rejected();
    }
    assert(ll_init_rules(&live,71001,LL_RULE_BLUEPRINT));
    byte *storage=(byte*)&live.social+offsetof(SocialState,bodies);
    storage[sizeof(TasteState)-1]=1;
    rejected();
    assert(!ll_taste_frame(NULL,&frame)&&!frame.version);
    assert(!ll_taste_hash(&live,NULL)&&!ll_taste_frame(&live,NULL));
    puts("PASS 15 rejected taste, binding, social overlap and disabled-state corruptions");
}
