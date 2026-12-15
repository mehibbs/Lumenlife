// A shallow reef becomes a terrestrial habitat. The shared 181x118 grid is
// continuous across sample boundaries. One grid interval is 10 world units.
static float elevation(float x,float y){
  float px=limit(x*.1f,0,GW-1.001f),py=limit(y*.1f,0,GH-1.001f);
  int i=(int)px,j=(int)py,k=i+j*GW;
  float u=px-i,v=py-j;
  return (topo[k]*(1-u)+topo[k+1]*u)*(1-v)+(topo[k+GW]*(1-u)+topo[k+GW+1]*u)*v;
}
static int coast(void){
  if(s.tick<180*HZ)return 256;
  float elapsed=s.tick/(float)HZ-180;
  float shelf=frontier()?mn(16.f,(s.tick-s.firstLand)*(.20f/HZ)):0.f;
  return (int)limit(256-mn(86,elapsed*2.25f)-.196f*elapsed-shelf,136.f-shelf,256);
}
static int land(float x,float y){return elevation(x,y)>coast();}
// The actual collision radius. Sampling points have no effect on the RNG.
static float shoreRadius(Mote *a){
  return (7.4f+9*a->gene[2])*(.65f+.35f*mn(1,(s.tick-a->birth)/(float)(int)((23+13*a->gene[2])*HZ)));
}
static float dryArea(Mote *a){
  float x=a->x,y=a->y,r=shoreRadius(a),h=elevation(x,y)-coast();
  // Sample a body-relative support disk. Nine sites, soft at the edges.
  if(coast()==256)return 0;
  float edge=.17f*r,scale=.5f/edge;
  float sum=2.f*limit(.5f+scale*h,0.f,1.f);
  for(int k=0;k<8;k++){
    float q=k*TAU*.125f-PI;
    sum+=limit(.5f+scale*(elevation(x+r*cs(q),y+r*sn(q))-coast()),0.f,1.f);
  }
  return sum*.1f;
}
static int legs(Mote *a){
  return 2+(int)(3*(.65f*a->gene[5]+.35f*a->gene[2]));
}
// Medium, body and slope jointly determine effective velocity. No controller
// receives a target, path or special reward for reaching the shore.
static float locomotion(Mote *a,float freeSpeed,int on,float support){
  const float foot=a->gene[5],turn=a->motor[0];
  float strength=limit((support-.24f)*1.53f,0,1);
  a->stance=limit(a->stance+limit(strength-a->stance,-.105f,.085f),0,1);
  if(on){
    a->landTicks++;a->run++;
    if(!a->shore && a->run>=48){
      a->shore=s.tick;
      if(!s.firstLand){s.firstLand=s.tick;record(ASHORE,a,0,legs(a));}
    }
  }else a->run=0;
  a->walking=on;
  float wet=1-.14f*foot;
  float factor=wet;
  if(a->stance>0){
    float dx=cs(a->angle),dy=sn(a->angle);
    float rise=(elevation(a->x+7*dx,a->y+7*dy)-elevation(a->x-7*dx,a->y-7*dy))/14;
    float stride=sn(diff((a->walkCycle-(int)a->walkCycle)*TAU*2-PI));
    float dry=(.32f+.66f*foot+.048f*(legs(a)-2))*(1+.113f*stride);
    dry*=limit(1-.34f*mx(0,rise)*(1-foot)-.12f*turn*turn,.55f,1);
    if(frontier())dry*=1.f-(1.f-0.52f)*shoreBlend();
    factor+=(dry-wet)*a->stance;
  }
  float edge=4*support*(1-support);
  return freeSpeed*factor*(1-.57f*edge*shoreBlend());
}
static void travel(Mote *a,float x,float y){
  float d=root(sq(a->x-x)+sq(a->y-y));
  a->travel+=d;
  if(a->walking){
    float stride=1.12f*(frontier()?(7.4f+9.f*a->gene[2]):(11.25f+13.5f*a->gene[2]))*(.65f+.35f*mn(1,(s.tick-a->birth)/((23+13*a->gene[2])*HZ)));
    a->walkCycle+=d/stride;
  }
}
