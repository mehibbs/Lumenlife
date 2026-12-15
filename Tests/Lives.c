// Observe every life independently of the rolling encounter and journal rings.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../LumenCore/LumenCore.c"

typedef struct {
    int id,root,entered,death;
    LLEntry body;
} Life;
typedef struct {
    Life *rows;
    int count,capacity,deaths;
} Census;
static LLContext world,plain;
static LLHistory history,reference;
static LLLifeWatch watch;

static int collect(void *user,int tick,int id,const LLEntry *entry){
    Census *book=user;
    assert(id>0);
    if(!entry){
        assert(id<=book->count);
        Life *a=book->rows+id-1;
        assert(!a->death&&tick>a->entered);
        a->death=tick;
        ++book->deaths;
        return 1;
    }
    assert(id==book->count+1&&entry->birth<=tick&&entry->parent>=0&&entry->parent<id);
    if(book->count==book->capacity){
        book->capacity=book->count?book->count*2:64;
        book->rows=realloc(book->rows,book->capacity*sizeof(Life));
        assert(book->rows);
    }
    int ancestor=id;
    if(entry->parent){
        const Life *p=book->rows+entry->parent-1;
        assert(!p->death&&p->body.epoch==entry->epoch&&p->body.gen+1==entry->gen&&entry->birth==tick);
        ancestor=p->root;
    }else assert(entry->gen==1);
    book->rows[book->count++]=(Life){id,ancestor,tick,0,*entry};
    return 1;
}

static void verify(const Census *book){
    const World *w=&world.state;
    assert(book->count==w->serial&&book->deaths==w->deaths&&w->n==book->count-book->deaths);
    assert(watch.serial==w->serial&&watch.count==w->n);
    for(int i=0;i<w->n;i++){
        const Mote *a=w->life+i;
        const Life *row=book->rows+a->id-1;
        const LLEntry *body=&row->body;
        assert(row->id==a->id&&row->entered<=w->tick&&!row->death);
        assert(row->root==history.people[i].root&&a->id==watch.ids[i]);
        assert(body->birth==a->birth&&body->epoch==w->epoch&&body->parent==a->parent&&body->gen==a->gen);
        assert(body->clan==a->clan&&body->hue==a->hue&&body->pairs==legs(world.state.life+i));
        assert(!memcmp(body->gene,a->gene,sizeof body->gene));
        assert(!memcmp(body->wild,world.tide.bodies[i].genes,sizeof body->wild));
    }
}

static void start(Census *book,unsigned seed,int wild){
    book->count=book->deaths=0;
    if(wild)ll_init_wild(&world,seed);else ll_init_shore(&world,seed);
    assert(ll_lives_init(&world,&history,&watch,collect,book));
    verify(book);
}

static void replay(unsigned seed,int wild,int ticks,unsigned hash,unsigned tide){
    Census once={0},batched={0};
    start(&once,seed,wild);
    for(int t=1;t<=ticks;t++){
        assert(ll_lives_step(&world,&history,1,&watch,collect,&once));
        verify(&once);
    }
    assert(ll_hash(&world)==hash&&ll_tide_hash(&world)==tide);
    if(seed==709){
        assert(once.count==121&&once.deaths==83);
        assert(once.rows[40].death==4549&&once.rows[56].entered==4549);
        assert(once.rows[61].death==8735&&once.rows[120].entered==9465);
        assert(once.rows[82].root==8&&once.rows[82].body.parent==62);
    }else if(seed==70020){
        assert(once.count==146&&once.deaths==103);
        assert(once.rows[52].death==7882&&once.rows[53].entered==7930);
        assert(once.rows[53].body.birth==7576&&once.rows[53].root==54&&once.rows[53].body.epoch==2);
    }
    if(wild)ll_init_wild(&plain,seed);else ll_init_shore(&plain,seed);
    ll_history_init(&plain,&reference);
    ll_history_step(&plain,&reference,ticks);
    assert(!memcmp(&world,&plain,sizeof world)&&!memcmp(&history,&reference,sizeof history));
    start(&batched,seed,wild);
    for(int t=0;t<ticks;t+=317){
        assert(ll_lives_step(&world,&history,ticks-t<317?ticks-t:317,&watch,collect,&batched));
        verify(&batched);
    }
    assert(!memcmp(&world,&plain,sizeof world)&&!memcmp(&history,&reference,sizeof history));
    assert(once.count==batched.count&&once.deaths==batched.deaths);
    assert(!memcmp(once.rows,batched.rows,once.count*sizeof(Life)));
    printf("PASS lives seed=%u tick=%d rows=%d deaths=%d world=%u tide=%u\n",
        seed,ticks,once.count,once.deaths,hash,tide);
    free(once.rows);
    free(batched.rows);
}

