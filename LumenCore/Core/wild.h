// Wild shore physiology and read-only observations. All per-life state is
// indexed by the corresponding live slot and travels on swap removal. Only
// the feeding ledger and event ring are populated in classic worlds.
#ifndef LUMEN_WILD_H
#define LUMEN_WILD_H
static TideBody *tide_body(Mote *a){return &activeContext->tide.bodies[slot(a)];}
static int wild_sea(void){return activeContext->tide.wild;}
static void tide_beat(int kind,Mote *a,int peer,float x,float y,float value){
  Tide *t=&activeContext->tide;
  t->beats[t->head]=(LLBeat){s.tick,kind,a->id,peer,x,y,value};
  t->head=(t->head+1)%LL_BEATS;
  if(t->count<LL_BEATS)t->count++;
}

// Separate deterministic mutation stream. No decisions, objectives or
// behavioural categories are assigned here. Founders vary independently.
static void tide_birth(Mote *a,Mote *p){
  TideBody *v=tide_body(a);
  memset(v,0,sizeof *v);
  if(p)tide_beat(LL_BUD,a,p->id,a->x,a->y,a->energy);
  if(!wild_sea())return;
  uint key=hash(activeContext->seed^((uint)a->id*0x9e3779b9u));
  for(int i=0;i<TIDE_GENES;i++){
    key=hash(key+0x7f4a7c15u);
    float offset=(key>>8)*(2.f/16777216.f)-1;
    float delta=(key&31)? .084f:.28f;
    v->genes[i]=p?limit(tide_body(p)->genes[i]+offset*delta,0,1):.50f+.46f*offset;
  }
}
static void tide_remove(int at,int last){
  TideBody *v=activeContext->tide.bodies;
  if(at!=last)v[at]=v[last];
  memset(&v[last],0,sizeof v[last]);
}
static float tide_juvenile(Mote *a){
  return mx(0,1-(float)(s.tick-a->birth)/maturity(a));
}
static int tide_soft(Mote *a){return a->parent && s.tick-a->birth<4*HZ;}

// Opaque mantle trades speed for protection. A high pace can put on a
// short spurt, paid from a muscular reserve that recharges at low pace.
static float tide_swim(Mote *a,float pace){
  TideBody *v=tide_body(a);
  float level=limit((pace-1.07f)*2.f,0,1);
  float boost=level*v->genes[TIDE_BURST]*mx(0,1-v->fatigue);
  v->fatigue=limit(v->fatigue+(.53f*boost-.22f*(1-level))/HZ,0,1);
  v->effort=boost;
  return 1.045f-.137f*v->genes[TIDE_PLATE]+.51f*boost;
}
static float tide_cost(Mote *a){
  TideBody *v=tide_body(a);
  float h=elevation(a->x,a->y)-coast();
  float dry=limit((h-32)/26,0,1);
  return (.049f*dry+.021f*sq(v->genes[TIDE_VEIL])+.017f*sq(v->genes[TIDE_ROT])+
          .024f*sq(v->genes[TIDE_FANG])+.34f*sq(v->effort))/HZ;
}
static float tide_nutrition(Mote *a,Light *p,float base){
  if(!wild_sea())return base;
  float *g=tide_body(a)->genes;
  float h=elevation(p->x,p->y)-coast();
  float habitat=h < -24 ? 1+.24f*night : h<=8 ? 1.16f : h<=32 ? 1.09f : .94f;
  /* TEST:before-food-traits */
  return base*habitat*(1.21f-.31f*g[TIDE_FANG]-.083f*g[TIDE_ROT]);
}
static float tide_draw(Mote *a,Mote *b,float raw){
  // A fresh bud can still receive a gift. Neither side may drain through
  // its membrane. Young bodies then develop full force over maturation.
  if(tide_soft(a)||tide_soft(b))return 0;
  float fang=tide_body(a)->genes[TIDE_FANG],plate=tide_body(b)->genes[TIDE_PLATE];
  return raw*(.53f+1.5f*fang)*(1-.53f*plate)*(1-.56f*tide_juvenile(a));
}
static float tide_conversion(Mote *a){
  return .50f+.47f*tide_body(a)->genes[TIDE_FANG];
}

// Light signals can give away a dim silhouette. At close range physical
// contact remains perceptible. No target's steering or fate is set here.
static int tide_visible(Mote *target,float distance2,float vision){
  if(distance2<=sq(44))return 1;
  float glow=limit(__builtin_fabsf(target->calls[3])+target->flash,0,1);
  float slow=mx(0,1-(sq(target->vx)+sq(target->vy))/sq(55));
  float height=elevation(target->x,target->y)-coast();
#ifndef LL_TEST_COVER_BONUS
#define LL_TEST_COVER_BONUS() .16f
#endif
  float cover=height>=-24&&height<=8?LL_TEST_COVER_BONUS():0;
#undef LL_TEST_COVER_BONUS
  float conceal=tide_body(target)->genes[TIDE_VEIL]*(.09f+.32f*slow+cover);
  float range=vision*(1-(.32f*night+conceal)*(1-glow));
#ifdef LL_TEST_VISIBILITY
  return LL_TEST_VISIBILITY(height,distance2,range);
#else
  return distance2<sq(range);
#endif
}

