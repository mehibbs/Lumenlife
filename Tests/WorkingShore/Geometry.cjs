// Independent reference in native XY. Linear centre, shortest rigid rotation
// between the two saved poses, round caps. Width is a diameter, as in mat_bind.
'use strict';
const assert=require('node:assert/strict');
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x));
function sweep(p){
    const dx=p.x1-p.x0,dy=p.y1-p.y0;
    const angle=p.a1-p.a0,w=Math.atan2(Math.sin(angle),Math.cos(angle));
    const h=p.half,x=p.x-p.x0,y=p.y-p.y0;
    const speed=Math.hypot(dx,dy)+h*Math.abs(w);
    const span=Math.max(Math.hypot(x,y),Math.hypot(x-dx,y-dy))+h;
    // For each fixed material coordinate z, |z| <= h, the second derivative
    // of squared distance is <= 2*bound. Bound its dip below the chord by
    // bound * dt^2 / 4. The same lower bound holds for the minimum over z,
    // including transitions between either cap and the middle of the reed.
    const bound=speed*speed+span*h*w*w;
    function distance(t){
        const ax=Math.cos(p.a0+w*t),ay=Math.sin(p.a0+w*t);
        const u=x-dx*t,v=y-dy*t,z=clamp(u*ax+v*ay,-h,h);
        return (u-z*ax)**2+(v-z*ay)**2;
    }
    const start=distance(0),end=distance(1);
    let best=Math.min(start,end),time=start<=end?0:1;
    function refine(l,a,r,b){
        if(Math.min(a,b)-bound*(r-l)**2/4>=best-1e-7)return;
        const m=(l+r)*.5,d=distance(m);
        if(d<best){best=d;time=m}
        refine(l,a,m,d);
        refine(m,d,r,b);
    }
    refine(0,start,1,end);
    function first(extra){
        const radius2=(p.width*.5+extra)**2;
        if(start<=radius2)return 0;
        if(best>radius2+1e-7)return null;
        // Left-to-right interval search also catches a pass through the
        // interior with both end poses clear, and multiple local minima.
        function find(l,a,r,b){
            if(a<=radius2)return l;
            if(Math.min(a,b)-bound*(r-l)**2/4>radius2)return null;
            if(r-l<1e-9)return b<=radius2?r:null;
            const m=(l+r)*.5,d=distance(m);
            return find(l,a,m,d)??find(m,d,r,b);
        }
        return find(0,start,1,end);
    }
    function motion(t){
        const ax=Math.cos(p.a0+w*t),ay=Math.sin(p.a0+w*t);
        const u=x-dx*t,v=y-dy*t,z=clamp(u*ax+v*ay,-h,h);
        const vx=dx-z*w*ay,vy=dy+z*w*ax,rate=Math.hypot(vx,vy);
        const rx=p.hx-p.x,ry=p.hy-p.y,scale=rate*Math.hypot(rx,ry);
        const dot=vx*rx+vy*ry;
        const distanceToAxis=Math.hypot(u-z*ax,v-z*ay);
        return {t,z,tip:+(Math.abs(z)===h),vx,vy,rate,
            closing:distanceToAxis?((u-z*ax)*vx+(v-z*ay)*vy)/distanceToAxis:null,
            angle:scale?Math.acos(clamp(dot/scale,-1,1)):null};
    }
    return {moving:speed>0,clearance:Math.sqrt(best)-p.width/2,time,first,motion};
}
function fixtures(){
    const base={x0:0,y0:0,a0:0,x1:0,y1:0,a1:0,half:20,width:8,x:0,y:0,hx:30,hy:0};
    const fixed=sweep(base);
    assert.equal(fixed.first(0),0);
    assert(!fixed.moving);
    assert.equal(fixed.motion(0).angle,null);
    for(const sign of [-1,1]){
        const pull=sweep({...base,x0:-40*sign,x1:-10*sign,hx:30*sign});
        assert(Math.abs(pull.first(0)-16/30)<1e-8);
        assert.equal(pull.motion(pull.first(0)).angle,0);
        const across=sweep({...base,y0:-10*sign,y1:10*sign});
        assert(Math.abs(across.first(0)-.3)<1e-8);
        assert.equal(across.motion(.3).angle,Math.PI/2);
        const miss=sweep({...base,x:24.001*sign,y0:-5,y1:5});
        assert.equal(miss.first(0),null);
        assert(Math.abs(miss.clearance-.001)<1e-7);
        const rotation=sweep({...base,x:22*sign,a0:-1.2,a1:1.2});
        assert(rotation.first(0)>0&&rotation.first(0)<.5);
        assert.equal(rotation.motion(rotation.first(0)).tip,1);
        const wrap=sweep({...base,a0:3.1*sign,a1:-3.1*sign,y:20});
        assert.equal(wrap.first(7),null);
    }
    console.log('PASS mirrored pulls, lateral transit, tips, misses, rotation, wrap and stationary overlap');
}
module.exports={sweep,fixtures};
