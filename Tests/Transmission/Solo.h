// A common body and frozen policy in open water. The second light appears
// only after the first actual meal. Keep the path and noise paired by pupil.
typedef struct {Mote m;SocialBody social;} Policy;
typedef struct {int first,finish;} Hits;
static LLContext arena;

static void place_alone(const Policy *p,const float *genes,int age,uint stream){
    s.n=1;s.tick=1200;s.rng=stream;
    s.lights[0]=(Light){0};
    Mote *a=s.life;
    memset(a,0,sizeof *a);
    a->id=1;a->x=900;a->y=585;a->birth=s.tick-age;a->energy=60;a->light=-1;
    memcpy(a->gene,p->m.gene,sizeof a->gene);
    memcpy(a->calls,p->m.calls,3*sizeof(float));
    memcpy(a->brain,p->m.brain,sizeof a->brain);
    memcpy(a->base,p->m.base,sizeof a->base);
    memcpy(a->hidden,p->m.hidden,sizeof a->hidden);
    memcpy(a->bornHidden,p->m.bornHidden,sizeof a->bornHidden);
    TideBody *v=tide_body(a);
    memset(v,0,sizeof *v);memcpy(v->genes,genes,sizeof v->genes);
    SocialBody *b=social_body(a);
    memset(b,0,sizeof *b);
    memcpy(b->brain,p->social.brain,sizeof b->brain);
    memcpy(b->base,p->social.base,sizeof b->base);
}
static void swim_alone(void){
    s.tick++;night=darkness();signals_step(s.life);move(s.life);
    assert(s.n==1&&s.life->energy>0&&!s.life->lessons);
}
static Hits route(const Policy *p,const float *genes,int age,uint stream,int rotated){
    Hits hits={0};
    lab.freeze=1;
    for(int lane=0;lane<LANES;lane++){
        place_alone(p,genes,age,hash(stream^hash(1u+lane/2)));
        float side=lane&1?-1.f:1.f;
        float angle=side*((lane/2+1)*12-(rotated?45:0))*(PI/180);
        float bend=angle-side*24*(PI/180);
        Light one={900+52*cs(angle),585+52*sn(angle),1,s.tick};
        s.lights[0]=one;senseGrid();
        // Only the stationary light needs a spatial index. The sole body
        // ignores itself in perception and contact, even if it changes cells.
        for(int j=0;j<5*HZ;j++){
            swim_alone();
            contact(s.life);
            if(s.life->meals==2){hits.finish|=1<<lane;break;}
            if(!s.lights[0].type){
                assert(s.life->meals==1);
                hits.first|=1<<lane;
                s.lights[0]=(Light){one.x+42*cs(bend),one.y+42*sn(bend),1,s.tick};
                senseGrid();
            }
        }
    }
    assert(!(hits.finish&~hits.first));
    lab.freeze=0;
    return hits;
}
static void test_policy(int epoch,int id,int tick,int arm,const Policy *p,const float *genes){
    assert(!lab.freeze&&!lab.noCopy&&phase==IDLE);
    uint stream=hash(seed^hash(tick)^hash((uint)id*0x9e3779b9u));
    int age=tick-p->m.birth;
    Hits now=route(p,genes,age,stream,0);
    // Interference task. Six seconds near an edge without food or company.
    // Allow ordinary energy learning. No remnant of the course is present.
    place_alone(p,genes,age,hash(stream));s.life->x=65;s.life->angle=PI;senseGrid();
    for(int j=0;j<FOLLOW;j++)swim_alone();
    Policy later={*s.life,*social_body(s.life)};
    Hits delay=route(&later,genes,age,stream,0),rotate=route(&later,genes,age,stream,1);
    fprintf(courses,"%u,%d,%d,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d\n",seed,mode,epoch,id,tick,arm,p->m.motor[0],
        now.first,now.finish,delay.first,delay.finish,rotate.first,rotate.finish);
}
