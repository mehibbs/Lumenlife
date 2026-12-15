// Five private records, separate from the historical affinity score. No
// global lookup, rank, family relation or name reaches an animal as input.
#ifndef LUMEN_SOCIAL_H
#define LUMEN_SOCIAL_H
/* TEST:social-declarations */
static SocialBody *social_body(Mote *a){return activeContext->social.bodies+slot(a);}
static void social_birth(Mote *a,Mote *p){
  SocialBody *b=social_body(a);
  memset(b,0,sizeof *b);
  if(!p)return;
  // Same retention as the other motor weights. These columns begin at
  // zero and only acquire variation through experience and inheritance.
  SocialBody *parent=social_body(p);
  for(int k=0;k<MOT;k++)for(int i=0;i<LL_SOCIAL_INPUTS;i++){
    float w=parent->base[k][i];
    b->brain[k][i]=b->base[k][i]=.97f*(w+.68f*(parent->brain[k][i]-w));
  }
}
static void social_remove(int at,int last){
  SocialBody *b=activeContext->social.bodies;
  if(at!=last)b[at]=b[last];
  memset(b+last,0,sizeof *b);
}
static float social_strength(const LLSocialMemory *m){
  const float *x=m->trace;
  return .5f*x[LL_FAMILIAR]+x[LL_RECEIVED]+x[LL_LOST]+x[LL_TOGETHER];
}
static LLSocialMemory *social_recall(Mote *a,int id){
  LLSocialMemory *list=social_body(a)->peers,*weak=list;
  for(int i=0;i<LL_SOCIAL_SLOTS;i++){
    LLSocialMemory *m=list+i;
    if(m->id==id)return m;
    if(!m->id||(weak->id&&social_strength(m)<social_strength(weak)))weak=m;
  }
  memset(weak,0,sizeof *weak);
  weak->id=id;weak->first=s.tick;
  return weak;
}
static void social_fade(SocialBody *b){
  // Once per second, half strength after about 34 seconds.
  for(int i=0;i<LL_SOCIAL_SLOTS;i++){
    LLSocialMemory *m=b->peers+i;
    if(!m->id)continue;
    for(int j=0;j<LL_SOCIAL_INPUTS;j++)m->trace[j]*=.98f;
    if(social_strength(m)<.005f&&s.tick-m->lastContact>6*HZ&&s.tick-m->lastSeen>6*HZ)memset(m,0,sizeof *m);
  }
}
static void social_sense(Mote *a,Mote *other){
  SocialBody *b=social_body(a);
  b->decision=s.tick;b->neighbour=other?other->id:0;
  if(!other){memset(b->input,0,sizeof b->input);return;}
  if(watchFaces)ll_face_event(LL_FACE_NEAREST,a->id,other->id,0,0);
  LLSocialMemory *m=social_recall(a,other->id);
  /* TEST:before-social-read */
  memcpy(b->input,m->trace,sizeof b->input);
  // Count only occasions on which this was the animal's nearest visible
  // neighbour. A gap need not mean either animal travelled out of range.
  if(m->lastSeen&&s.tick-m->lastSeen>6*HZ)m->returns++;
  m->sightings++;m->lastSeen=s.tick;
  m->trace[LL_FAMILIAR]+=.08f*(1-m->trace[LL_FAMILIAR]);
}
static void social_exchange(Mote *actor,Mote *peer,float amount,int gift){
  LLSocialMemory *a=social_recall(actor,peer->id),*b=social_recall(peer,actor->id);
  /* TEST:before-social-transfer */
  a->lastContact=b->lastContact=s.tick;
  if(gift){
    a->giftsOut++;a->given+=amount;b->giftsIn++;b->received+=amount;
    b->trace[LL_RECEIVED]=mn(1,b->trace[LL_RECEIVED]+amount/10.f);
  }else{
    a->drainsOut++;a->taken+=amount;b->drainsIn++;b->lost+=amount;
    b->trace[LL_LOST]=mn(1,b->trace[LL_LOST]+amount/10.f);
  }
}
static void social_meal(Mote *a,Mote *other,float credit){
  LLSocialMemory *m=social_recall(a,other->id);
  /* TEST:before-social-meal */
  m->lastContact=s.tick;m->shared++;
  m->trace[LL_TOGETHER]=mn(1,m->trace[LL_TOGETHER]+credit/10.f);
}
static float social_dot(const SocialBody *b,const float *w){
  float total=0;
  for(int i=0;i<LL_SOCIAL_INPUTS;i++)total+=b->input[i]*w[i];
  return total;
}
static int social_valid(void){
  if(!activeContext->social.enabled)return 1;
  if(!wild_sea()||activeContext->social.enabled!=1)return 0;
  for(int n=0;n<s.n;n++){
    const SocialBody *b=activeContext->social.bodies+n;
    if(b->decision>s.tick||b->decision<0||b->neighbour<0||b->neighbour>s.serial)return 0;
    for(int i=0;i<LL_SOCIAL_INPUTS;i++){
      if(!(b->input[i]>=0&&b->input[i]<=1&&__builtin_fabsf(b->value[i])<=2&&
        __builtin_fabsf(b->trace[i])<=16))return 0;
      for(int k=0;k<MOT;k++)if(!(__builtin_fabsf(b->brain[k][i])<=2&&
        __builtin_fabsf(b->base[k][i])<=2&&__builtin_fabsf(b->elig[k][i])<=32))return 0;
    }
    for(int i=0;i<LL_SOCIAL_SLOTS;i++){
      const LLSocialMemory *m=b->peers+i;
      if(!m->id)continue;
      if(m->id<1||m->id>s.serial||m->id==s.life[n].id||m->first<1||m->first>s.tick||
        m->lastSeen>s.tick||m->lastContact>s.tick||m->returns>m->sightings)return 0;
      for(int j=0;j<i;j++)if(b->peers[j].id==m->id)return 0;
      for(int j=0;j<LL_SOCIAL_INPUTS;j++)if(!(m->trace[j]>=0&&m->trace[j]<=1))return 0;
    }
  }
  return 1;
}
#endif
