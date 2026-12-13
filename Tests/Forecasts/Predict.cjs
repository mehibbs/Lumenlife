'use strict';
// No hooks in the distributed engine. Each anchor must occur exactly once.
module.exports=function(file,replace){
    if(file==='Bridge/Core/engine.c'){
        replace('#include "brain.h"',String.raw`static void upcoming(Mote *,const float *);
static float extra_turn(Mote *,float,float,float);
static void issue(Mote *);
static void touch(const Mote *,const Mote *);
static void terminal(const Mote *);
#include "brain.h"`);
        const palm='if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);';
        replace(palm,palm+'\n    issue(a);');
        replace('if(d<sq(sep+9))meet(a,b);','if(d<sq(sep+9)){touch(a,b);meet(a,b);}');
        replace('tide_death(a);','terminal(a);tide_death(a);');
    }
    if(file==='Bridge/Core/brain.h'){
        replace('Mote *teacher=sense(a,sensors);','Mote *teacher=sense(a,sensors);upcoming(a,sensors);');
        replace('a->prior[k]=sat(prior);','if(!k)mu+=extra_turn(a,rate*delta,direction,eps);\n    a->prior[k]=sat(prior);');
    }
};
