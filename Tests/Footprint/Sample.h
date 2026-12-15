#pragma once
// Private, same-build exchange between the instrumented reader and the
// geometric analysis. Only numeric CSV tables are part of the archive.
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "LumenCore/LumenCore.c"

enum { END_TICK=28800, RADIUS=96, SITE_COUNT=3, SNAP=0, LOOSE=1, ADDITION=2 };
typedef struct {int seed,number,epoch,enrol;float x,y;} Site;
static const Site sites[]={
    {71014,4,2,20445,1591.83997f,532.197144f},
    {71014,3,2,18679,1463.7804f,353.706787f},
    {71012,2,1,9853,1418.34119f,571.071228f}
};
typedef struct {
    int site,epoch,tick,kind,fine,level,count;
    LLRelease release;
    LLShoreReed peer[MAT_LINKS];
    LLFrond reeds[MAT_MAX];
    Light lights[FOOD];
} Frame;
static int inside(const Site *site,float x,float y){
    return d2(site->x,site->y,x,y)<=RADIUS*RADIUS;
}
static FILE *open_file(const char *name,const char *mode){
    FILE *file=NULL;
    assert(!fopen_s(&file,name,mode)&&file);
    return file;
}
static FILE *table(const char *name,const char *header){
    FILE *file=open_file(name,"w");
    fprintf(file,"%s\n",header);
    return file;
}
static void finish(FILE *file){assert(!ferror(file)&&!fclose(file));}
