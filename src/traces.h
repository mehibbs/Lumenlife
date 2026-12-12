// Afterglow from both signal bands persists in the medium. A creature may
// detect its own trail, another creature's trail, or a mixture. No particular
// reaction affects the reward, and the field consumes no random numbers.
#ifndef LUMEN_TRACES_H
#define LUMEN_TRACES_H
#define TRACE_COLS 60
#define TRACE_ROWS 39
#define TRACE_AREA (TRACE_COLS*TRACE_ROWS)
#if IN < 32
#error "Afterglow needs sensory inputs 28 through 31"
#endif

API(traces) uint traces(void){return OFF(World,traces);}
static int traces_valid(void){
  for(int band=0;band<2;band++)for(int i=0;i<TRACE_AREA;i++){
    float v=s.traces[band][i];
    if(!(v>=0 && v<=1))return 0;
  }
  return 1;
}

// Bilinear deposit and sample on the same cell-centred lattice.
static float trace_patch(float *p,float x,float y,float deposit){
  float u=limit(x*(TRACE_COLS/(float)W)-.5f,0,TRACE_COLS-1);
  float v=limit(y*(TRACE_ROWS/(float)H)-.5f,0,TRACE_ROWS-1);
  int i=(int)mn(u,TRACE_COLS-2),j=(int)mn(v,TRACE_ROWS-2);
  u-=i;v-=j;
  float result=0;
  for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
    float weight=(dx?u:1-u)*(dy?v:1-v);
    float *cell=p+i+dx+(j+dy)*TRACE_COLS;
    result+=weight*(*cell);
    if(deposit>0)*cell=mn(1,*cell+weight*deposit);
  }
  return result;
}

// Diffuse at 4 Hz with reflecting boundaries and a five-second half-life.
// Scratch is overwritten before use, so only the two grids need saving.
static float trace_value(float center,float a,float b,float c,float d){
  float v=.87f*center+.024f*(a+b+c+d);
  return v<.00001f?0:v;
}
static void trace_spread(float *p){
  static float next[TRACE_AREA];
  for(int j=0;j<TRACE_ROWS;j++){
    const float *row=p+TRACE_COLS*j;
    const float *above=j?row-TRACE_COLS:row;
    const float *below=j+1<TRACE_ROWS?row+TRACE_COLS:row;
    float *out=next+TRACE_COLS*j;
    const int last=TRACE_COLS-1;
    out[0]=trace_value(row[0],above[0],below[0],row[0],row[1]);
    for(int i=1;i<last;i++)
      out[i]=trace_value(row[i],above[i],below[i],row[i-1],row[i+1]);
    out[last]=trace_value(row[last],above[last],below[last],row[last-1],row[last]);
  }
  memcpy(p,next,sizeof next);
}
static void traces_step(void){
  if(s.tick%(HZ/4)==0)for(int k=0;k<2;k++)trace_spread(s.traces[k]);
  for(int i=0;i<s.n;i++){
    Mote *a=&s.life[i];
    float pulse=a->calls[3];
    if(pulse!=0 && a->energy>0)
      trace_patch(s.traces[pulse<0],a->x,a->y,(.81f/HZ)*__builtin_fabsf(pulse));
  }
}

// Two forward receptors in body coordinates. Left and right intensities
// remain distinct for each band. Sensitivity rolls off in very bright areas.
static void traces_receive(Mote *a,float *f){
  float dx=cs(a->angle),dy=sn(a->angle),reach=26+24*a->gene[1];
  for(int side=0;side<2;side++){
    float lateral=side?.64f:-.64f;
    float x=a->x+reach*(dx-lateral*dy),y=a->y+reach*(dy+lateral*dx);
    for(int k=0;k<2;k++){
      float v=trace_patch(s.traces[k],x,y,0);
      f[28+2*k+side]=v/(.06f+v);
    }
  }
}
#endif
