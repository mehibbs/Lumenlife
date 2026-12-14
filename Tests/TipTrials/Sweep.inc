static FILE *results;
static void open_results(int reserved){
    results=table(reserved?"Reserved.csv":"Trials.csv",
        "group,case,side,arm,spread,units,reach,pressure,winner,primary,held,secondary,"
        "release,radii,error,grip,carry,shares,pass\n");
}

static Outcome run_form(const Input *r,const LLFrond *pieces,int count,int group,Form form){
    Outcome o=group==FREE?free_motion(r,pieces,count,form):held_motion(r,pieces,count,form,0);
    static const char *groups[]={"held","free","fixed","reserved"};
    static const char *modes[]={"split","equal","half"};
    const char *name=form.tips==1?"single":!form.spread?"coincident":modes[form.mode];
    fprintf(results,"%s,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.17g,%.17g,%.17g,%.17g,%.9g,%d\n",
        groups[group],r->number,r->side,name,form.spread,form.units,form.reach,form.pressure,
        o.anchor.slot,o.anchor.key,o.held,o.second,o.release,o.distance,o.error,o.grip,o.carry,o.shares,o.pass);
    return o;
}

static void export_turn(const Input *r,const LLFrond *pieces,int n,int spread){
    begin_case(r,spread);
    static const char *names[]={"Split","Single","Equal force","Half force"};
    for(int i=0;i<4;i++){
        Form form={0,0,0,i==1?1:2,i==1?0:spread,i<2?LL_TIP_ACTIVE:i-1};
        assert(r->start.actual.body.d==0);
        fprintf(turns,"            { // %s\n",names[i]);
        Outcome o=held_motion(r,pieces,n,form,1);
        assert(o.held==(r->number==1?16:12));
        assert(o.pass==(r->number==1&&i!=3));
        assert(o.second==(!i?o.held:0));
        assert(o.release==(r->number==1?LL_SHORE_HELD:LL_SHORE_RELEASE_GRIP));
        fputs("            },\n",turns);
    }
    end_case();
}
static void sweep(const Input *r,const LLFrond *pieces,int n,int group){
    int units=(int)(r->start.actual.body.d*32);
    Outcome original={0};
    int count=0;
    for(int i=-4;i<=4;i++)
    for(int reach=0;reach<(group==FREE?1:4);reach++)
    for(int pressure=0;pressure<(group==FREE?1:3);pressure++){
        Form form={i,reach,pressure,1,0,LL_TIP_ACTIVE};
        Outcome o=run_form(r,pieces,n,group,form);
        if(parent_form(r,form))original=o;
        count++;
    }
    Form form={units,0,0,2,0,LL_TIP_ACTIVE};
    Outcome pooled=run_form(r,pieces,n,group,form);
    assert(!memcmp(&pooled.anchor,&original.anchor,sizeof pooled.anchor));
    assert(pooled.held==original.held&&pooled.second==0&&pooled.release==original.release);
    assert(pooled.grip==original.grip&&pooled.carry==original.carry&&pooled.shares==original.shares);
    assert(pooled.distance==original.distance&&pooled.error==original.error&&pooled.pass==original.pass);
    count++;
    for(int spread=1;spread<=4;spread++){
        form.spread=r->side<0?-spread:spread;
        LLTipAnchor anchor={0};
        for(int mode=LL_TIP_ACTIVE;mode<=LL_TIP_MUTED;mode++){
            form.mode=mode;
            Outcome o=run_form(r,pieces,n,group,form);
            if(!mode)anchor=o.anchor;
            else assert(!memcmp(&anchor,&o.anchor,sizeof anchor));
            count++;
        }
    }
    assert(count==(group==FREE?22:121));
    if(group==HELD&&(r->number==1||r->number==3))
        export_turn(r,pieces,n,r->number==1?2:4);
}

// One mirror pair crosses the carry threshold at spread two. Diagnose
// the native directions at pickup without rounding the tie or replacing
// the winner. This only reads a completed fixture's starting geometry.
static void mirror_check(const Input *r,const LLFrond *shaft){
    Form form={2,0,0,2,2*r->side,LL_TIP_ACTIVE};
    LLTipPose pose=develop(r->start.actual.body,form);
    LLTipAnchor chosen=select_shaft(r,shaft,1,form);
    float offset,distance2[2];
    for(int i=0;i<2;i++)assert(ll_tip_touch(pose.tip+i,shaft,&offset,distance2+i));
    assert(chosen.key==(distance2[0]<=distance2[1]?1:2));
    assert(chosen.key==(r->side==1?1:2));
    printf("Mirror %d axis X %.9g, squared gaps %.9g %.9g, primary %d\n",
        r->number,cs(shaft->angle),distance2[0],distance2[1],chosen.key);
}

static void physical_cases(int reserved){
    Input fixture;
    LLFrond shaft;
    int number=0;
    if(reserved){
        for(int path=-1;path<=1;path+=2)
        for(int side=1;side>=-1;side-=2){
            layout(&fixture,&shaft,1,++number,0,0,3,path,side);
            sweep(&fixture,&shaft,1,RESERVED);
        }
    }else{
        for(int angle=0;angle<3;angle++)
        for(int offset=0;offset<3;offset++)
        for(int load=0;load<3;load++)
        for(int path=0;path<3;path++)
        for(int side=1;side>=-1;side-=2){
            layout(&fixture,&shaft,0,++number,angle,offset,load,path,side);
            sweep(&fixture,&shaft,1,FIXED);
            if(number==137||number==138)mirror_check(&fixture,&shaft);
        }
    }
    assert(number==(reserved?4:162));
    printf("PASS %d %s layouts, 121 forms each\n",number,reserved?"reserved":"fixed");
}
