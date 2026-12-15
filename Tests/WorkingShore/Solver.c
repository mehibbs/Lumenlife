// Feed the accelerated kernel frozen ordinary geometry, without any world
// steps. This check isolates contact and arbitration from terrain vetoes.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../LumenCore/Core/reed_contact.h"
#ifdef NDEBUG
#error Assertions required
#endif
static LLReedLight slots[REED_LIGHTS];
static LLReedSweep held[MAT_MAX];
static int head[REED_CELLS],nextIndex[REED_LIGHTS],count,seed,tick;
static LLReedLight item(const void *user,int i){(void)user;return slots[i];}
static float flat(const void *user,float x,float y){(void)user;(void)x;(void)y;return -5.f;}
static void flush_scene(FILE *file){
    if(count){
        const LLReedScene scene={tick,head,nextIndex,NULL,item,flat};
        LLReedStats stats;
        LLReedMove out[REED_LIGHTS];
        int n=reed_contacts(held,count,&scene,out,REED_LIGHTS,&stats);
        assert(n>=0&&!stats.unresolved&&!stats.blocked);
        for(int i=0;i<n;i++){
            const LLReedMove *m=out+i;
            assert(!i||m->light>out[i-1].light);
            assert(m->generation==(unsigned)m->birth+1&&m->expires==(m->birth/16+87)*16);
            fprintf(file,"%d,%d,%d,%d,%d,%d,%d,%d,%.17g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                seed,tick,m->piece,m->born,m->holder,m->light,m->birth,m->contenders,
                m->time,m->along,m->contactX,m->contactY,m->x1,m->y1);
        }
    }
    count=0;
    memset(head,-1,sizeof head);
    memset(slots,0,sizeof slots);
}
int main(void){
    FILE *file=NULL,*source=NULL;
    assert(!fopen_s(&source,"Pairs.csv","r")&&source);
    assert(!fopen_s(&file,"Solver.csv","w")&&file);
    fputs("seed,tick,reed,born,actor,light,birth,contenders,time,z,cx,cy,x,y\n",file);
    char line[2048];
    assert(fgets(line,sizeof line,source));
    int pairs=0;
    while(fgets(line,sizeof line,source)){
        int run,t,actor,piece,born,id,birth;
        float x,y,a,u,v,b,h,width,lx,ly;
        int n=sscanf_s(line,"%d,%*d,%d,%d,%*d,%d,%d,%*d,%*d,%d,%d,"
            "%f,%f,%f,%f,%f,%f,%f,%f,%*f,%f,%f,",
            &run,&t,&actor,&piece,&born,&id,&birth,&x,&y,&a,&u,&v,&b,&h,&width,&lx,&ly);
        assert(n==17&&strchr(line,'\n')&&piece>0&&piece<=MAT_MAX&&id>0&&id<=REED_LIGHTS);
        if(seed!=run||tick!=t){
            flush_scene(file);
            seed=run;tick=t;
        }
        if(!count||held[count-1].piece!=piece){
            assert(count<MAT_MAX);
            held[count++]=(LLReedSweep){t,piece,REED_HELD,h,width,{x,y,a,born,actor},{u,v,b,born,actor}};
        }
        int i=id-1;
        if(!slots[i].type){
            // Legacy ordinary has no generation counter. Birth+1 is a
            // nonzero, per-slot surrogate exclusively in this frozen scene.
            slots[i]=(LLReedLight){lx,ly,1,birth,(unsigned)birth+1};
            int cell=(int)(lx/120)+15*(int)(ly/120);
            assert(cell>=0&&cell<REED_CELLS);
            nextIndex[i]=head[cell];head[cell]=i;
        }
        assert(slots[i].x==lx&&slots[i].y==ly&&slots[i].birth==birth);
        pairs++;
    }
    flush_scene(file);
    assert(!ferror(source)&&!fclose(source)&&!ferror(file)&&!fclose(file));
    printf("Read %d frozen candidate pairs\n",pairs);
    return 0;
}
