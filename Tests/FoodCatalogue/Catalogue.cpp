// Consumer of the same value types as the native observer. The catalogue
// comes from the recording, never from the currently selected sea.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <utility>
#include "Examples.h"

static_assert(sizeof(LLFoodTag)==8 && sizeof(LLFoodCatalogue)==396);
static_assert(sizeof(LLFoodItem)==44 && sizeof(LLFoodCue)==92 && sizeof(LLFoodMeal)==132);

static LLFoodBook open_table(const LLFoodCatalogue &t,unsigned seed=71001,unsigned rules=100){
    LLFoodBook b{};
    assert(ll_food_open(&b,seed,rules,&t));
    return b;
}

static LLFoodItem place(const LLFoodBook &b,unsigned slot,unsigned tick,float x,float y){
    LLFoodItem p{};
    assert(ll_food_assign(&b,1,slot,tick,1,x,y,&p));
    return p;
}

static const LLFoodProfile *lookup(const LLFoodBook &b,const LLFoodItem &p){
    return ll_food_resolve(&b,&p,p.slot,p.born,p.generation,p.tag);
}

static void invalid(){
    LLFoodBook world=open_table(mixed);
    const LLFoodBook before=world;
    auto reject=[&](const LLFoodCatalogue &t){
        assert(!ll_food_open(&world,71002,101,&t)&&!memcmp(&before,&world,sizeof world));
    };
    auto t=three;t.version++;reject(t);
    t=three;t.profiles=0;reject(t);
    t=three;t.sources=0;reject(t);
    t=three;t.profiles=9;reject(t);
    t=three;t.sources=9;reject(t);
    t=three;t.source[0].count=9;reject(t);
    t=three;t.source[0].count=0;reject(t);
    t=three;t.profile[2].id=0;reject(t);
    t=three;t.source[2].id=0;reject(t);
    t=three;t.profile[2].id=FLECK;reject(t);
    t=three;t.source[2].id=WEST;reject(t);
    t=three;t.source[0].choice[0].profile=BLEND;reject(t);
    t=three;t.source[0].choice[0].profile=314;reject(t);
    t=three;t.profile[0].partA=1001;reject(t);
    t=three;t.source[1].low++;reject(t);
    t=three;t.source[1].high--;reject(t);
    t=three;t.source[0].choice[1].weight--;reject(t);
    t=three;t.source[0].choice[1].weight=0;t.source[0].choice[0].weight=1000;reject(t);
    t=three;t.source[2].low=0;t.source[0].low+=125;reject(t);
    t=three;t.reverseAt=UINT32_MAX;reject(t);
    assert(!ll_food_open(&world,71001,0,&three)&&!memcmp(&before,&world,sizeof world));

    LLFoodItem original=place(world,1,0,15,63),p=original;
    assert(!ll_food_assign(&world,1,0,0,1,114,200,&p));
    assert(!ll_food_assign(&world,1,321,0,1,114,200,&p));
    assert(!ll_food_assign(&world,1,1,0,0,114,200,&p));
    assert(!ll_food_assign(&world,1,1,0,UINT32_MAX,114,200,&p));
    assert(!ll_food_assign(&world,0,1,0,1,114,200,&p));
    assert(!ll_food_assign(&world,2,1,0,1,114,200,&p));
    assert(!ll_food_assign(&world,1,1,0,1,NAN,200,&p));
    assert(!ll_food_assign(&world,1,1,0,1,114,1171,&p));
    assert(!memcmp(&original,&p,sizeof p));
    assert(!ll_food_resolve(&world,&p,1,0,2,p.tag));
    assert(!ll_food_resolve(&world,&p,1,1,1,p.tag));
    assert(!ll_food_resolve(&world,&p,2,0,1,p.tag));
    auto tag=p.tag;tag.era++;
    assert(!ll_food_resolve(&world,&p,1,0,1,tag));
    auto damaged=p;damaged.originX=NAN;
    assert(!lookup(world,damaged));
    damaged=p;damaged.generation=UINT32_MAX;
    assert(!lookup(world,damaged));
    damaged=p;damaged.tag.era=2;
    assert(!lookup(world,damaged));
    p.tag.source=static_cast<uint16_t>(p.tag.source==WEST?EAST:WEST);
    assert(!lookup(world,p));
    assert(!lookup(open_table(mixed,71002),original));
    assert(!lookup(open_table(mixed,71001,101),original));
    LLFoodEnergy e{};
    assert(!ll_food_account(&e,10,10,12.1f,10,10,11));
    assert(!ll_food_account(&e,10,10,12.1f,10,13,9));
    assert(!ll_food_account(&e,10,10,12.1f,10,NAN,0));
    puts("PASS invalid catalogues, weights, stale keys and failed placements preserve valid state");
}

