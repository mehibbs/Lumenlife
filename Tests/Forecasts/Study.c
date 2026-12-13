#include "Phase.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static FILE *worlds;
static int variant;
#include "Social/Survey.c"

static FILE *output(const char *name){
    FILE *fp=NULL;
    assert(!fopen_s(&fp,name,"w")&&fp);
    return fp;
}
int main(int argc,char **argv){
    assert(argc==2);
    int smoke=atoi(argv[1]);
    SetPriorityClass(GetCurrentProcess(),BELOW_NORMAL_PRIORITY_CLASS);
    unsigned saved=ll_fp_begin();
    worlds=output("Worlds.csv");
    header();
#ifdef ECOLOGY
    check_cost();
    for(int seed=71001;seed<=(smoke?71001:71024);seed++){
        for(variant=0;variant<4;variant++)survey(seed,0);
        printf("Checked ecology %d\n",seed);fflush(stdout);
    }
#else
    prediction_study(smoke);
#endif
    assert(!fclose(worlds));
    ll_fp_end(saved);
    return 0;
}
