// One contact at a time. No identity, world coordinates, target or turn command.
// Forward and lateral are the estimated displacement back to that contact, in
// the current body frame. Positive lateral is toward a positive change of yaw.
typedef struct {
    float forward,lateral,travel,value;
    int age;
} Trace;
enum { LIFETIME=48*HZ };

static void integrate(Trace *m,float turn,float advance,float sideways,float calibration){
    if(!m->value)return;
    if(++m->age>=LIFETIME){*m=(Trace){0};return;}
    // Fixed errors in sensing rotation and forward speed accumulate along a
    // route. The calibration is set outside the learner and uses no RNG draws.
    float yaw=turn+.0015f*calibration;
    float c=cosf(yaw),v=sinf(yaw),x=m->forward,y=m->lateral;
    advance*=1.f+.03f*fabsf(calibration);
    m->forward=c*x+v*y-advance;
    m->lateral=c*y-v*x-sideways;
    m->travel+=root(sq(advance)+sq(sideways));
}

static void evidence(const Trace *m,float *input){
    float range=root(sq(m->forward)+sq(m->lateral));
    float credit=m->value*(1.f-m->age/(float)LIFETIME)/(1.f+m->travel/1200.f);
    input[0]=credit;
    input[1]=credit*m->forward/mx(1.f,range);
    input[2]=credit*m->lateral/mx(1.f,range);
    input[3]=credit*mn(1.f,range/300.f);
}

static void test_trace(void){
    Trace m={.value=1};
    float x[4];
    integrate(&m,0,10,0,0);
    integrate(&m,PI/2,3,0,0);
    assert(fabsf(m.forward+3)<.0001f&&fabsf(m.lateral-10)<.0001f&&m.travel==13&&m.age==2);
    evidence(&m,x);assert(x[0]>0&&x[0]<1&&x[1]<0&&x[2]>0&&x[3]>0);
    for(int i=2;i<LIFETIME;i++)integrate(&m,.025f,2,1,1);
    evidence(&m,x);for(int i=0;i<4;i++)assert(!x[i]);
    assert(!m.value&&!m.travel&&!m.age);
    Trace left={.value=1},right=left;
    for(int i=0;i<100;i++){
        integrate(&left,0,2,0,-1);
        integrate(&right,0,2,0,1);
    }
    assert(left.forward==right.forward&&left.lateral==-right.lateral&&fabsf(left.lateral)>10);
}
