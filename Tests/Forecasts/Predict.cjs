'use strict';
// Enable hooks only in the study copy. Each anchor must occur exactly once.
module.exports=function(file,replace){
    if(file==='Bridge/Core/engine.c'){
        replace('/* TEST:before-brain */',String.raw`static void upcoming(Mote *,const float *);
static float extra_turn(Mote *,float,float,float);
static void issue(Mote *);
static void touch(const Mote *,const Mote *);
static void terminal(const Mote *);`);
        replace('/* TEST:motors-ready */','issue(a);');
        replace('/* TEST:meet */','touch(a,b);');
        replace('/* TEST:before-tide-death */','terminal(a);');
    }
    if(file==='Bridge/Core/brain.h'){
        replace('Mote *teacher=sense(a,sensors);','Mote *teacher=sense(a,sensors);upcoming(a,sensors);');
        replace('a->prior[k]=sat(prior);','if(!k)mu+=extra_turn(a,rate*delta,direction,eps);\n    a->prior[k]=sat(prior);');
    }
};
