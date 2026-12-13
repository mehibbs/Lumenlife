// A separate, disposable test target. Never linked into the game.
#include "../src/engine.c"

// Exercise exactly the shipped controller with no contact, movement, mentor
// or ecological selection. Flags are only for paired experimental controls.
// 1 freezes actor readout, 2 freezes hidden weights, 4 freezes critic.
API(trial) float trial(int frozen,int sensor,float cue,float reward){
  Mote *a=&s.life[0];
  float x[IN]={1};
  if(sensor>0&&sensor<IN)x[sensor]=cue;
  else if(sensor<0)for(int i=1;i<IN;i++)x[i]=cue*((i*17+s.tick)%31-15)/15.f;
  if(frozen&1)memset(a->elig,0,sizeof a->elig);
  if(frozen&2)memset(a->hiddenTrace,0,sizeof a->hiddenTrace);
  if(frozen&4)memset(a->trace,0,sizeof a->trace);
  a->reward=reward;
  s.tick+=6;
  respond(a,x,0);
  return a->motor[0];
}

// Derivative of an arbitrary linear combination of memory activations
// through the saved four-step window, starting with zero eligibility.
API(gradient) uint gradient(void){
  Mote *a=&s.life[0];
  float mix[HID];
  for(int j=0;j<HID;j++)mix[j]=(j-4.5f)*.13f;
  memset(a->hiddenTrace,0,sizeof a->hiddenTrace);
  assign_hidden(a,mix);
  return (uint)(usize)a->hiddenTrace;
}
