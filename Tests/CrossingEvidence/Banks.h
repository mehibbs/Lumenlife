// Read-only terrain test. Component numbers are one plus the smallest
// row-major dry vertex index in the component. No actors or reeds enter it.
#pragma once
#include <assert.h>
#include <math.h>
#include <string.h>
enum { BANK_COLS=181, BANK_ROWS=118, BANK_N=BANK_COLS*BANK_ROWS };
typedef struct {
    int level;
    unsigned char terrain[BANK_N];
    unsigned short label[BANK_N];
} BankMap;

static int bank_root(BankMap *map,int i){
    assert(i>=0&&i<BANK_N&&map->label[i]);
    int next=map->label[i]-1;
    while(next!=i){
        map->label[i]=map->label[next];
        i=next;next=map->label[i]-1;
    }
    return i;
}
static void bank_link(BankMap *map,int i,int j){
    if(!map->label[i]||!map->label[j])return;
    i=bank_root(map,i);j=bank_root(map,j);
    if(i>j)map->label[i]=(unsigned short)(j+1);
    else map->label[j]=(unsigned short)(i+1);
}
static void bank_build(BankMap *map,const unsigned char *terrain,int level){
    assert(map&&terrain&&level>=0&&level<=256);
    map->level=level;
    memcpy(map->terrain,terrain,BANK_N);
    for(int i=0;i<BANK_N;i++){
        map->label[i]=terrain[i]>level?(unsigned short)(i+1):0;
        if(i%BANK_COLS)bank_link(map,i,i-1);
        if(i>=BANK_COLS)bank_link(map,i,i-BANK_COLS);
        if(i<BANK_COLS||!(i%BANK_COLS))continue;
        // At the bilinear saddle, opposite dry corners communicate only
        // if the saddle itself is strictly above the waterline.
        int a=i-BANK_COLS-1,b=a+1,c=i-1,d=i;
        int ad=(terrain[a]-level)*(terrain[d]-level);
        int bc=(terrain[b]-level)*(terrain[c]-level);
        if(ad>bc)bank_link(map,a,d);
        if(bc>ad)bank_link(map,b,c);
    }
    for(int i=0;i<BANK_N;i++)if(map->label[i])
        map->label[i]=(unsigned short)(bank_root(map,i)+1);
}
// Match native float interpolation and edge clamping. At a dry point
// follow an uphill vertical line to a cell side and then a dry corner.
// Negative means outside the map. Zero means at or under water.
static int bank_at(const BankMap *map,float x,float y){
    if(!map||!(x>=0&&x<=1800&&y>=0&&y<=1170))return -1;
    float px=x*.1f,py=y*.1f;
    if(px>BANK_COLS-1.001f)px=BANK_COLS-1.001f;
    if(py>BANK_ROWS-1.001f)py=BANK_ROWS-1.001f;
    int i=(int)px,j=(int)py,k=i+BANK_COLS*j;
    float u=px-i,v=py-j;
    const unsigned char *h=map->terrain;
    float a=h[k]*(1-u)+h[k+1]*u,b=h[k+BANK_COLS]*(1-u)+h[k+BANK_COLS+1]*u;
    if(a*(1-v)+b*v<=map->level)return 0;
    if(b>a)k+=BANK_COLS;
    if(h[k+1]>h[k])k++;
    // A rounded interpolation with no dry corner cannot establish a bank.
    return map->label[k]?map->label[k]:-1;
}
static int bank_firm(const BankMap *map,float x,float y,float dry){
    if(!(dry>=0&&dry<=1))return -1;
    int k=bank_at(map,x,y);
    return k<0||dry>=.74f?k:0;
}
