// Resume the same trusted in-memory checkpoint without any observer. The
// two lab banks are caller owned. Neither enters the physical world.
static Sample resumeCopy;
static int resumed,restoredPush,restoredReset;
static void check_resume(const Sample *expected){
    Sample *restored=&resumeCopy;
    meal_listen(NULL,NULL);
    memcpy(&lab,restored->counters,bank(restored->world.state.serial));
    assert(meal_step(&restored->world,&restored->state,&restored->events,&restored->shore));
    assert(!memcmp(&restored->world,&expected->world,sizeof restored->world));
    assert(!memcmp(&restored->state,&expected->state,sizeof restored->state));
    assert(!memcmp(&restored->events,&expected->events,sizeof restored->events));
    assert(!memcmp(&restored->shore,&expected->shore,sizeof restored->shore));
    assert(!memcmp(&lab,expected->counters,bank(expected->world.state.serial)));
    restoredReset+=restored->state.era>1 && restored->events.births>=30;
    restoredPush+=restored->events.pushes;
    resumed++;
    meal_listen(listen,seen);
}
static int replay_next(const Sample *sample,int tick){
    const World *w=&sample->world.state;
    return tick==1002 || tick==6412 || tick==9600 ||
           (!w->n && w->wipe==tick) || (tick>=4000 && w->materials.grips && tick%257==0);
}

static void reject_metadata(const Sample *valid){
    MealState changed=valid->state;
    int light=0;
    while(light<FOOD && changed.light[light].type!=1)light++;
    assert(light<FOOD);
    resumeCopy=*valid;
    for(int test=0;test<10;test++){
        changed=valid->state;
        switch(test){
        case 0:changed.version++;break;
        case 1:changed.run=0;break;
        case 2:changed.arm=-1;break;
        case 3:changed.era++;break;
        case 4:changed.rng++;break;
        case 5:changed.actor[0].id++;break;
        case 6:changed.actor[0].applied++;break;
        case 7:changed.book.table.profile[0].partA++;break;
        case 8:changed.light[light].item.generation++;break;
        case 9:changed.tick++;break;
        }
        unsigned digest=meal_hash(&changed);
        assert(digest!=meal_hash(&valid->state));
        assert(!meal_step(&resumeCopy.world,&changed,&resumeCopy.events,&resumeCopy.shore));
        assert(!resumeCopy.events.complete && !resumeCopy.shore.scope.complete);
        assert(meal_hash(&changed)==digest && !memcmp(&resumeCopy.world,&valid->world,sizeof valid->world));
    }
}

static void fixtures(void){
    Sample *probe=&resumeCopy;
    LLContext *world=&probe->world;
    MealState *state=&probe->state;
    MealTick *frame=&probe->events;
    configure("active");
    assert(meal_init(world,state,frame,71038,MEAL_STANDING,4));
    int positive=0,negative=0;
    for(int i=0;i<frame->births;i++){
        positive+=frame->birth[i].applied>0;
        negative+=frame->birth[i].applied<0;
    }
    assert(positive && negative && positive+negative==28);
    int altered=0;
    for(int i=0;i<96;i++){
        assert(meal_step(world,state,frame,&probe->shore));
        for(int j=0;j<frame->meals;j++){
            const MealBite *b=frame->meal+j;
            altered+=b->meal.energy.absorbed!=b->ordinaryAbsorbed;
        }
    }
    assert(altered);
    printf("PASS separate 71038 standing fixture, %d positive, %d negative founders, %d altered credits in 96 ticks\n",
           positive,negative,altered);

    // No special code for a third, nonconsecutive source. Invalid books
    // must fail before replacing the existing context or metadata.
    assert(meal_init_catalogue(world,state,frame,71038,MEAL_ACTIVE,5,&three));
    int extra=0;
    for(int i=0;i<frame->supplies;i++)extra+=frame->supply[i].light.item.tag.source==THIRD;
    assert(extra>0);
    unsigned keep=meal_hash(state);
    unsigned native=ll_hash(world);
    LLFoodCatalogue bad=three;
    bad.source[1].id=bad.source[0].id;
    assert(!meal_init_catalogue(world,state,frame,71038,MEAL_ACTIVE,6,&bad));
    assert(keep==meal_hash(state) && native==ll_hash(world));

    // Fill the remaining slots at a known location through the original
    // allocator. The three paused nudges exercise failed allocations,
    // removal and same-tick generation reuse, outside the free pilot.
    assert(meal_init_catalogue(world,state,frame,71038,MEAL_MARKER,7,&patches));
    meal_bind(state,frame,0);
    for(int i=58;i<FOOD;i++)spawnLight(1,900,600);
    assert(meal_finish(world,1) && frame->supplies==FOOD-58);
    assert(meal_nudge(world,state,frame,1,900,600) && frame->supplies==8);
    for(int i=0;i<8;i++){
        assert(frame->supply[i].kind==MEAL_REJECTED && frame->supply[i].type==1);
        assert(!frame->supply[i].light.item.tag.source && !frame->supply[i].light.item.slot);
    }
    assert(meal_nudge(world,state,frame,3,900,600) && frame->supplies>=FOOD-58);
    for(int i=0;i<frame->supplies;i++)assert(frame->supply[i].kind==MEAL_BLIGHT);
    assert(meal_nudge(world,state,frame,1,900,600) && frame->supplies==8);
    for(int i=0;i<8;i++){
        const MealSupply *row=frame->supply+i;
        assert(row->kind==MEAL_ARRIVED && row->light.item.generation==2);
        assert(row->light.item.born==0 && row->light.expires==1392);
    }
    assert(meal_compatible(world,state) && ll_valid(world));
    puts("PASS third source, rejected catalogue, full pool, bloom, blight and paused reuse");
}
