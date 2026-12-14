// Independent reading of conversion and saturation. Keep the order of
// single-precision operations used by gain, including subtraction at 122.
static float capped(float offer,float before){
    float headroom=122.f-before;
    if(headroom<=0)return 0;
    return headroom<offer?headroom:offer;
}
static float converted(float base,float ordinary,int units,int kind){
    if(!units)return ordinary;
    float room=base*1.21f-ordinary;
    if(ordinary<room)room=ordinary;
    return ordinary+.5f*room*(units/8.f)*(kind?-.8f:.8f);
}
static void read_bite(Record *r,const MealBite *bite,int now,int ordinal){
    const LLFoodMeal *meal=&bite->meal;
    const LLFoodEvent *e=&meal->contact;
    const LLFoodEnergy *amount=&meal->energy;
    REQUIRE((int)e->tick==now&&e->world.seed==r->seed);
    Individual *a=live_actor(r,e->actor,e->era,e->birth);
    REQUIRE(!a->parent||a->entry<now);
    REQUIRE(meal->item.slot>=1&&meal->item.slot<=MEAL_SLOTS);
    int number=r->latest[meal->item.slot-1];
    Placed *p=&r->items[number];
    REQUIRE(number&&p->type==1&&p->expires>now);
    REQUIRE(!memcmp(&meal->item,&p->identity,sizeof p->identity));
    REQUIRE(p->x==meal->x&&p->y==meal->y&&p->pushes==bite->pushes);
    int units=r->arm==MEAL_ACTIVE?a->units:0;
    REQUIRE(bite->applied==units);
    REQUIRE(bite->units==a->units&&bite->origin==a->origin);
    int kind=p->kind;
    REQUIRE(kind>=0&&kind<PROFILES);
    REQUIRE(amount->gross==10||amount->gross==13||amount->gross==15);
    REQUIRE(amount->base>0&&amount->base<=15*1.24f);
    if(activeContext==&r->world){
        float elevationHere=elevation(meal->x,meal->y)-coast();
        float gross=elevationHere>0?(frontier()?15.f:13.f):10.f;
        float factor=elevationHere< -24?1+.24f*night:elevationHere<=8?1.16f:elevationHere<=32?1.09f:.94f;
        REQUIRE(amount->gross==gross&&amount->base==gross*factor);
    }
    float ordinary=amount->base*(1.21f-.31f*bite->fang-.083f*bite->rot);
    float ceiling=amount->base*1.21f;
    float offered=converted(amount->base,ordinary,units,kind);
    float neutral=capped(ordinary,meal->before);
    float kept=capped(offered,meal->before);
    float exchange=converted(amount->base,ordinary,units,1-kind);
    REQUIRE(exchange==converted(amount->base,ordinary,-units,kind));
    REQUIRE(fabs((double)exchange+offered-2.*ordinary)<=.00001);
    REQUIRE(amount->ordinary==ordinary&&amount->ceiling==ceiling&&amount->offered==offered);
    REQUIRE(bite->ordinaryAbsorbed==neutral&&amount->absorbed==kept);
    REQUIRE(amount->saturation==offered-kept&&amount->unconverted==ceiling-offered);
    REQUIRE(meal->before<=122&&meal->after==meal->before+kept);
    REQUIRE(meal->habitatDebit>=0&&meal->habitatDebit<=.12001);
    a->contacts[kind]++;
    a->paid[kind]+=kept>0;
    a->income[kind]+=kept;
    a->gained+=kept>neutral;
    a->lost+=kept<neutral;
    Budget *b=&r->budgets[kind];
    b->positive+=kept>neutral;
    b->negative+=kept<neutral;
    b->same+=kept==neutral;
    b->masked+=kept==neutral&&offered!=ordinary;
    b->zero+=kept==0;
    b->capped+=kept<offered;
    b->gross+=amount->gross;
    b->base+=amount->base;
    b->ceiling+=ceiling;
    b->ordinary+=ordinary;
    b->offered+=offered;
    b->absorbed+=kept;
    b->saturation+=amount->saturation;
    b->unused+=amount->unconverted;
    b->debit+=meal->habitatDebit;
    b->neutral+=neutral;
    r->totals.contacts++;
    r->totals.zero+=kept==0;
    r->totals.solitary+=kept;
    if(r->meals)fprintf(r->meals,
        "%d,%d,%u,%u,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        now,ordinal,e->era,e->actor,e->birth,number,p->pushes,units,meal->x,meal->y,meal->before,
        bite->fang,bite->rot,amount->gross,amount->base,ordinary,neutral,offered,kept,
        amount->saturation,amount->unconverted,meal->habitatDebit);
}
