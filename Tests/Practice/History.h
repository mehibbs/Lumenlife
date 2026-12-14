// Each exposure uses the ordinary learner. Replay the prior eligibility
// and realised TD errors afterwards, never feeding a shuffle into the sea.
typedef struct {
    Hand prior[CHOICES];
    float error[CHOICES],reward[CHOICES];
} History;
typedef struct { Weights practiced,frozen; Hand shuffled; } Training;
enum { PRACTICED, FROZEN, RESET, SHUFFLED, CONDITIONS };
static const char *condition[]={"practiced","frozen","reset","shuffled"};

static void replay_hand(Hand policy,const History *h,int shift){
    // Only the update to policy is read back. In the absence of a mentor it
    // depends on prior traces, TD error, origin and learning rate. Each call
    // discards the newly generated action and replaces its eligibility.
    assert(activeContext==&world&&!lab.freeze&&!s.handControl);
    off=world;activeContext=&off;
    Mote *a=s.life;
    s.materials.count=0;a->holding=0;
    memcpy(a->palm.policy,policy,sizeof a->palm.policy);
    for(int k=0;k<CHOICES;k++){
        memcpy(a->palm.elig,h->prior[k],sizeof a->palm.elig);
        a->probs[4]=h->error[(k+shift)%CHOICES];
        palm_decide(a,0);
    }
    memcpy(policy,a->palm.policy,sizeof a->palm.policy);
    activeContext=&world;
}
typedef struct {
    int firstHeld,loaded,firstPush,pushes,meal,eater;
    float turn,pace,grip,absorbed,net;
    double shaft,rotation,effort;
} Attempt;
static FILE *attempts,*feedback;
static int rows;

