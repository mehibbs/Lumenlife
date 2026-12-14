// One actuator, two possible points of purchase. Keep exact float order
// for comparisons with the old integrator, and check bounds in double.
typedef struct {
    int release;
    float x,y,angle,spin,vx,vy,wear;
    float strain2,forceX,forceY,moment,primaryShare,secondaryShare;
} Motion;
static Motion pull(const LLBlueprintBody *b,const LLFrond *r,const Pads *p,Hit first,
                   Hit second,float grip,int stop,int split,int mode){
    int half=split&&mode!=LL_TIP_FULL;
    float share0=half?.5f:1.f;
    float share1=half&&second.slot&&mode!=LL_TIP_MUTED?.5f:0.f;
    CHECK(first.slot&&first.key==p->key[first.index]&&fabsf(first.along)<=r->half);
    CHECK(share0>0&&share1>=0&&share0+share1<=1);
    if(share1>0)CHECK(first.slot==second.slot&&first.index!=second.index&&
                      second.key==p->key[second.index]&&fabsf(second.along)<=r->half);
    Motion out={0,r->x,r->y,r->angle,0,0,0,r->wear};
    Point axis=direction(r->angle);
    float spring=(.16f+.21f*b->power)/(1+1.48f*joint_count(r));
    float mxStep=0,myStep=0,spin=0;
    double maxTravel=0,totalPull=0,maxSpin=0;
    for(int i=0;i<1+(share1>0);i++){
        Hit h=i?second:first;
        float scale=spring*(i?share1:share0);
        float x=p->point[h.index].x-r->x-h.along*axis.x;
        float y=p->point[h.index].y-r->y-h.along*axis.y;
        float strain=square(x)+square(y);
        if(!i){
            out.strain2=strain;
            if(stop||grip<-.14f||strain>square(22+25*b->power)){
                out.release=stop?stop:
                    grip<-.14f?LL_SHORE_RELEASE_GRIP:LL_SHORE_RELEASE_STRAIN;
                return out;
            }
        }
        float offset=mode==LL_TIP_EQUAL?first.along:h.along;
        double length=sqrt((double)x*x+(double)y*y);
        if(length>maxTravel)maxTravel=length;
        totalPull+=scale*length;
        maxSpin+=scale*fabs(offset)*length*hypot(axis.x,axis.y)/((double)r->half*r->half);
        mxStep+=scale*x;myStep+=scale*y;
        spin+=scale*(offset/r->half)*(axis.x*y-axis.y*x)/r->half;
    }
    CHECK(totalPull<=spring*maxTravel+1e-6);
    CHECK(hypot(mxStep,myStep)<=totalPull+1e-6*fmax(1,totalPull));
    CHECK(fabs(spin)<=maxSpin+1e-6*fmax(1,maxSpin));
    out.forceX=mxStep;out.forceY=myStep;out.moment=spin;
    out.primaryShare=share0+(mode==LL_TIP_EQUAL?share1:0.f);
    out.secondaryShare=mode==LL_TIP_EQUAL?0.f:share1;
    out.spin=bound(.48f*r->torque+spin,-.175f,.175f);
    out.angle+=out.spin;
    if(out.angle>3.14159265f)out.angle-=6.28318531f;
    if(out.angle< -3.14159265f)out.angle+=6.28318531f;
    out.vx=.43f*r->slipX+mxStep;out.vy=.43f*r->slipY+myStep;
    out.x=bound(r->x+out.vx,r->half,1800-r->half);
    out.y=bound(r->y+out.vy,r->half,1170-r->half);
    out.wear=bound(r->wear+.000018f*(1+out.strain2*.011f),0,1);
    return out;
}