// Independent multiply-high draw vectors at the low end of the 71001 map.
// For slot 3 the source fractions are .9188, .2761, .01995 and .5676
// when changing just the era, generation or tick from the first case.
static void draw_vectors(){
    const auto book=open_table(three);
    assert(ll_food_region(&book,50,0,0)==0);
    auto check=[&](unsigned era,unsigned slot,unsigned tick,unsigned generation,unsigned source,unsigned profile){
        LLFoodItem item{};
        assert(ll_food_assign(&book,era,slot,tick,generation,0,0,&item));
        assert(item.tag.source==source&&item.tag.profile==profile);
    };
    check(1,3,50,1,THIRD,BLEND);
    check(2,3,50,1,WEST,FLECK);
    check(1,3,50,2,WEST,FLECK);
    check(1,3,51,1,WEST,FLECK);
    check(1,1,50,1,EAST,GRAIN);
    check(1,25,50,1,WEST,BLEND); // source .6236, profile .8691
    assert(place(open_table(three,71002),3,50,0,0).tag.source==EAST);
}

static void extension(){
    LLFoodCatalogue shuffled=three;
    std::swap(shuffled.profile[0],shuffled.profile[2]);
    std::swap(shuffled.source[0].choice[0],shuffled.source[0].choice[1]);
    std::swap(shuffled.source[0],shuffled.source[2]);
    auto original=open_table(three),copy=open_table(shuffled),next=open_table(mixed);
    assert(!memcmp(&original,&copy,sizeof copy));
    LLFoodItem history[LL_FOOD_SLOTS]{};
    for(unsigned j=0;j<LL_FOOD_SLOTS;j++){
        auto &p=history[j];
        p=place(original,j+1,0,400,800);
        auto q=place(copy,j+1,0,400,800);
        assert(!memcmp(&p,&q,sizeof p));
    }
    // Page by the stable keys of the old recording after changing catalogues.
    unsigned grouped[LL_FOOD_CAP]{},shared=0;
    for(unsigned start=0;start<LL_FOOD_SLOTS;start+=11){
        for(unsigned j=start;j<start+11&&j<LL_FOOD_SLOTS;j++){
            const auto &p=history[j];
            auto profile=lookup(copy,p);
            assert(profile&&!lookup(next,p));
            for(unsigned k=0;k<copy.table.sources;k++)
                grouped[k]+=copy.table.source[k].id==p.tag.source;
            if(p.tag.source==THIRD)assert(p.tag.profile==BLEND&&profile->partA==500);
            if(p.tag.source==WEST&&p.tag.profile==BLEND)shared++;
        }
    }
    assert(grouped[0]>shared&&shared&&grouped[1]&&grouped[2]);
    assert(grouped[0]+grouped[1]+grouped[2]==LL_FOOD_SLOTS);
    LLFoodCatalogue full{};
    full.version=LL_FOOD_VERSION;full.profiles=full.sources=LL_FOOD_CAP;
    for(unsigned i=0;i<LL_FOOD_CAP;i++){
        auto id=static_cast<uint16_t>(65535-i);
        full.profile[i]={id,500,1};
        full.source[i]={id,125,125,1,{{id,1000}}};
    }
    auto all=open_table(full);
    unsigned seen=0;
    for(unsigned j=1;j<=LL_FOOD_SLOTS;j++){
        auto p=place(all,j,1,600,500);
        assert(lookup(all,p)->id==p.tag.source);
        seen|=1u<<(65535-p.tag.source);
    }
    assert(seen==255);
    printf("PASS third source %u and shared blend, paged counts %u/%u/%u, all eight entries exercised\n",
           THIRD,grouped[0],grouped[1],grouped[2]);
}

static void maps(){
    auto even=open_table(mixed),local=open_table(patches),other=open_table(patches,71002);
    LLFoodCatalogue shift=patches;
    shift.reverseAt=15*60*16;
    auto changed=open_table(shift);
    auto old=place(changed,11,shift.reverseAt-1,0,0);
    auto otherRule=open_table(patches,71001,101);
    auto newArt=patches;newArt.profile[0].pattern=95;
    auto painted=open_table(newArt);
    auto swaps=patches;std::swap(swaps.profile[0].partA,swaps.profile[1].partA);
    auto flipped=open_table(swaps);
    unsigned different=0,seas=0,transition=0;
    for(unsigned j=1;j<=LL_FOOD_SLOTS;j++){
        float x=1800.f*j/LL_FOOD_SLOTS,y=1170.f*j/LL_FOOD_SLOTS;
        auto f=ll_food_region(&local,0,x,y);
        assert(f<=1000);
        transition+=f>0&&f<1000;
        assert(ll_food_region(&changed,shift.reverseAt,x,y)==1000-f);
        auto a=place(local,j,shift.reverseAt,0,0),b=place(local,j,shift.reverseAt,1800,1170);
        different+=a.tag.source!=b.tag.source;
        seas+=place(other,j,shift.reverseAt,0,0).tag.source!=a.tag.source;
        assert(place(even,j,0,0,0).tag.source==place(even,j,0,1800,1170).tag.source);
        assert(place(changed,j,shift.reverseAt-1,0,0).tag.source==place(local,j,shift.reverseAt-1,0,0).tag.source);
        assert(place(changed,j,shift.reverseAt,0,0).tag.source==b.tag.source);
        assert(place(otherRule,j,shift.reverseAt,0,0).tag.source==a.tag.source);
        assert(place(painted,j,shift.reverseAt,0,0).tag.profile==a.tag.profile);
        auto q=place(flipped,j,shift.reverseAt,0,0);
        assert(a.tag.profile==q.tag.profile&&lookup(local,a)->partA+lookup(flipped,q)->partA==1000);
    }
    assert(different&&seas&&transition);
    assert(lookup(changed,old)&&lookup(changed,old)->id==old.tag.profile);
    puts("PASS seeded uniform and 75/25 patches, arrival-only reversal, independent art and composition swaps");
}

