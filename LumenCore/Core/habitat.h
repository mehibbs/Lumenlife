// Habitat module. World.fertility is the complete dynamic state. The three
// shifting nutrient sources use only seeded terrain and the simulation clock.
// The field changes where new lights appear, never how many arrive.
#ifndef LUMEN_HABITAT_H
#define LUMEN_HABITAT_H
#define HAB_COLS 12
#define HAB_ROWS 8
#define HAB_COUNT (HAB_COLS * HAB_ROWS)

API(fertility) uint fertility(void){return OFF(World,fertility);}

static int habitat_valid(void){
  for(int i=0;i<HAB_COUNT;i++)
    if(!(s.fertility[i]>=0 && s.fertility[i]<=1))return 0;
  return 1;
}

static float habitat_wave(int period,int offset){
  int ticks=HZ*period;
  return sn(((s.tick%ticks+ticks*offset/256)%ticks)*(TAU/ticks)-PI);
}

static void habitat_grow(float rate){
  // Sources take different paths over 2–5 minutes. Each also has a slow
  // recovery lag, so the most fertile patch trails its moving source.
  float x[3],y[3];
  for(int k=0;k<3;k++){
    x[k]=2.f+4.f*k+1.93f*habitat_wave(147+37*k,topo[701*k]);
    y[k]=4.f+3.41f*habitat_wave(211+29*k,topo[913*k+5]);
  }
  for(int j=0;j<HAB_ROWS;j++)for(int i=0;i<HAB_COLS;i++){
    float peak=0;
    for(int k=0;k<3;k++)
      peak=mx(peak,1.f-d2(i+.5f,j+.5f,x[k],y[k])/11.f);
    float target=.085f+.915f*peak*peak;
    float *f=&s.fertility[i+j*HAB_COLS];
    *f=limit(*f+(target-*f)*rate,0,1);
  }
}
static void habitat_init(void){habitat_grow(1.f);}
static void habitat_step(void){habitat_grow(.092f);}

// Sample and deplete the same bilinear footprint. Moving across a cell edge
// should not abruptly change food density or place the cost in another cell.
static float habitat_sample(float x,float y,float cost){
  float u=limit(x*(HAB_COLS/(float)W)-.5f,0,HAB_COLS-1);
  float v=limit(y*(HAB_ROWS/(float)H)-.5f,0,HAB_ROWS-1);
  int i=(int)mn(u,HAB_COLS-2),j=(int)mn(v,HAB_ROWS-2);
  u-=i;v-=j;
  float result=0;
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
    float weight=(dx?u:1-u)*(dy?v:1-v);
    float *f=&s.fertility[(j+dy)*HAB_COLS+i+dx];
    result+=*f*weight;
    if(cost>0)*f=mx(0,*f-weight*cost);
  }
  return result;
}

static void habitat_used(float x,float y,int type){
  /* TEST:before-habitat-use */
  habitat_sample(x,y,type==2?.28f:.12f);
  /* TEST:after-habitat-use */
}

static void habitat_site(float *x,float *y){
  // Weighted reservoir sampling has bounded cost even when the field is
  // exhausted. Keep a small background chance in every cell for explorers.
  float sum=0;
  for(int k=0;k<8;k++){
    float px=k?32+rnd()*(W-64):*x;
    float py=k?32+rnd()*(H-64):*y;
    float weight=.037f+sq(habitat_sample(px,py,0));
    if(frontier())weight*=1.f+0.72f*limit((elevation(px,py)-coast()-4)/16,0,1);
    sum+=weight;
    if(k && rnd()*sum<weight){*x=px;*y=py;}
  }
}
#endif
