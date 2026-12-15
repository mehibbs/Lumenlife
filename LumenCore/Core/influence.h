// Transient environmental changes. The player only specifies an area.
// Inputs take effect on the current tick, including while the world is paused.
#define ZONE_RADIUS 159
static float influenceAt(float x,float y,int kind){
  float v=0;
  for(int i=0;i<MAX_ZONES;i++){
    Zone *z=s.zones+i;
    if(z->type==kind && s.tick<z->end){
      const float q=1-d2(z->x,z->y,x,y)/sq(ZONE_RADIUS);
      if(q>0)v=mx(v,mn(1,q*2.5f));
    }
  }
  return v;
}
static void flowering(Zone *z){
  float angle=rnd()*TAU-PI,d=root(rnd())*(ZONE_RADIUS-12);
  spawnLight(1,limit(z->x+cs(angle)*d,25,W-25),limit(z->y+sn(angle)*d,25,H-25));
}
static void zone_step(void){
  if(s.charges<3){
    if(++s.recharge>=28*HZ){s.charges++;s.recharge=0;}
  }
  for(int k=0;k<MAX_ZONES;k++){
    Zone *z=s.zones+k;
    if(z->end<=s.tick){z->type=0;continue;}
    if(z->type==1 && !((s.tick-z->start)%(2*HZ)))flowering(z);
  }
}
API(zones) uint zones(void){return OFF(World,zones);}
API(stock) uint stock(void){return OFF(World,charges);}
API(influence) int influence(int kind,float x,float y){
  if(kind<1 || kind>3 || !(x>=0 && y>=0 && x<=W && y<=H) || s.charges<=0)return 0;
  for(int k=0;k<MAX_ZONES;k++){
    Zone *z=s.zones+k;if(z->end>s.tick)continue;
    *z=(Zone){kind,s.tick,s.tick+(kind==3?18:25)*HZ,x,y};
    s.charges--;
    if(kind==1)for(int i=0;i<8;i++)flowering(z);
    if(kind==3)for(int i=0;i<FOOD;i++){
      Light *p=s.lights+i;
      if(p->type==1 && d2(p->x,p->y,x,y)<sq(ZONE_RADIUS)){
        /* TEST:light-blighted */
        p->type=0;
      }
    }
    record(BLOOM+kind-1,0,0,k);
    Event *e=&s.events[(s.logN-1)%LOG];e->x=x;e->y=y;
    return 1;
  }
  return 0;
}
