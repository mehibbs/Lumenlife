// Charge through the native move and effort ledger, with shade suppressed.
// At these heights the extra dry-land term is zero even after translation.
typedef struct {
    float travel,cost,grip,carry,offset,turn;
} Stroke;

static Stroke stroke(FILE *out,int pairs,int stage,int ground,int side,int load,float d){
    Mote *a=arrange(pairs,stage,d);
    int rise=ground==3?4:ground==4?-4:0;
    int height=ground==0?-24:ground==1?0:22;
    for(int row=56;row<=64;row++)for(int col=86;col<=94;col++)
        topo[row*GW+col]=(byte)(coast()+height+rise*(col-90));
    float dry=dryArea(a);
    assert(ground==0?dry==0:ground==1?dry==.5f:dry==1);
    a->walking=ground>=2;a->stance=dry;
    // All instructions see the same shaft. The extra shafts touch its
    // left end and act through existing links. They remain competitors.
    LLGrowthTip neutral=develop(a,a->reach,0);
    LLFrond *p=s.materials.pieces;
    *p=reed(neutral.targetX-4,a->y+4*side,0);
    p->half=load==3?27:14;
    p->width=load==3?10:6;
    int links=load==3?3:load==2?1:0;
    s.materials.count=1+links;
    s.materials.joins=s.materials.links=links;
    for(int j=1;j<=links;j++){
        p[j]=reed(p->x-p->half,p->y+side*4.f*(j-1),PI*.5f);
        p->links[j-1]=j+1;p[j].links[0]=1;
    }
    if(load<=0)p->x+=240;
    if(load<0)s.materials.controls|=MAT_NO_GRIP;
    materials_begin();
    static LLShoreTick ledger;
    ledger.efforts=0;shoreRecord=&ledger;
    move(a);
    shoreRecord=NULL;
    assert(a->holding==(load>0)&&a->energy==64.f+a->reward);
    assert(a->angle==0&&a->grip==.8f&&a->motor[1]==.5f&&a->y==600);
    assert(ledger.efforts==1);
    LLShoreEffort e=ledger.effort[0];
    if(load<0)assert(!e.grip&&!e.carry);
    else checked_effort(&ledger,a,a->holding);
    Stroke r={a->x-900,-a->reward,e.grip,e.carry,p->grabOffset};
    float strain2=0,displacement=0;
    if(a->holding){
        LLGrowthTip target=hand(a);
        strain2=sq(target.targetX-p->x-p->grabOffset*cs(p->angle))+sq(target.targetY-p->y);
        float x=p->x,y=p->y;
        mat_finish();
        assert(a->holding==1&&mat_degree(p)==links&&materials_valid());
        r.turn=p->torque;
        displacement=sqrtf(sq(p->x-x)+sq(p->y-y));
        assert(displacement>0&&strain2>0&&side*r.turn<0);
    }
    fprintf(out,"%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
        pairs,stage,ground,side,load,d,dry,r.travel,r.cost,r.grip,r.carry,r.offset,strain2,r.turn,displacement);
    return r;
}

static void moving(void){
    FILE *out=NULL;
    assert(!fopen_s(&out,"Loads.csv","w"));
    fputs("pairs,halfStages,ground,side,load,d,dry,travel,cost,grip,carry,offset,strain2,torque,reedTravel\n",out);
    for(int n=2;n<=4;n++)for(int stage=1;stage<=2;stage++)for(int ground=0;ground<=4;ground++){
        Stroke base=stroke(out,n,stage,ground,1,-1,0);
        float last=base.travel;
        for(int load=0;load<=3;load++){
            Stroke first={0};
            for(int step=-4;step<=4;step++){
                Stroke a=stroke(out,n,stage,ground,1,load,step/32.f);
                Stroke b=stroke(out,n,stage,ground,-1,load,step/32.f);
                assert(a.turn==-b.turn&&a.travel==b.travel&&a.cost==b.cost&&a.offset==b.offset);
                assert(a.cost==base.cost+(a.grip+a.carry));
                if(step==-4)first=a;
                assert(a.travel==first.travel&&a.cost==first.cost&&a.grip==first.grip&&a.carry==first.carry);
                if(load&&step==4)assert(a.offset>first.offset&&a.turn<first.turn);
            }
            assert(load?first.travel<last:first.travel==last);
            last=first.travel;
        }
    }
    assert(!ferror(out)&&!fclose(out));
    puts("PASS matched movement, water, waterline, level and both grades, 0/1/3 links, single energy and reward debit");
}