static int reject(void *user,int tick,int id,const LLEntry *entry){
    (void)user;(void)tick;(void)id;(void)entry;
    return 0;
}

static void edge_cases(void){
    Census book={0};
    start(&book,709,1);
    // Force a birth into the gap left by slot compaction and a life that
    // ends before the next 160-tick checkpoint.
    world.state.life[29].breed=0;
    world.state.life[29].energy=140;
    world.state.life[5].ageLimit=0;
    assert(ll_lives_step(&world,&history,1,&watch,collect,&book));
    verify(&book);
    assert(world.state.life[5].id==31&&book.rows[5].death==1&&book.rows[30].entered==1);
    world.state.life[5].ageLimit=0;
    assert(ll_lives_step(&world,&history,5,&watch,collect,&book));
    verify(&book);
    assert(book.rows[30].death==2);

    // Rejection must never stop the simulation or change the journal.
    world.state.life[0].ageLimit=0;
    plain=world;reference=history;
    assert(!ll_lives_step(&world,&history,320,&watch,reject,NULL));
    ll_history_step(&plain,&reference,320);
    assert(!memcmp(&world,&plain,sizeof world)&&!memcmp(&history,&reference,sizeof history));
    assert(!ll_lives_init(&world,&history,&watch,collect,&book));

    // Synthetic completed populations, independent of all event rings.
    // Replace every live ID and permute all slots on each change.
    start(&book,709,1);
    World *w=&world.state;
    while(book.count<1000000){
        w->tick++;
        w->epoch++;
        w->deaths=w->serial;
        w->n=MAX;
        for(int j=0;j<MAX;j++){
            Mote *a=w->life+j;
            a->id=w->serial+MAX-j;
            a->parent=0;a->gen=1;a->birth=w->tick-2;
        }
        w->serial+=MAX;
        assert(ll_lives_change(&world,&watch,collect,&book));
        assert(book.count==w->serial&&book.deaths==w->deaths);
    }
    assert(book.rows[0].death==1&&book.rows[8192].root==8193&&book.rows[999999].id==1000000);
    printf("PASS short life, slot swap, rejected sink and %d synthetic IDs (%zu bytes each)\n",
        book.count,sizeof(Life));
    free(book.rows);
}

static void duration(int days){
    const int day=24*3600*16;
    Census book={0};
    start(&book,72001,1);
    for(int i=1;i<=days;i++){
        clock_t before=clock();
        while(world.state.tick<day*i){
            assert(ll_lives_step(&world,&history,160,&watch,collect,&book));
            verify(&book);
        }
        unsigned hash=ll_hash(&world),tide=ll_tide_hash(&world);
        if(i==1){
            // Ordinary 72001 endpoint in Notes/Data/7.1/Day/Field.csv.
            assert(hash==388245997u&&tide==4123595650u);
            assert(history.count==49&&history.generation==726&&book.count==21368);
        }
        printf("PASS seed=72001 day=%d ticks=%d lives=%d deaths=%d gen=%d hash=%u tide=%u seconds=%.3f\n",
            i,history.tick,book.count,book.deaths,history.generation,hash,tide,(clock()-before)/(double)CLOCKS_PER_SEC);
        fflush(stdout);
    }
    free(book.rows);
}

int main(int argc,char **argv){
    if(argc==2){
        int days=atoi(argv[1]);
        assert(days>=1&&days<=7);
        duration(days);
        return 0;
    }
    replay(709,1,9600,3312381551u,3506400662u);
    replay(70020,1,11520,2188438695u,2829674421u);
    replay(71044,1,40789,3294524006u,2207751145u);
    replay(306,0,11520,1634034152u,0);
    edge_cases();
    return 0;
}
