'use strict';
// Enable hooks only in the study copy. Each anchor must occur exactly once.
module.exports=function(file,replace){
    if(file==='LumenCore/Core/engine.c'){
        replace('/* TEST:before-brain */',String.raw`static void upcoming(Mote *,const float *);
static float extra_turn(Mote *,float,float,float);
static void issue(Mote *);
static void touch(const Mote *,const Mote *);
static void terminal(const Mote *);`);
        replace('/* TEST:motors-ready */','issue(a);');
        replace('/* TEST:meet */','touch(a,b);');
        replace('/* TEST:before-tide-death */','terminal(a);');
    }
    if(file==='LumenCore/Core/brain.h'){
        const after='#ifdef LL_TEST_AFTER_SENSE';
        const turn='#ifdef LL_TEST_TURN';
        replace(after,'#define LL_TEST_AFTER_SENSE(actor,inputs) upcoming(actor,inputs)\n'+after);
        replace(turn,'#define LL_TEST_TURN(actor,axis,mean,step,score,noise) if(!(axis)) (mean)+=extra_turn(actor,step,score,noise)\n'+turn);
    }
};
