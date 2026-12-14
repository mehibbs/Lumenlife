// Separate, constructed transmission test. Every scheduled teacher starts
// alone. A display requires a real gain. Only learned weights move between
// the juvenile lesson, adult demonstration and solo scoring contexts.
enum { KEPT, OMITTED, DONOR, VIA_OMIT, VIA_DONOR, BLOCKED, COPIES };
static const char *copyName[]={"kept","omitted","donor","viaOmit","viaDonor","blocked"};
typedef struct { float motor[MOT],grip; } Display;
typedef struct {
    int id,decision,meal,pushes;
    float gain;
    Display actual,without,shuffled;
} Showing;
typedef struct { int offers,accepted; } Receipt;

static Display action(const Mote *a){
    Display d;
    memcpy(d.motor,a->motor,sizeof d.motor);d.grip=a->grip;
    return d;
}
static Showing demonstrate(int id,const Weights *source,Lane lane,int middle){
    place(id,source,lane);
    lab.freeze=1;lab.mask=4;
    Showing show={0};show.id=id;
    for(int t=1;t<=WINDOW;t++){
        // For the last pupil, also recover what the middle pupil would
        // display with its first lessons omitted or replaced. Keep the
        // actual prior state, environment and decision draws fixed.
        int choice=s.life->think==s.tick+1;
        Display alternate[2];
        if(middle&&choice)for(int k=0;k<2;k++){
            off=world;
            apply_weights(off.state.life,source+OMITTED+k);
            advance_course(&off,NULL);
            alternate[k]=action(off.state.life);
        }
        advance_course(&world,&frame);
        if(middle&&choice){
            assert(off.state.rng==s.rng&&!memcmp(off.state.life->input[0],s.life->input[0],IN*sizeof(float)));
            show.without=alternate[0];show.shuffled=alternate[1];
        }
        show.pushes+=frame.effects;
        if(frame.meals){
            Mote *a=s.life;
            assert(frame.meal->absorbed>0&&frame.meal->absorbed==a->show&&a->demo==s.tick+2*HZ);
            assert(!memcmp(a->shown,a->motor,sizeof a->motor)&&a->palm.shown[0]==a->grip);
            show.meal=t;show.decision=a->think-6-START_TICK;
            show.gain=a->show;show.actual=action(a);
            break;
        }
    }
    assert(ll_valid(&world)&&same_weights(source,s.life));
    return show;
}

// Preserve each copy's own online credit and recurrent activity between
// decisions, while taking all physical experience from the intact path.
static void restore_pupil(Mote *a,const Mote *previous){
#define RESTORE(x) memcpy(&a->x,&previous->x,sizeof a->x)
    RESTORE(hidden);RESTORE(brain);RESTORE(elig);RESTORE(trace);RESTORE(value);
    RESTORE(memory);RESTORE(input);RESTORE(slope);RESTORE(neural);
    RESTORE(credit);RESTORE(baseline);RESTORE(palm.policy);RESTORE(palm.elig);
#undef RESTORE
}

// Restart the classroom at the time of display. The juvenile and one
// adult share a fresh scene. No meal, structure or trail from the display
// survives. The native visibility and acceptance tests still apply.
static Receipt receive(int pupil,Weights *w,Lane lane,const Showing *show,const Showing *other,
                       int matched,int priorDonor){
    assert(show->gain>0&&show->id!=pupil);
    place(pupil,w,lane);
    s.lights->type=0;
    s.life->birth=s.tick-8*HZ;
    s.n=2;
    Mote *adult=s.life+1;
    *adult=founders.state.life[show->id-1];
    world.tide.bodies[1]=founders.tide.bodies[show->id-1];
    world.shore.pair[1]=1;
    adult->x+=72;adult->show=show->gain;adult->demo=s.tick+2*HZ;
    adult->palm.decisions=1;
    memcpy(adult->shown,show->actual.motor,sizeof adult->shown);
    adult->palm.shown[0]=show->actual.grip;
    lab.freeze=0;
    Mote prior[COPIES];
    int count=show->id==1?VIA_OMIT:COPIES;
    Receipt result={0};
    for(int t=1;t<2*HZ&&!s.life->lessons;t++){
        int choice=s.life->think==s.tick+1;
        if(choice)off=world;
        lab.offers=lab.accepted=0;
        advance_course(&world,NULL);
        assert(s.n==2&&!s.gifts&&!s.raids&&!s.births&&!s.deaths&&!adult->lessons);
        assert(adult->demo==START_TICK+2*HZ&&!adult->meals&&!s.life->meals);
        if(!choice)continue;
        int offers=lab.offers,accepted=lab.accepted;
        assert(accepted==s.life->lessons&&s.lessons==accepted);
        result.offers+=offers;
        if(accepted){
            assert(s.life->mentor==show->id&&accepted==1);
            result.accepted=t;
        }
        for(int j=OMITTED;j<count;j++){
            if((j==DONOR&&!matched)||(j==VIA_DONOR&&!priorDonor))continue;
            plain=off;
            Mote *a=plain.state.life;
            if(t==1)apply_weights(a,w+j);
            else restore_pupil(a,prior+j);
            Display d=show->actual;
            if(j==DONOR)d=other->actual;
            if(j==VIA_OMIT||j==BLOCKED)d=show->without;
            if(j==VIA_DONOR)d=show->shuffled;
            memcpy(a[1].shown,d.motor,sizeof a[1].shown);
            a[1].palm.shown[0]=d.grip;
            lab.offers=lab.accepted=0;
            lab.noCopy=j==OMITTED||j==BLOCKED;
            advance_course(&plain,NULL);
            lab.noCopy=0;
            activeContext=&world;
            assert(offers==lab.offers&&accepted==lab.accepted&&plain.state.rng==s.rng);
            assert(!memcmp(a->input[0],s.life->input[0],IN*sizeof(float)));
            assert(!memcmp(a->palm.local,s.life->palm.local,sizeof a->palm.local));
            if(j==BLOCKED)assert(!memcmp(prior+OMITTED,a,sizeof *a));
            prior[j]=*a;
            w[j]=weights(a);
        }
    }
    assert(ll_valid(&world));
    *w=weights(s.life);
    return result;
}

