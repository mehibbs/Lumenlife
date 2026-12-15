// Two local light bands. The sender evolves what elicits each band. The
// recipient learns how to interpret it through the ordinary decision policy.
// All state lives in Mote so replay needs no extra signalling log.
#ifndef LUMEN_SIGNALS_H
#define LUMEN_SIGNALS_H
#if IN < 14
#error "Signals require two free sensory inputs at indices 12 and 13"
#endif

static void signals_birth(Mote *a,Mote *parent){
  // Keep signal mutations off the world's random stream for controlled tests.
  uint key=hash(s.rng^(uint)a->id);
  for(int i=0;i<3;i++){
    key=hash(key+0x9e3779b9u);
    float u=(key>>8)*(2.f/16777216.f)-1;
    a->calls[i]=parent ? limit(parent->calls[i]+.135f*u,-1,1) : u;
  }
  a->calls[3]=0;
}

// Synchronous emission pass before any decisions on this tick.
static void signals_step(Mote *a){
  float atCore=0;
  if((uint)a->light<FOOD){
    Light *p=&s.lights[a->light];
    if(p->type==2 && p->birth==a->lightBirth)
      atCore=mx(0,1-d2(a->x,a->y,p->x,p->y)/sq(86));
  }
  float *c=a->calls;
  float drive=.68f*a->motor[3]+.46f*(c[0]*a->flash+c[1]*a->injury+c[2]*atCore);
  float pulse=limit(.85f*c[3]+.22f*drive,-1,1);
  c[3]=__builtin_fabsf(pulse)<.008f ? 0 : pulse;
  // Bright pulses have a metabolic cost. They confer no automatic reward.
  float cost=(.18f/HZ)*sq(c[3]);
  a->energy-=cost;
  a->reward-=cost;
#ifdef LL_LAB
  lab.light+=cost;
  /* TEST:signal-cost */
#endif
}

static void signals_receive(Mote *a,float *f){
  // Dusk reveals more distant light in both bands. Even at midnight the
  // longest reach is less than 240 units, within the existing 2-cell search.
  float pos=0,neg=0,range=(120+66*a->gene[1])*(1+.24f*night),inv=1/sq(range);
  int z=grid(a->x,a->y);
  for(int y=mx(0,z/15-2);y<=mn(9,z/15+2);y++)
  for(int x=mx(0,z%15-2);x<=mn(14,z%15+2);x++)
    for(int i=bodyHead[y*15+x];i>=0;i=bodyNext[i]){
      Mote *b=&s.life[i];
#ifdef LL_TEST_PULSE
      float p=LL_TEST_PULSE(a,b,b->calls[3]);
#else
      float p=b->calls[3];
#endif
      if(!p||b==a||b->energy<=0)continue;
      float gain=1-d2(a->x,a->y,b->x,b->y)*inv;
      if(gain<=0)continue;
      if(p>0)pos+=gain*p;else neg-=gain*p;
    }
  // Opposite bands can coexist. Crowds cannot overwhelm the policy.
  f[12]=pos/(.5f+pos);
  f[13]=neg/(.5f+neg);
}
#endif