// Re-evaluate the effort term alone on scratch state. A released reed was
// still carried when the ordinary cost was paid, before mat_haul.
static float effort(const Mote *a,int loaded){
    activeContext=&off;
    Mote *m=s.life;
    m->id=a->id;m->grip=a->grip;m->power=a->power;m->holding=loaded;
    s.materials.count=1;s.materials.controls=MAT_NO_COVER;
    assert(!mat_degree(s.materials.pieces));
    float cost=materials_cost(m,0);
    activeContext=&world;
    return cost;
}
static Attempt attempt(int id,const Weights *w,Lane lane,const char *phase,const char *arm,
                       int testing,int frozen,History *history){
    place(id,w,lane);
    lab.mask=4;lab.freeze=testing;lab.light=lab.cost=0;
    s.handControl=frozen?HAND_FROZEN:0;
    Mote *a=s.life;
    float x,y;mat_hand(a,&x,&y);
    float gap=root(mat_separation(x,y,s.materials.pieces));
    float distance=lane.route==DISTRACTION?0:root(d2(a->x,a->y,s.lights->x,s.lights->y));
    Attempt result={0};
    assert(!a->holding&&!a->lessons&&!a->reward&&!a->meals);
    for(int t=1;t<=WINDOW;t++){
        int k=(t-1)/6,choice=(t-1)%6==0;
        assert((a->think==s.tick+1)==choice);
        if(history&&choice)memcpy(history->prior[k],a->palm.elig,sizeof a->palm.elig);
        float energy=a->energy;
        double light=lab.light,cost=lab.cost;
        advance_course(&world,&frame);
        // Check each float subtraction in native order, including rounding.
        energy-=(float)(lab.light-light);
        energy-=(float)(lab.cost-cost);
        if(frame.meals)energy+=frame.meal->absorbed;
        assert(a->energy==energy);
        assert(s.rng==draw_start(lane.block)+(t+3u*MOT*(k+1))*0x9e3779b9u);
        assert(a->palm.decisions==lane.block*CHOICES+k+1);
        if(choice){
            for(int i=28;i<32;i++)assert(!a->input[0][i]);
            if(history){
                history->error[k]=a->probs[4];
                history->reward[k]=a->neural[1];
            }
        }
        if(t==1){
            result.turn=a->motor[0];result.pace=a->motor[1];result.grip=a->grip;
            assert((a->palm.local[6]>0)==(lane.route!=DISTRACTION));
        }
        result.effort+=effort(a,frame.hauls);
        if(frame.hauls){
            if(!result.firstHeld)result.firstHeld=t;
            result.loaded++;
            LLShoreHaul h=frame.haul[0];
            result.shaft+=root(d2(h.before.x,h.before.y,h.after.x,h.after.y));
            result.rotation+=fabsf(diff(h.after.angle-h.before.angle));
        }
        if(frame.effects){
            if(!result.firstPush)result.firstPush=t;
            result.pushes++;
        }
        if(frame.meals){
            assert(!result.meal);
            result.meal=t;result.eater=frame.meal->eater;result.absorbed=frame.meal->absorbed;
        }
    }
    result.net=a->energy-60;
    assert(ll_valid(&world)&&s.rng==draw_start(lane.block+1));
    assert(!testing||same_weights(w,a));
    assert(!frozen||!memcmp(w->hand,a->palm.policy,sizeof w->hand));
    assert(result.absorbed==world.tide.bodies[0].gathered&&a->meals==!!result.meal);
    assert(lane.route!=DISTRACTION||(!result.firstHeld&&!result.meal&&!result.pushes));
    if(attempts){
        fprintf(attempts,"%d,%s,%s,%s,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%d,%.9g,%.9g,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%u,%u,%u\n",
            id,phase,arm,routeName[lane.route],lane.side,lane.rotated,lane.block,
            distance,gap,result.turn,result.pace,result.grip,result.firstHeld,result.loaded,
            result.shaft,result.rotation,result.firstPush,result.pushes,result.meal,result.eater,
            result.absorbed,a->travel,result.effort,lab.cost,lab.light,result.net,
            s.rng,shore_hash(w,sizeof *w),shore_hash(a,sizeof *a));
        rows++;
    }
    return result;
}
// Feeding comes after the decision. At the first subsequent decision,
// observe the actual reward, prediction error and prior grip trace. A
// nonzero trace does not say which movement, if any, caused the meal.
static void feedback_row(int id,Lane lane,const Attempt *a,const History *h){
    fprintf(feedback,"%d,%d,%d,",id,lane.block,a->meal);
    int k=(a->meal-1)/6+1;
    if(!a->meal||k>=CHOICES){
        fputs("0,,,\n",feedback);
        return;
    }
    double trace=0;
    for(int i=0;i<PALM_INPUTS;i++)trace+=fabsf(h->prior[k][0][i]);
    fprintf(feedback,"%d,%.9g,%.9g,%.9g\n",1+6*k,h->reward[k],h->error[k],trace);
}
static void expose(int id,Training *p,Lane lane){
    History h;
    const char *phase=lane.route==DISTRACTION?"distract":"practice";
    Attempt a=attempt(id,&p->practiced,lane,phase,condition[PRACTICED],0,0,&h);
    if(feedback&&lane.route!=DISTRACTION)feedback_row(id,lane,&a,&h);
    replay_hand(p->practiced.hand,&h,0);
    assert(!memcmp(p->practiced.hand,s.life->palm.policy,sizeof p->practiced.hand));
    replay_hand(p->shuffled,&h,5);
    p->practiced=weights(s.life);
    attempt(id,&p->frozen,lane,phase,condition[FROZEN],0,1,NULL);
    p->frozen=weights(s.life);
    assert(!memcmp(p->frozen.hand,s.life->palm.origin,sizeof p->frozen.hand));
}
static void assay(int id,const Training *p,const char *phase,int rotated){
    Weights arm[CONDITIONS]={p->practiced,p->frozen,p->practiced,p->practiced};
    memcpy(arm[RESET].hand,founders.state.life[id-1].palm.origin,sizeof arm[RESET].hand);
    memcpy(arm[SHUFFLED].hand,p->shuffled,sizeof p->shuffled);
    assert(memcmp(arm[PRACTICED].hand,arm[RESET].hand,sizeof(Hand)));
    assert(memcmp(arm[PRACTICED].hand,arm[SHUFFLED].hand,sizeof(Hand)));
    for(int r=INWARD;r<=DIRECT;r++)for(int side=-1;side<=1;side+=2){
        Lane lane={r,side,rotated,10+r};
        for(int j=0;j<CONDITIONS;j++)
            attempt(id,arm+j,lane,phase,condition[j],1,1,NULL);
    }
}
static void train_founder(int id){
    Training p;
    p.practiced=p.frozen=weights(founders.state.life+id-1);
    memcpy(p.shuffled,p.practiced.hand,sizeof p.shuffled);
    int block=0;
    for(int reverse=0;reverse<=1;reverse++){
        for(int i=0;i<4;i++)
            expose(id,&p,(Lane){reverse?OUTWARD:INWARD,i%2?1:-1,0,block++});
        assay(id,&p,reverse?"reversed":"immediate",0);
        expose(id,&p,(Lane){DISTRACTION,1,0,block++});
        for(int rot=0;rot<=1;rot++)assay(id,&p,reverse?"reversedDelay":"delay",rot);
    }
    assert(block==10&&rows==164*id&&courseTicks==4608+15744*id);
}
static void practice(int count){
    attempts=fopen("Attempts.csv","w");assert(attempts);
    fputs("id,phase,arm,route,side,rotated,block,lightDistance,handGap,turn,pace,grip,firstHeld,loadedTicks,reedTravel,reedRadians,firstPush,pushes,mealTick,eater,absorbed,travel,effort,movementCost,signalCost,net,rng,weights,actor\n",attempts);
    if(count==4){
        feedback=fopen("Feedback.csv","w");assert(feedback);
        fputs("id,block,mealTick,decisionTick,reward,error,gripTraceL1\n",feedback);
    }
    for(int id=1;id<=count;id++)train_founder(id);
    if(feedback)assert(!fclose(feedback));
    assert(!fclose(attempts));
    printf("PASS rule 100, %d ticks, %d starts, %d exposures, %d frozen tests, matched noise and exact hand replay\n",
        courseTicks,rows,20*count,144*count);
}
