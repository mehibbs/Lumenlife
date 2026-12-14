// Windows-only native reader. Keep platform headers out of the bridge.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <string.h>

// The reference digest is defined over packed little-endian receipts.
int digest_matches(void *data,unsigned bytes,const char *reference){
    static const char digits[]="0123456789abcdef";
    BCRYPT_ALG_HANDLE provider=NULL;
    unsigned char result[32];
    char out[65];
    if(BCryptOpenAlgorithmProvider(&provider,BCRYPT_SHA256_ALGORITHM,NULL,0)!=0)return 0;
    NTSTATUS code=BCryptHash(provider,NULL,0,data,bytes,result,sizeof result);
    BCryptCloseAlgorithmProvider(provider,0);
    if(code!=0)return 0;
    for(int j=0;j<32;j++){
        out[2*j]=digits[result[j]>>4];
        out[2*j+1]=digits[result[j]&15];
    }
    out[64]=0;
    return !strcmp(out,reference);
}
