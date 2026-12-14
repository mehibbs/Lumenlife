// Hand-built receipts only. No world is initialised or advanced here.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>
#define LL_LAB 1
#include <Bridge/LumenCore.c>
#include <Tests/MealCore/MealRecords.h>
#define REQUIRE assert
#include "Ledger.h"
#include "Intake.h"

static Record trial;
static MealSupply arrival(int born,int generation,int type){
    MealSupply test={0};
    test.kind=MEAL_ARRIVED;
    test.type=test.light.type=type;
    test.tick=born;
    test.era=1;
    LLFoodItem *item=&test.light.item;
    item->slot=2;
    item->generation=generation;
    item->tag.era=1;
    item->born=born;
    test.light.expires=(born/16+(type==2?113:87))*16;
    if(type==1){
        LLFoodBook book;
        REQUIRE(ll_food_open(&book,trial.seed,110,&mixed));
        REQUIRE(ll_food_assign(&book,1,2,born,generation,0,0,item));
    }
    return test;
}
int main(void){
    trial.seed=71001;
    trial.arm=MEAL_ACTIVE;
    MealBirth founder={0};
    founder.id=founder.origin=1;
    founder.era=1;
    REQUIRE(ll_food_birth(&founder.gene,112001,trial.seed,1,0,1,0,0));
    read_admission(&trial,&founder,0);
    MealBirth bud={0};
    bud.id=2;
    bud.parent=bud.parentOrigin=bud.era=1;
    bud.birth=bud.entry=1;
    REQUIRE(ll_food_birth(&bud.gene,112001,trial.seed,1,1,2,0,0));
    bud.applied=bud.gene.units;
    bud.origin=bud.applied?2:1;
    read_admission(&trial,&bud,1);
    MealSupply test=arrival(1,1,1);
    read_supply(&trial,&test,1);
    MealPush push={0};
    push.tick=10;
    push.item=test.light.item;
    push.effect.light=(LLShoreLight){2,1,1};
    push.effect.toX=1;
    read_push(&trial,&push,10);
    test.light.x=1;
    test.light.pushes=1;
    test.kind=MEAL_EXPIRED;
    test.tick=test.light.expires;
    read_supply(&trial,&test,test.tick);
    int initial=trial.items[1].kind;
    REQUIRE(trial.budgets[initial].expiredMoved==1&&!trial.current[1]);
    test=arrival(1500,2,2);
    read_supply(&trial,&test,1500);
    test.tick=1510;
    test.kind=MEAL_EATEN;
    test.actor=2;
    read_supply(&trial,&test,1510);
    REQUIRE(trial.budgets[PEARL].eaten==1);
    test=arrival(1600,3,1);
    read_supply(&trial,&test,1600);
    founder.id=founder.origin=3;
    founder.birth=1599;
    founder.entry=1700;
    founder.era=2;
    REQUIRE(ll_food_birth(&founder.gene,112001,trial.seed,2,0,3,0,0));
    read_admission(&trial,&founder,1700);
    MealBite bite={0};
    bite.origin=3;
    LLFoodMeal *m=&bite.meal;
    m->contact.world.seed=trial.seed;
    m->item=test.light.item;
    m->contact.actor=3;
    m->contact.era=2;
    m->contact.birth=1599;
    m->contact.tick=1700;
    m->before=m->after=122;
    float ordinary=10*1.21f;
    REQUIRE(ll_food_account(&m->energy,10,10,ordinary,ordinary,ordinary,0));
    read_bite(&trial,&bite,1700,1);
    test.era=2;
    test.actor=3;
    test.kind=MEAL_EATEN;
    test.tick=1700;
    read_supply(&trial,&test,1700);
    Budget *budget=&trial.budgets[trial.items[3].kind];
    REQUIRE(budget->earlierEra==1&&budget->capped==1&&budget->zero==1);
    MealSupply rejected={0};
    rejected.kind=MEAL_REJECTED;
    rejected.type=1;
    rejected.tick=1701;
    read_supply(&trial,&rejected,1701);
    REQUIRE(trial.totals.rejected[1]==1&&trial.totals.arrivals==3);
    for(int units=-8;units<=8;units++)for(int profile=0;profile<=1;profile++){
        float offer=0;
        REQUIRE(ll_food_offer(&offer,112001,10,9,profile?100:900,units,.5f));
        REQUIRE(offer==converted(10,9,units,profile));
        REQUIRE(capped(offer,120)==2&&capped(offer,122)==0);
    }
    puts("Verified constructed supplies, replacement, expiry, rejection and capped meals");
    return 0;
}