// A pursuit is a retrospective observation, never an action or reward.
// Sample at decisions. Require a sustained closing course on the same
// visible body, its own movement away, then an actual discharge on contact.
// Neither a bump nor standing over a newborn is evidence of a pursuit.
static void tide_course(Mote *a,Mote *b){
  TideBody *v=tide_body(a);
  if(!b){v->track=0;return;}
  float x=b->x-a->x,y=b->y-a->y,d=root(x*x+y*y);
  float closing=x*a->vx+y*a->vy;
  float outward=x*b->vx+y*b->vy;
  if(closing<d*8 || (x*cs(a->angle)+y*sn(a->angle))<d*.55f){v->track=0;return;}
  if(v->track!=b->id||d>v->lastRange+1.f){
    v->track=b->id;v->start=s.tick;v->initialRange=d;
    v->along=0;
  }
  v->along+=outward>d*3;
  v->lastRange=d;
}
static void tide_attack(Mote *a,Mote *b,float credited){
  TideBody *v=tide_body(a);
  float range=root(d2(a->x,a->y,b->x,b->y));
  int followed=v->track==b->id&&s.tick-v->start>=18&&v->initialRange-range>20&&v->along>=2;
  v->track=0;
  if(followed)v->pursuits++;
  if(b->energy<=0)tide_body(b)->drainer=a->id;
  tide_beat(followed?LL_PURSUIT:LL_TAKE,a,b->id,b->x,b->y,credited);
}

// The remaining tissue holds part of the body's structural investment
// and whatever energy is left at death. Return unconsumed tissue to the
// same fertility grid that drives subsequent light placement.
static void tide_return(const TideFall *fall,float amount){
  float x=limit(fall->body.x*HAB_COLS/W,0,HAB_COLS-1);
  float y=limit(fall->body.y*HAB_ROWS/H,0,HAB_ROWS-1);
  float *f=&s.fertility[(int)y*HAB_COLS+(int)x];
  *f=mn(1,*f+.026f*amount);
}
static void tide_clear(int i){
  Tide *t=&activeContext->tide;
  int last=--t->falls;
  if(i!=last)t->fall[i]=t->fall[last];
  memset(&t->fall[last],0,sizeof t->fall[last]);
}
static void tide_death(Mote *a){
  Tide *t=&activeContext->tide;
  tide_beat(LL_LOSS,a,tide_body(a)->drainer,a->x,a->y,a->energy>0);
  if(!wild_sea())return;
  if(t->falls==LL_REMAINS){
    int first=0;
    for(int i=1;i<t->falls;i++)if(t->fall[i].tick<t->fall[first].tick)first=i;
    tide_return(&t->fall[first],t->fall[first].mass);
    tide_clear(first);
  }
  TideFall *fall=&t->fall[t->falls++];
  fall->body=(LLRemains){a->id,a->clan,a->x,a->y,rBody(a),a->hue,1};
  fall->tick=s.tick;
  fall->mass=.84f*rBody(a)+.32f*mx(0,a->energy);
}
static void tide_decay(void){
  Tide *t=&activeContext->tide;
  for(int i=t->falls-1;i>=0;i--){
    TideFall *fall=&t->fall[i];
    int remaining=52*HZ-(s.tick-fall->tick);
    float fraction=mn(1,HZ/mx(1,remaining+HZ));
    float loss=fall->mass*fraction;
    tide_return(fall,loss);
    fall->mass-=loss;
    fall->body.fresh=mx(0,remaining/(52.f*HZ));
    if(remaining<=0){tide_return(fall,fall->mass);tide_clear(i);}
  }
  for(int j=0;j<HAB_ROWS;j++)for(int i=0;i<HAB_COLS;i++){
    float h=elevation((i+.5f)*W/HAB_COLS,(j+.5f)*H/HAB_ROWS)-coast();
    float *f=&s.fertility[i+j*HAB_COLS];
    if(h>=-24&&h<=8)*f+=.014f*(1-*f);
    else if(h>32)*f*=.976f;
  }
}
static LLRemains *tide_scent(Mote *a,float maxDist2){
  // The stronger nearby source occupies the existing solitary food sensor.
  // The animal must still produce its own steering and make contact.
  Tide *t=&activeContext->tide;
  LLRemains *best=NULL;
  float reach=.24f+.76f*tide_body(a)->genes[TIDE_ROT];
  for(int i=0;i<t->falls;i++){
    LLRemains *b=&t->fall[i].body;
    float cost=d2(a->x,a->y,b->x,b->y)/sq(reach*(.57f+.43f*b->fresh));
    if(cost<maxDist2){best=b;maxDist2=cost;}
  }
  return best;
}

static int tide_valid(void){
  Tide *t=&activeContext->tide;
  if(t->wild<0||t->wild>1||t->head<0||t->head>=LL_BEATS||t->count<0||t->count>LL_BEATS||
     t->falls<0||t->falls>LL_REMAINS)return 0;
  for(int i=0;i<s.n;i++){
    TideBody *v=&t->bodies[i];
    for(int j=0;j<TIDE_GENES;j++)if(!(v->genes[j]>=0&&v->genes[j]<=1))return 0;
    if(!(v->fatigue>=0&&v->fatigue<=1&&v->effort>=0&&v->effort<=1&&v->gathered>=0&&
         v->stolen>=0&&v->recycled>=0&&v->pursuits<=s.life[i].raids))return 0;
  }
  for(int i=0;i<t->falls;i++){
    LLRemains *b=&t->fall[i].body;
    if(!(b->id>0&&b->clan>=0&&b->clan<K&&b->x>=0&&b->x<=W&&b->y>=0&&b->y<=H&&
         b->fresh>0&&b->fresh<=1&&t->fall[i].mass>0&&t->fall[i].mass<100))return 0;
  }
  return 1;
}
#endif
