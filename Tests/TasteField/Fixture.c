#include <assert.h>
#include <stdio.h>
#include "Records.h"
int main(void){
    assert(reference[0].seed==71001&&reference[191].seed==71048);
    assert(reference[148].seed==71038&&reference[148].tick==1920);
    unsigned char abc[3]={97,98,99};
    const char *expected="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    assert(digest_matches(abc,3,expected));
    abc[1]=99;
    assert(!digest_matches(abc,3,expected));
    puts("Verified reference indexing, receipt layout and corrupted byte rejection.");
    return 0;
}
