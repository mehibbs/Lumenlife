// Compare all and only state shared with 4.1. Compile this same translation
// unit against each archived C core. Added policy and material bytes are
// intentionally absent from the common digest. Full 5.0 hashes use ll_hash.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../LumenCore/LumenCore.c"
static uint64_t digest(uint64_t d,const void *addr,size_t len,FILE *raw){
    const byte *p=addr;
    if(raw&&fwrite(addr,1,len,raw)!=len)exit(2);
    for(size_t i=0;i<len;i++)d=(d^p[i])*1099511628211ull;
    return d;
}
int main(void){
    LLContext *ctx=calloc(1,sizeof(*ctx));
    if(!ctx)return 1;
    ll_init_shore(ctx,306);
#ifdef LUME_41
    const size_t step=sizeof(Mote);
#else
    const size_t step=offsetof(Mote,holding);
#endif
    for(int t=0;t<=4200;t++){
        if(t)ll_step(ctx,1);
        FILE *raw=NULL;
        if(t==0||t==237||t==277||t==3500||t==4139){
            char path[32];sprintf_s(path,sizeof path,"shared-%d.bin",t);
            if(fopen_s(&raw,path,"wb"))return 3;
        }
        uint64_t d=digest(14695981039346656037ull,&s,offsetof(World,life),raw);
        for(int i=0;i<s.n;i++)d=digest(d,s.life+i,step,raw);
        d=digest(d,s.lights,offsetof(World,zones)+sizeof s.zones-offsetof(World,lights),raw);
        d=digest(d,ctx->terrain,sizeof ctx->terrain,raw);
        d=digest(d,&ctx->pioneer,sizeof ctx->pioneer,raw);
        if(raw)fclose(raw);
        printf("%d,%016llx\n",t,(unsigned long long)d);
    }
    free(ctx);
    return 0;
}