// A local, fixed-size C to C++ fixture, never a save importer. Verify this
// specific encounter against its known catalogue and the allocation key.
static bool read_receipt(const FoodArchive &r,size_t bytes,LLFoodBook &destination){
    if(bytes!=sizeof r)return false;
    LLFoodBook candidate{};
    const auto expected=open_table(three);
    if(!ll_food_open(&candidate,r.book.world.seed,r.book.world.rules,&r.book.table)||
       memcmp(&candidate,&r.book,sizeof candidate)||memcmp(&candidate,&expected,sizeof candidate))return false;
    const auto &cue=r.cue;
    const auto &m=r.meal;
    const auto &p=m.item;
    const auto &e=m.energy;
    if(!m.contact.run||!m.contact.actor||m.contact.tick!=0||m.contact.era!=1||
       memcmp(&m.contact.world,&candidate.world,sizeof candidate.world)||
       memcmp(&cue.decision,&m.contact,sizeof m.contact)||memcmp(&cue.nearest,&p,sizeof p)||
       cue.state!=LL_FOOD_MASKED||!(cue.attenuation>0&&cue.attenuation<=1)||cue.signal!=0||
       p.tag.era!=1||p.born!=0||p.generation!=1||p.tag.source!=THIRD||
       p.originX!=m.x||p.originY!=m.y)return false;
    auto profile=lookup(candidate,p);
    if(!profile||profile->partA!=500)return false;
    LLFoodItem check{};
    if(!ll_food_assign(&candidate,1,p.slot,0,1,p.originX,p.originY,&check)||memcmp(&check,&p,sizeof p))return false;
    LLFoodEnergy measured{};
    if(!ll_food_account(&measured,10,10,10*1.21f,e.ordinary,e.ordinary,e.ordinary)||
       memcmp(&measured,&e,sizeof e)||m.before!=50||m.after!=m.before+e.absorbed||
       !(std::abs(m.habitatDebit-.12f)<.000001f))return false;
    destination=candidate;
    return true;
}

static void recording(){
    FoodArchive r{};
    FILE *file=nullptr;
    assert(!fopen_s(&file,"Receipt.bin","rb"));
    assert(fread(&r,sizeof r,1,file)==1&&fgetc(file)==EOF&&!ferror(file)&&!fclose(file));
    auto current=open_table(mixed);
    const auto before=current;
    assert(!lookup(current,r.meal.item)&&!read_receipt(r,sizeof r-1,current));
    auto reject=[&](const FoodArchive &bad){
        assert(!read_receipt(bad,sizeof bad,current)&&!memcmp(&current,&before,sizeof before));
    };
    auto bad=r;bad.book.table.version++;reject(bad);
    bad=r;bad.book.table.profile[2].partA++;reject(bad);
    bad=r;bad.meal.item.tag.era++;reject(bad);
    bad=r;bad.meal.item.generation++;reject(bad);
    bad=r;bad.cue.decision.run++;reject(bad);
    bad=r;bad.cue.nearest.tag.profile=FLECK;reject(bad);
    bad=r;bad.meal.energy.absorbed=0;reject(bad);
    assert(read_receipt(r,sizeof r,current));
    assert(lookup(current,r.meal.item)->id==BLEND);
    printf("PASS %zu-byte C receipt in C++, source %u, profile %u, slot %u, gain %.6f\n",
        sizeof r,r.meal.item.tag.source,r.meal.item.tag.profile,r.meal.item.slot,r.meal.energy.absorbed);
}

int main(){
    invalid();
    draw_vectors();
    extension();
    maps();
    recording();
    printf("Bytes per light %zu, 320 tags %zu, canonical book %zu, item %zu, cue %zu, meal %zu\n",
        sizeof(LLFoodTag),LL_FOOD_SLOTS*sizeof(LLFoodTag),sizeof(LLFoodBook),
        sizeof(LLFoodItem),sizeof(LLFoodCue),sizeof(LLFoodMeal));
}
