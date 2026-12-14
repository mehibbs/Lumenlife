static FILE *supplyTable;

static void open_tables(void){
    assert(!fopen_s(&history,"Stops.csv","wb"));
    fputs("seed,rules,tick,hash,tideHash,socialHash,ruleHash,bodyHash,lightHash,rng,epoch,population,"
          "births,deaths,serial,grips,singles,zeroMeals,moves,singleEnergy,food,giftEnergy,cost,signalCost,"
          "allGrip,allLoad,movement\n",history);
    assert(!fopen_s(&supplyTable,"Supply.csv","wb"));
    fputs("seed,attempts,rejected,arrived,expired,eaten,stock,pairAttempts,pairRejected,pearls,pairExpired,"
          "pairEaten,pairStock,pushes,moved,earlierEra,pairEnergy,remains,taken,drain\n",supplyTable);
    assert(!fopen_s(&report,"Pilot.csv","wb"));
    fputs("seed,arm,tick,hash,tide,blueprint,rng,metadata,firstPhysical,firstRandom,era,entries,changes,nonzero,"
          "solitary,expired,eaten,stock,pushes,moved,earlierEra,decisions,both,occluded,gain,loss,capped,zero,"
          "absorbed,movement,signal,grip,carry\n",report);
}
static void close_tables(void){
    assert(!ferror(history) && !fclose(history));
    assert(!ferror(supplyTable) && !fclose(supplyTable));
    assert(!ferror(report) && !fclose(report));
}

static void checkpoint(Sample *sample,int first,int random){
    const MealState *state=&sample->state;
    LLContext *world=&sample->world;
    assert(activeContext==world && ll_valid(world) && meal_compatible(world,state));
    const Audit *a=checks+state->arm;
    const Budget *light=a->lights+1,*pearl=a->lights+2;
    assert(light->arrived==light->eaten+light->expired+light->stock);
    assert(pearl->arrived==pearl->eaten+pearl->expired+pearl->stock);
    assert(state->serial==a->entries);
    unsigned blueprint;
    assert(ll_blueprint_hash(world,&blueprint));
    fprintf(report,"%u,%d,%d,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
            "%.9f,%.9f,%.9f,%.9f,%.9f\n",
            world->seed,state->arm,s.tick,ll_hash(world),ll_tide_hash(world),blueprint,s.rng,meal_hash(state),
            first,random,s.epoch,a->entries,a->changes,a->nonzero,light->arrived,light->expired,light->eaten,
            light->stock,a->pushes,a->moved,a->oldMeals,a->decisions,a->both,a->occluded,a->gain,a->loss,
            a->capped,a->zero,a->paid,a->movement,a->signal,a->grip,a->carry);
    if(state->arm!=MEAL_BALANCED)return;
    LLShoreHashes h;
    assert(ll_shore_hashes(world,&h));
    fprintf(history,"%u,110,%d,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
            "%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            world->seed,s.tick,ll_hash(world),ll_tide_hash(world),ll_social_hash(world),h.rules,h.body,h.lights,
            s.rng,s.epoch,s.n,s.births,s.deaths,s.serial,s.materials.grips,light->eaten,a->zero,a->pushes,
            a->paid,lab.solo+lab.paired,lab.given,lab.cost+lab.light,lab.light,a->grip,a->carry,lab.cost);
    if(s.tick==9600){
        fprintf(supplyTable,"%u,%d,0,%d,%d,%d,%d,%d,0,%d,%d,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f\n",
                world->seed,light->arrived,light->arrived,light->expired,light->eaten,light->stock,
                pearl->arrived,pearl->arrived,pearl->expired,pearl->eaten,pearl->stock,a->pushes,a->moved,
                a->oldMeals,lab.paired,lab.solo-a->paid,lab.taken,lab.drain);
    }
}