// Pin the body at rest. A fixed-age juvenile and an adult start exactly
// on the shaft. In the growing case the target can pull the shaft along
// its axis. Measure scheduled material effort separately from movement.
static float pinned(FILE *out,int stage,int grow,int cycle,float d){
    Mote *a=arrange(3,stage,d);
    LLGrowthTip start=hand(a);
    LLFrond *p=s.materials.pieces;
    *p=reed(start.targetX,start.targetY,0);
    double grip=0,carry=0;
    float peak=0;
    int ticks=grow?maturity(a)/2+64:32;
    static LLShoreTick ledger;
    for(int j=0;j<ticks;j++){
        if(j&&grow)++s.tick;
        materials_begin();
        int release=cycle&&(j&1);
        a->grip=release?-.2f:.8f;
        assert(materials_drag(a)<1&&a->holding==1);
        ledger.efforts=0;shoreRecord=&ledger;
        float effort=materials_cost(a,0);
        shoreRecord=NULL;
        const LLShoreEffort *bill=checked_effort(&ledger,a,1);
        assert(ledger.efforts==1&&effort==bill->grip+bill->carry&&bill->carry>0);
        grip+=bill->grip;carry+=bill->carry;
        float residual=hand(a).targetX-p->x-p->grabOffset*cs(p->angle);
        peak=mx(peak,fabsf(residual));
        mat_finish();
        assert(a->x==900&&a->y==600&&!a->vx&&!a->vy);
        assert(p->y==start.targetY&&!p->torque&&!p->slipY&&!!a->holding==!release);
        if(release)assert(!p->owner&&!p->slipX);
        if(!grow)assert(p->x==start.targetX&&!p->slipX);
    }
    float excursion=hand(a).targetX-start.targetX,displacement=p->x-start.targetX;
    assert(!s.materials.placements&&!s.materials.moves&&grip>0&&carry>0);
    assert(s.materials.grips==(cycle?(ticks+1)/2:1));
    if(grow){
        assert(excursion>0&&peak>0&&displacement>=0&&displacement<=excursion+.001f);
        if(!cycle)assert(fabsf(displacement-excursion)<.001f);
    }else assert(!excursion&&!peak&&!displacement);
    fprintf(out,"%d,%d,%d,%.9g,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g\n",
            stage,grow,cycle,d,ticks,s.materials.grips,excursion,displacement,peak,grip,carry);
    return displacement;
}

static void stationary(void){
    FILE *out=NULL;
    assert(!fopen_s(&out,"Stationary.csv","w"));
    fputs("halfStages,aging,cycling,d,steps,grabs,tipTravel,reedTravel,peakExtensionError,grip,carry\n",out);
    float travel[3]={0};
    for(int i=0;i<3;i++){
        float d=(i-1)*.125f;
        for(int stage=1;stage<=2;stage++)for(int cycle=0;cycle<=1;cycle++)pinned(out,stage,0,cycle,d);
        travel[i]=pinned(out,1,1,0,d);
        float pulses=pinned(out,1,1,1,d);
        assert(pulses<=travel[i]);
    }
    assert(travel[0]<travel[1]&&travel[1]<travel[2]);
    assert(!ferror(out)&&!fclose(out));
    printf("PASS fixed-stage rest and charged recapture, growing target pulled shaft %.6f / %.6f / %.6f\n",
        travel[0],travel[1],travel[2]);
}
