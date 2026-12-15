// The material policy is separate from the four existing motors. Its random
// stream cannot consume a food, birth or teaching draw from the original world.
#pragma once
enum { HAND_FROZEN=1, HAND_NO_IMITATION=2, HAND_NO_RETENTION=4 };
static float palm_uniform(uint *key){
  *key+=0x9e3779b9u;
  return (hash(*key)>>8)*(1.f/8388608.f)-1.f;
}
static float palm_noise(uint *key){
  float x=palm_uniform(key);x+=palm_uniform(key);return x+palm_uniform(key);
}
static float palm_gene(float parent,uint *key){
  float scale=palm_uniform(key)>.918f?.175f:.061f;
  return limit(parent+scale*palm_noise(key),.03f,.97f);
}
static uint palm_key(const Mote *a){
  return hash(activeContext->seed^((uint)a->id*0xada22d4bu)^0x54414354u);
}
static void palm_inherit(Mote *a,const Mote *p){
  uint key=palm_key(a);
  a->reach=p?palm_gene(p->reach,&key):.5f+.35f*palm_uniform(&key);
  a->power=p?palm_gene(p->power,&key):.5f+.35f*palm_uniform(&key);
  a->originReach=p?p->reach:a->reach;
  a->originPower=p?p->power:a->power;
  LLPalm *h=&a->palm;
  // An appended study input starts at zero without consuming founder draws.
  for(int j=0;j<PALM_AXES;j++)for(int i=0;i<PALM_INPUTS /* TEST:palm-inheritance-width */;i++){
    float w=palm_noise(&key);
    if(p){
      float old=p->palm.origin[j][i];
      float keep=(s.handControl&HAND_NO_RETENTION)?0.f:LL_TEST_RETENTION(.6f)*(p->palm.policy[j][i]-old);
      float base=.98f*old+.059f*w;
      w=limit(base+keep,-2,2);
      h->retained+=__builtin_fabsf(w-limit(base,-2,2));
    }else w*=.21f;
    h->policy[j][i]=h->origin[j][i]=w;
  }
}
static float palm_dot(const float *a,const float *b){
  float v=0;
  for(int i=0;i<PALM_INPUTS;i++)v+=a[i]*b[i];
  return v;
}
static void palm_decide(Mote *a,int mentor){
  LLPalm *h=&a->palm;
  float z[PALM_INPUTS]={0};
#ifdef LL_TEST_PALM_SENSE
  LL_TEST_PALM_SENSE(a,z);
#else
  materials_sense(a,z);
#endif
  memcpy(h->local,z,sizeof h->local);
  z[8]=1;z[9]=a->input[0][1];z[10]=2*a->reach-1;z[11]=2*a->power-1;
  for(int i=0;i<HID;i++)z[12+i]=a->memory[i];
  /* TEST:palm-extra-input */
  float strength=mx(z[0],z[5]);
  float norm=1/(1+.29f*palm_dot(z,z));
  // Previous traces are credited by the ordinary energy TD error. The
  // milestone detector, kinship, object ids and site counts are inaccessible.
  float step=(.014f+.054f*a->gene[3])*a->probs[4];
  const Mote *demo=0;
  if(mentor&&!(s.handControl&HAND_NO_IMITATION))for(int i=0;i<s.n;i++)
    if(s.life[i].id==mentor&&s.life[i].palm.decisions){demo=s.life+i;break;}
  uint key=hash(palm_key(a)^((uint)(++h->decisions)*0x28500a65u));
#ifdef LL_DESKTOP
  LL6Decision *decision=watch6&&watch6->decision.tick==s.tick&&a->id==watch6->key.pupil?&watch6->decision:0;
  if(decision){
    decision->hand=demo!=0;
    memcpy(decision->local,z,sizeof decision->local);
    if(demo&&(watch6->omit&LL6_GRIP)){demo=0;watch6->skipped|=LL6_GRIP;}
  }
#endif
#ifdef LL_LAB
  if(lab.noCopy)demo=0;
#endif
  h->distance=0;
  for(int j=0;j<PALM_AXES;j++){
    float *w=h->policy[j],*el=h->elig[j],*base=h->origin[j];
    if(!(s.handControl&HAND_FROZEN)
#ifdef LL_LAB
       &&!lab.freeze
#endif
    ){
      for(int i=0;i<PALM_INPUTS;i++)w[i]=limit(w[i]+step*el[i]+.0003f*(base[i]-w[i]),-2,2);
      if(!j&&demo){
        float n=.044f*a->gene[4]*strength*norm*(demo->palm.shown[0]-sat(palm_dot(w,z)));
        for(int i=0;i<PALM_INPUTS;i++){
          float before=w[i];w[i]=limit(w[i]+n*z[i],-2,2);
#ifdef LL_DESKTOP
          if(decision)decision->change[4]+=__builtin_fabsf(w[i]-before);
#endif
        }
      }
    }
    float mean=palm_dot(w,z),eps=palm_noise(&key),v=sat(mean+.35f*eps);
    if(!j){a->grip=v;h->atBirth=sat(palm_dot(base,z));h->now=sat(mean);}
    else{
      int k=j-1;
      float blend=.32f*strength;
      a->motor[k]+=blend*(v-a->motor[k]);
    }
#ifdef LL_DESKTOP
    if(!j&&decision){
      decision->inherited[4]=h->atBirth;decision->preference[4]=h->now;
      decision->exploration[4]=.35f*eps;decision->sampled[4]=v;
    }
#endif
    float direction=score(eps)*norm*strength;
    for(int i=0;i<PALM_INPUTS;i++){
      el[i]=.84f*el[i]+direction*z[i];
      h->distance+=__builtin_fabsf(w[i]-base[i]);
    }
  }
}
static int palm_valid(const Mote *a){
  const LLPalm *h=&a->palm;
  if(!(a->reach>=.03f&&a->reach<=.97f&&a->power>=.03f&&a->power<=.97f&&
       __builtin_fabsf(a->grip)<=1&&a->holding>=0&&a->holding<=s.materials.count&&
       h->decisions>=0&&h->decisions<=s.tick+1&&h->distance>=0&&h->distance<=265&&
       h->retained>=0&&h->retained<=265&&__builtin_fabsf(h->now)<=1&&__builtin_fabsf(h->atBirth)<=1))return 0;
  if(!bounded(h->shown,PALM_AXES,1.01f)||!bounded(h->local,8,1.01f))return 0;
  for(int j=0;j<PALM_AXES;j++)if(!bounded(h->policy[j],PALM_INPUTS,2)||
    !bounded(h->origin[j],PALM_INPUTS,2)||!bounded(h->elig[j],PALM_INPUTS,32))return 0;
  return 1;
}
