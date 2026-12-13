// Additional contact diagnostic. Compare with the two cheap observations
// that can make imminent contact look predictable even without a forecast.
static FILE *issued,*revealed,*contacts;
static Error contactTotals[HORIZONS][4][2];
static int selected(int id,int tick){
    // Selected illustrations. Include both worlds for the same (tick,id).
    return activeContext->seed==709&&
        (((id==1||id==2)&&tick>=1710&&tick<=1760)||(id==27&&tick<=30)||
         ((id==21||id==13)&&tick>=1408&&tick<=1530));
}
static void contact_issue(int id,const Personal *p,Ticket *t,int h,int closeNow){
    const Table *table=p->model.at+h;
    int recent=p->lastTouch>0&&p->lastTouch>=s.tick-delay[h];
    int index=t->situation[h]=2*closeNow+recent;
    const Average *simple=&p->simple[h][index];
    t->simple[h]=smooth(simple->sum,simple->n,table->contact.sum,table->contact.n);
    if(!issued||!selected(id,s.tick))return;
    const Average *cell=&table->bumps[t->placement[h].body];
    int social=activeContext->social.enabled;
    const Estimate *est=t->guess[h];
    fprintf(issued,"score-709-%d,709,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.0f,%d,%.0f,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        social,social,s.epoch,id,t->ordinal,s.tick,delay[h],closeNow,recent,t->placement[h].body,
        cell->n,cell->sum,table->contact.n,table->contact.sum,
        est[ONLINE].y[CONTACT],est[POOLED].y[CONTACT],est[PERMUTED].y[CONTACT],
        est[NEUTRAL].y[CONTACT],est[LOCKED_MODEL].y[CONTACT],t->simple[h],
        est[ONLINE].y[HIT],est[ONLINE].y[FOOD_GAIN],est[ONLINE].y[RANGE],est[ONLINE].y[ENERGY]);
}
static void contact_result(const Ticket *t,int h,Estimate y,int id,int died){
    if(t->tick+delay[h]>DURATION)return;
    if(t->ordinal>WARMUP){
        Error *e=contactTotals[h][t->situation[h]];
        record_error(e,t->guess[h][ONLINE].y[CONTACT],y.y[CONTACT]);
        record_error(e+1,t->simple[h],y.y[CONTACT]);
    }
    if(!revealed||!selected(id,t->tick))return;
    int social=activeContext->social.enabled;
    fprintf(revealed,"score-709-%d,709,%d,%d,%d,%d,%d,%d,%d,%.0f,%.0f,%.9g,",social,social,s.epoch,id,
        t->tick,delay[h],s.tick,died,y.y[CONTACT],y.y[HIT],y.y[FOOD_GAIN]);
    if(died)fprintf(revealed,"NA");
    else fprintf(revealed,"%.9g",y.y[RANGE]);
    fprintf(revealed,",%.9g\n",y.y[ENERGY]);
}
static void write_contacts(unsigned seed,int social){
    for(int h=0;h<HORIZONS;h++)for(int j=0;j<4;j++){
        const Error *e=contactTotals[h][j];
        assert(e->n==e[1].n);
        fprintf(contacts,"%u,%d,%d,%d,%d,%d,%.0f,%.12g,%.12g,%.12g,%.12g\n",seed,social,delay[h],j/2,j%2,e->n,
            e->truth,e->estimate,e[1].estimate,e->squared,e[1].squared);
    }
}
static void open_contacts(void){
    issued=output("Issued.csv");revealed=output("Revealed.csv");contacts=output("Contacts.csv");
    fprintf(issued,"run,seed,social,epoch,id,ordinal,issue,ticks,closeNow,recent,bin,binN,binTouches,priorN,priorTouches,contact,pooled,shuffled,neutral,fixed,simple,hit,food,range,energy\n");
    fprintf(revealed,"run,seed,social,epoch,id,issue,ticks,revealed,died,actualContact,actualHit,actualFood,actualRange,actualEnergy\n");
    fprintf(contacts,"seed,social,ticks,closeNow,recent,n,hits,forecast,simple,forecastSquared,simpleSquared\n");
}
static void close_contacts(void){
    assert(!fclose(issued)&&!fclose(revealed)&&!fclose(contacts));
}
