// Included only by the copy of the native decision exercise.
static void configure_credit(const char *name){
    int reference=!strcmp(name,"long")||!strcmp(name,"frozen")||!strcmp(name,"readout");
    configure(reference?name:"active");
    actionStep=1;
    actionRetention=lab.retention;
    if(!strcmp(name,"hidden94"))lab.retention=.94f;
    if(!strcmp(name,"action94")||!strcmp(name,"scaled94"))actionRetention=.94f;
    if(!strcmp(name,"step63")||!strcmp(name,"scaled94"))actionStep=.628793f;
    if(!strcmp(name,"action88")||!strcmp(name,"scaled88"))actionRetention=.88f;
    if(!strcmp(name,"step88")||!strcmp(name,"scaled88"))actionStep=.875388f;
}
