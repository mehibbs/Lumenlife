#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef IN
#undef near
#undef far
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#ifdef NDEBUG
#error Enable assertions for the study
#endif
#ifdef CAPACITY_STUDY
// Share the ordinary field study's life records and feeding screen.
#define main survey_main
#include "Social/Survey.c"
#undef main
#else
#include "../LumenCore/LumenCore.c"
#endif

static FILE *table(const char *name,unsigned seed,const char *header){
    char file[96];FILE *fp=NULL;
    sprintf_s(file,sizeof file,"%s-%u.csv",name,seed);
    assert(!fopen_s(&fp,file,"w")&&fp);
    fprintf(fp,"%s\n",header);
    return fp;
}
#ifndef CAPACITY_STUDY
static void begin(LLContext *world,unsigned seed,int social){
    if(social)ll_init_social(world,seed);
    else ll_init_wild(world,seed);
    assert(ll_is_social(world)==social);
}
#endif
static Mote *find_id(int id){
    for(int i=0;i<s.n;i++)if(s.life[i].id==id)return s.life+i;
    return NULL;
}
