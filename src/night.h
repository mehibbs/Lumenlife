// The light cycle begins twelve seconds after the first sustained landing.
// It depends only on the world clock. Rewinding, changing lenses and pausing
// therefore give exactly the same food and sensing conditions.
#ifndef LUMEN_NIGHT_H
#define LUMEN_NIGHT_H

static float darkness(void){
  if(s.firstLand<=0 || s.firstLand>=s.tick || s.tick-s.firstLand<=12*HZ)return 0;
  int span=360*HZ,phase=(s.tick-s.firstLand-12*HZ)%span;
  // sin^2(pi * phase / period) = (1 - cos(tau * phase / period)) / 2.
  // Fold to a quarter wave before evaluation to keep float error small.
  if(phase>span/2)phase=span-phase;
  float x=phase*(PI/(360*HZ)),q=x*x;
  float sine=x*(1-q*(1.f/6-q*(1.f/120-q*(1.f/5040-q*(1.f/362880-q/39916800)))));
  return mn(1,sq(sine));
}
API(daylight) float daylight(void){return 1-.885f*darkness();}

// Recompute this scratch value at the start of every step, before any read.
// It isn't additional world state. daylight() also works immediately after
// importing a snapshot, before taking its first step.
static float night;

// Nutrients gather by the waterline at night. Use the current tide so the
// enriched band moves with the shore. Fertility already controls the spatial
// distribution of arriving motes and pearls, so their total rate is unchanged.
static void night_grow(void){
  if(!night)return;
  const float level=coast();
  for(int j=0;j<HAB_ROWS;j++)for(int i=0;i<HAB_COLS;i++){
    float x=(i+.5f)*(W/(float)HAB_COLS),y=(j+.5f)*(H/(float)HAB_ROWS);
    float h=elevation(x,y)-level;
    float shoal=mx(0,1-__builtin_fabsf(h+8)/24);
    float upland=limit((h-8)/36,0,1);
    float *f=&s.fertility[i+j*HAB_COLS];
    *f+=night*(.023f*shoal*(1-*f)-.016f*upland*(*f));
  }
}
#endif
