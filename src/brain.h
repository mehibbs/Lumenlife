// A recurrent reservoir with heritable connectivity, and a lifetime actor-critic.
// No navigation routines or action menu. Outputs are noisy continuous controls.
// Inputs 0..31 are local sensations, 32..41 are the creature's private memory.
#ifndef LUMEN_BRAIN
#define LUMEN_BRAIN
#define SIGMA .285f
static float sat(float z){return z/root(1+z*z);}
static float dot(const float *v,const float *w){
  float z=0;
  for(int i=0;i<F;i++)z+=v[i]*w[i];
  return z;
}
static void inherit(Mote *a,Mote *p){
  for(int j=0;j<HID;j++)for(int i=0;i<F;i++){
    float r=noise();
    a->hidden[j][i]=p?limit(.986f*p->hidden[j][i]+.055f*r,-1.25f,1.25f):r*(i>=IN?.29f:.32f);
  }
  for(int j=0;j<MOT;j++)for(int i=0;i<F;i++){
    float w=.155f*noise();
    if(p){
      float retained=.68f*(p->brain[j][i]-p->base[j][i]);
      w=.97f*(p->base[j][i]+retained)+.064f*noise();
      a->uptake+=__builtin_fabsf(.97f*retained);
    }
    a->brain[j][i]=a->base[j][i]=limit(w,-2,2);
  }
}
// Nearest light, paired light and neighbor in body coordinates. These are
// measurements only. There is no turn-to-target operation.
static void receptor(float *dst,float rx,float ry,float range,float nx,float ny){
  float d=root(rx*rx+ry*ry)+.001f;
  float gain=mx(0,1-d/range);
  dst[0]=gain;
  dst[1]=gain*(rx*nx+ry*ny)/d;
  dst[2]=gain*(nx*ry-ny*rx)/d;
}
static Mote *sense(Mote *a,float *f){
  float vision=132+165*a->gene[1],x=a->x,y=a->y,dx=cs(a->angle),dy=sn(a->angle);
  float closest[2]={sq(vision),sq(vision)},near=sq(vision),success=0;
  int idx[2]={-1,-1},crowd=0,z=grid(x,y),r=(int)(vision/120)+1;
  Mote *other=0,*teacher=0;
  for(int cy=mx(0,z/15-r);cy<=mn(9,z/15+r);cy++)
  for(int cx=mx(0,z%15-r);cx<=mn(14,z%15+r);cx++){
    int cell=cy*15+cx;
    for(int i=lightHead[cell];i>=0;i=lightNext[i]){
      Light *p=&s.lights[i];int k=p->type-1;
      if((uint)k>=2)continue;
      float d=d2(x,y,p->x,p->y);
      if(d<closest[k]){idx[k]=i;closest[k]=d;}
    }
    for(int i=bodyHead[cell];i>=0;i=bodyNext[i]){
      Mote *b=&s.life[i];if(b==a||b->energy<=0)continue;
      float d=d2(x,y,b->x,b->y);
      if(d<near){near=d;other=b;}
      if(d<10000)crowd++;
      if(d<12544 && s.tick-b->birth>=maturity(b) && b->show>success &&
        b->demo>s.tick && (b->id!=a->mentor || a->arrival!=b->demo)){
        success=b->show;teacher=b;
      }
    }
  }
  f[0]=1;f[1]=(a->energy-61)/61;
  for(int k=0;k<2;k++)if(idx[k]>=0){
    Light *p=&s.lights[idx[k]];
    receptor(f+2+3*k,p->x-x,p->y-y,vision,dx,dy);
  }
  a->light=idx[1];if(a->light>=0)a->lightBirth=s.lights[a->light].birth;
  if(other){
    receptor(f+8,other->x-x,other->y-y,vision,dx,dy);
    f[14]=other->clan==a->clan;
    f[15]=affinity(a,other->id);
    f[16]=(other->energy-a->energy)/100;
    f[17]=(other->vx*dx+other->vy*dy)/54;
    f[18]=(other->vy*dx-other->vx*dy)/54;
    f[26]=near<sq(rBody(a)+rBody(other)+8);
    f[27]=other->calls[3]*f[10];
  }
  traces_receive(a,f);
  f[11]=mn(1,crowd*.18f);
  signals_receive(a,f);
  f[19]=a->alarm;f[20]=a->flash;f[21]=land(x,y);
  float wx=mx(0,1-x/95)-mx(0,1-(W-x)/95),wy=mx(0,1-y/95)-mx(0,1-(H-y)/95);
  f[22]=wx*dx+wy*dy;f[23]=wy*dx-wx*dy;
  f[24]=a->motor[0];f[25]=a->motor[1];
  for(int j=0;j<HID;j++)f[IN+j]=a->memory[j];
  for(int j=0;j<HID;j++){
    float alpha=.18f+.55f*(j/(float)HID);
    a->memory[j]+=alpha*(sat(dot(a->hidden[j],f))-a->memory[j]);
  }
  for(int j=0;j<HID;j++)f[IN+j]=a->memory[j];
  return teacher;
}
static void decide(Mote *a){
  float f[F]={0};
  Mote *teacher=sense(a,f);
  float v=dot(a->value,f);
  // Temporal-difference error, accumulating critic and policy eligibility traces.
  // Costs and gains are measured at contact, independently of the motor outputs.
  float delta=limit(a->reward/11+.96f*v-a->baseline,-1.5f,1.5f);
  float rate=.014f+.054f*a->gene[3];
  for(int i=0;i<F;i++){
    a->value[i]=limit(a->value[i]+.013f*delta*a->trace[i],-2,2);
    a->trace[i]=.67f*a->trace[i]+f[i];
  }
  int imitate=teacher && s.tick-a->birth<maturity(a) && rnd()<.12f+.64f*a->gene[4];
  if(imitate){
    a->lessons++;s.lessons++;
    a->arrival=teacher->demo;a->mentor=teacher->id;
    record(TAUGHT,a,teacher,0);
  }
  a->baseline=v;a->credit+=__builtin_fabsf(delta)*rate;a->reward=0;
  float norm=1/(1+.29f*dot(f,f));
  for(int k=0;k<MOT;k++){
    float *w=a->brain[k],*el=a->elig[k];
    for(int i=0;i<F;i++){
      w[i]=limit(w[i]+rate*delta*el[i]+.0003f*(a->base[k][i]-w[i]),-2,2);
    }
    if(imitate){
      float err=teacher->shown[k]-sat(dot(w,f));
      for(int i=0;i<F;i++)w[i]=limit(w[i]+.044f*err*a->gene[4]*norm*f[i],-2,2);
    }
    float mu=dot(w,f),eps=noise(),sample=sat(mu+SIGMA*eps);
    a->prior[k]=sat(dot(a->base[k],f));a->probs[k]=sat(mu);
    a->motor[k]=sample;
    for(int i=0;i<F;i++)el[i]=.84f*el[i]+eps*f[i]*norm;
  }
  a->probs[4]=delta;a->probs[5]=v;a->think=s.tick+6;
}
#endif