static void transfer_scores(FILE *out,int pupil,int arm,int accepted,Weights w){
    const char *phase[]={"immediate","delay","rotated"};
    for(int k=0;k<3;k++){
        if(k==1){
            attempt(pupil,&w,(Lane){DISTRACTION,1,0,41},"edge",copyName[arm],0,0,NULL);
            w=weights(s.life);
        }
        for(int side=-1;side<=1;side+=2){
            Attempt a=attempt(pupil,&w,(Lane){INWARD,side,k==2,42},phase[k],copyName[arm],1,1,NULL);
            fprintf(out,"%d,%s,%d,%s,%d,%d,%d,%d,%.9g,%.9g,%u\n",
                pupil,copyName[arm],accepted,phase[k],side,a.firstHeld,a.pushes,a.meal,
                a.absorbed,a.net,s.rng);
        }
    }
}

static int teach_link(FILE *lessons,FILE *scores,int id,const Weights *source,Weights *pupil,int priorDonor){
    int recipient=id+1,accepted=0,matched=1;
    int route[]={DISTRACTION,INWARD,DIRECT,DIRECT};
    int count=id==1?VIA_OMIT:COPIES;
    for(int j=0;j<count;j++)pupil[j]=weights(founders.state.life+recipient-1);
    // Substitute a different founder's earlier sequence of real gain displays.
    Showing other[4];
    Weights donor=weights(founders.state.life+id+2);
    for(int i=0;i<4;i++)
        other[i]=demonstrate(id+3,&donor,(Lane){DIRECT,i%2?1:-1,0,13+i},0);
    for(int i=0;i<4;i++){
        int side=i%2?-1:1;
        Showing show=demonstrate(id,source,(Lane){route[i],side,0,17+i},id==2);
        Receipt actual={0};
        if(show.meal){
            if(!other[i].meal)matched=0;
            actual=receive(recipient,pupil,(Lane){INWARD,side,0,21+i},&show,other+i,matched,priorDonor);
            accepted+=actual.accepted!=0;
        }
        if(i==0)assert(!show.meal&&!actual.offers&&!actual.accepted);
        fprintf(lessons,"%d,%d,%d,%s,%d,%d,%d,%.9g,%d,%d,%d,%d,%.9g,%.9g\n",id,recipient,i+1,
            routeName[route[i]],show.decision,show.meal,show.pushes,show.gain,other[i].id,
            other[i].meal,actual.offers,actual.accepted,show.actual.motor[0],show.actual.grip);
    }
    for(int j=0;j<count&&j<BLOCKED;j++){
        if((j==DONOR&&!matched)||(j==VIA_DONOR&&!priorDonor))continue;
        transfer_scores(scores,recipient,j,accepted,pupil[j]);
    }
    printf("link %d to %d accepted %d of 4 scheduled, donor available %d\n",id,recipient,accepted,matched);
    return matched;
}

static void transmission(void){
    FILE *lessons=fopen("Lessons.csv","w"),*scores=fopen("Transfer.csv","w");
    assert(lessons&&scores);
    fputs("teacher,pupil,ordinal,route,decision,meal,pushes,gain,donor,donorMeal,offers,acceptedTick,turn,grip\n",lessons);
    fputs("pupil,arm,accepted,phase,side,firstHeld,pushes,mealTick,absorbed,net,rng\n",scores);
    Weights first=weights(founders.state.life),middle[COPIES],last[COPIES];
    int donor=teach_link(lessons,scores,1,&first,middle,0);
    teach_link(lessons,scores,2,middle,last,donor);
    assert(!fclose(lessons)&&!fclose(scores));
    puts("PASS separate two-link fixture, absent displays and blocked copying");
}
