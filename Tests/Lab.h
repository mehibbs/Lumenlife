// Only compiled by the experiments. The game has no switch to inject cues.
#define MAX_IDS 65536
static struct {
    int freeze,readout,noCopy,mask,offers,accepted,decisions,clipped,caps,saturated,switching,first,last,returned;
    float retention,cap;
    int normalise,slow,shuffle;
    float bias;
    double solo,paired,drain,given,taken,cost,light,magnitude,cohortCost,distance;
    double byId[MAX_IDS];
    unsigned char cohort[MAX_IDS];
} lab;
static void lab_gain(const Mote *a,float value,int kind){
    if(lab.switching&&!lab.cohort[a->id])return;
    if(kind==LL6_DRAIN){lab.drain+=value;return;}
    if(kind==LL6_PAIR)lab.paired+=value;else lab.solo+=value;
    lab.byId[a->id]+=value;
    if(!lab.first)lab.first=s.tick;
    lab.last=s.tick;
}
static void configure(const char *name){
    memset(&lab,0,sizeof lab);
    lab.retention=.84f;
    if(!strcmp(name,"active"))return;
    if(!strcmp(name,"frozen"))lab.freeze=1;
    else if(!strcmp(name,"readout"))lab.readout=1;
    else if(!strcmp(name,"private"))lab.noCopy=1;
    else if(!strcmp(name,"long")||!strcmp(name,"longFrozen")){
        lab.retention=.94f;lab.freeze=!strcmp(name,"longFrozen");
    }
    else if(!strcmp(name,"norm"))lab.normalise=1;
    else if(!strcmp(name,"cap"))lab.cap=.09f;
    else if(!strcmp(name,"bounded")){lab.retention=.94f;lab.normalise=1;lab.cap=.09f;}
    else if(!strcmp(name,"slow"))lab.slow=1;
    else if(!strcmp(name,"bands"))lab.mask=1;
    else if(!strcmp(name,"pulse"))lab.mask=2;
    else if(!strcmp(name,"trails"))lab.mask=4;
    else if(!strcmp(name,"all"))lab.mask=7;
    else if(!strcmp(name,"shuffle"))lab.shuffle=1;
    else {fprintf(stderr,"Unknown arm %s\n",name);exit(2);}
}
