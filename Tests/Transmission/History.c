// Recreate the three archived Esme samples from the study, at native tick resolution.
#define main run_survey
#include "Study.c"
#undef main

int main(void){
    unsigned int saved=ll_fp_begin();
    seed=71001;mode=0;
    phase=CENSUS;start();ll_step(&field,497);
    phase=IDLE;start();
    FILE *f=NULL;
    assert(!fopen_s(&f,"LightHistory.csv","w")&&f);
    fprintf(f,"tick,sender,arm,pulse,pos,neg,side,turn,senderX,senderY,originX,originY");
    for(int i=0;i<FOLLOW;i++)fprintf(f,",x%d,y%d",i,i);
    fputc('\n',f);
    for(int i=0;i<3;i++){
        target=sample+i;
        assert(target->tick==17+240*i&&target->epoch==1&&target->receiver==5);
        assert(target->sender==(i==2?14:13)&&target->pulse[INTACT]>0);
        ll_step(&field,target->tick-1-field.state.tick);
        memset(reading,0,sizeof reading);
        for(condition=INTACT;condition<=MASK;condition++){
            branch=field;phase=FORK;
            ll_step(&branch,1);
            phase=IDLE;
            Reading *r=reading+condition;
            assert(r->read==1&&r->acted==1&&!r->teacher);
            Mote *sender=person(&atDecision,target->sender),*receiver=person(&atDecision,target->receiver);
            assert(sender&&receiver&&sender->calls[3]==target->pulse[INTACT]);
            fprintf(f,"%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g",
                target->tick,sender->id,condition,sender->calls[3],r->input[12],r->input[13],r->input[27],r->turn,
                sender->x,sender->y,receiver->x,receiver->y);
            static LLContext plain;
            plain=field;
            for(int t=0;t<FOLLOW;t++){
                if(t)ll_step(&branch,1);
                if(condition==INTACT){
                    ll_step(&plain,1);
                    assert(!memcmp(&plain,&branch,sizeof plain));
                }
                Mote *p=person(&branch,target->receiver);
                assert(p&&branch.state.epoch==1&&branch.state.tick==target->tick+t);
                fprintf(f,",%.9g,%.9g",p->x,p->y);
            }
            fputc('\n',f);
        }
    }
    assert(!fclose(f));
    ll_fp_end(saved);
    return 0;
}
