// Standalone consumer of the real clock. Faults affect the on-demand
// observation only. The independent native run never sees a test hook.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.h"

enum class EFault { None, Incomplete, Era, Foreign, Contested, Impossible, Unresolved, Missing, Mismatch };
static EFault Fault;
static int FaultTick,Steps;
static int ObservedStep(void* World,LLShoreTick* Step)
{
    ++Steps;
    if(!ll_shore_step(World,Step))return 0;
    if(Step->scope.tick!=FaultTick)return 1;
    if(Fault==EFault::Incomplete)Step->scope.complete=0;
    if(Fault==EFault::Era)++Step->scope.epoch;
    if(Fault==EFault::Unresolved)++Step->unresolved;
    if(Fault==EFault::Mismatch)assert(ll_nudge(World,1,326,514));
    for(int J=0;J<Step->effects;++J){
        auto& Effect=Step->effect[J];
        if(Effect.holder!=104&&Effect.holder!=107)continue;
        if(Fault==EFault::Foreign)Effect.holder=999;
        if(Fault==EFault::Contested)++Effect.contenders;
        if(Fault==EFault::Impossible)Effect.fromX+=1.f;
        if(Fault==EFault::Missing)Effect.light.born=FaultTick;
    }
    return 1;
}
#define ll_shore_step ObservedStep
#include "../../Source/Lumenlife/LumeClock.cpp"
#undef ll_shore_step
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"

namespace
{
    void At(FLumeClock& Clock,double Tick,int Id=104)
    {
        Clock.Seek(Tick);Clock.Render();
        Clock.Frame.Focus=Id;
        assert(Clock.Cursor()==Tick&&Clock.Ledger.Complete());
    }

    FLightIndex Read(const FLumeClock& Clock)
    {
        const int Live=Clock.Present(),Focus=Clock.Frame.Focus,Lives=Clock.Ledger.Num();
        const auto Run=Clock.Ledger.RunId();
        const double Cursor=Clock.Cursor();
        const auto History=Clock.Record();
        TArray<uint8> Original,After;
        assert(Clock.CopyShore(Original));
        FLightIndex Index;
        int Calls=0;
        do{
            const int Prior=Index.Scanned;
            assert(Clock.ReadLightEncounters(Focus,Index));
            if(Calls)assert(Index.Scanned>Prior&&Index.Scanned-Prior<=FLightIndex::SliceTicks);
            assert(++Calls<=31&&Index.Through==Clock.Frame.Tick&&Index.Scanned<=Index.Through);
            if(!Index.bReady)assert(Index.Rows.IsEmpty());
        }while(!Index.bReady);
        const int Finished=Steps;
        assert(Clock.ReadLightEncounters(Focus,Index)&&Index.bReady&&!Index.bGap&&Steps==Finished);
        assert(Index.Run==Run&&Index.Id==Focus&&Index.Focus==Focus&&Index.Seed==709&&Index.Rules==Clock.Frame.Rules);
        assert(Clock.Present()==Live&&Clock.Cursor()==Cursor&&Clock.Frame.Focus==Focus);
        assert(Clock.Ledger.RunId()==Run&&Clock.Ledger.Num()==Lives&&!std::memcmp(&Clock.Record(),&History,sizeof History));
        assert(Clock.CopyShore(After)&&Original==After&&!FS::exists(*FPaths::ProjectSavedDir()));
        assert(!Clock.CopyShoreAt(Index.Through+1,After)&&After.IsEmpty());
        assert(Clock.CopyShoreAt(Index.Through,After)&&After==Original);
        int Last=0;
        for(const auto& Row:Index.Rows){
            assert(Row.First>=Last&&Row.Holder==Focus&&Row.First>Index.Start&&Row.Last>=Row.First);
            assert(Row.Through>=Row.Last&&Row.Through<=Index.Through&&Row.Through-Row.First<=96);
            assert(Row.Light.born<Row.First&&Row.Light.generation&&Row.FirstEffect.light.slot==Row.Light.slot);
            assert(Row.Pushes>=1&&Row.HeldSince<=Row.First&&Row.FirstHaul.holder==Focus);
            assert(Row.ReleaseTick<=Row.Through&&Row.Interrupted<=Row.Through&&Row.MealTick<=Row.Through);
            if(Row.bAmbiguous)assert(!Row.MealTick&&!Row.Eater&&!Row.Absorbed);
            Last=Row.First;
        }
        return Index;
    }

    const FLightEncounter& Find(const FLightIndex& Index,int Tick)
    {
        const auto* Row=Index.Rows.FindByPredicate([&](const FLightEncounter& E){return E.First==Tick;});
        assert(Row);
        return *Row;
    }

    void VerifyMotion(const FLumeClock& Clock,const FLightEncounter& Row)
    {
        TArray<uint8> Data;
        assert(Clock.CopyShoreAt(Row.First-1,Data));
        auto Picture=MakeUnique<LLPicture>();
        ll_view(Data.GetData(),Picture.Get());
        LLShoreLight Light{};
        LLShoreBody Body{};
        float X=0,Y=0;
        assert(ll_shore_body(Data.GetData(),Row.Holder,&Body));
        assert(ll_shore_light(Data.GetData(),Row.Light.slot,&Light,&X,&Y));
        assert(Light.born==Row.Light.born&&Light.generation==Row.Light.generation);
        assert(std::abs(std::hypot(Body.x-X,Body.y-Y)-Body.radius-7-Row.StartGap)<.00001f);
        assert(Row.StartHeight==Clock.Frame.Elevation(10.*X,10.*Y)-Picture->level);
        auto Step=MakeUnique<LLShoreTick>();
        int Pushes=0;
        for(int T=Row.First;T<=Row.Through;++T){
            assert(ll_shore_step(Data.GetData(),Step.Get())&&Step->scope.complete);
            for(int J=0;J<Step->effects;++J){
                const auto& Move=Step->effect[J];
                if(Move.light.slot!=Light.slot||Move.light.born!=Light.born||Move.light.generation!=Light.generation)continue;
                assert(Move.holder==Row.Holder&&Move.reed.slot==Row.Piece&&Move.reed.born==Row.Born);
                assert(Move.fromX==X&&Move.fromY==Y);
                X=Move.toX;Y=Move.toY;
                const auto* Haul=FindHaul(*Step,Row.Holder);
                assert(Haul&&Haul->release==LL_SHORE_HELD&&Haul->pair==Row.Pair);
                if(T==Row.First){
                    assert(!std::memcmp(Haul,&Row.FirstHaul,sizeof *Haul));
                    assert(!std::memcmp(&Move,&Row.FirstEffect,sizeof Move));
                }
                if(T==Row.Last){
                    assert(!std::memcmp(Haul,&Row.LastHaul,sizeof *Haul));
                    assert(!std::memcmp(&Move,&Row.LastEffect,sizeof Move));
                }
                int Paid=0;
                for(int K=0;K<Step->efforts;++K){
                    const auto& Fee=Step->effort[K];
                    if(Fee.id!=Row.Holder)continue;
                    assert(Fee.piece==Row.Piece&&Fee.pair==Row.Pair&&Fee.grip>=0&&Fee.carry>0);
                    ++Paid;
                }
                assert(Paid==1);
                ++Pushes;
            }
        }
        assert(Pushes==Row.Pushes);
    }

    void Cutoffs(FLumeClock& Clock)
    {
        At(Clock,9620.75);
        assert(Read(Clock).Rows.IsEmpty());
        At(Clock,9621);
        const auto Start=Read(Clock);
        assert(Start.Rows.Num()==1&&!Start.Rows[0].ReleaseTick&&!Start.Rows[0].MealTick);
        At(Clock,10063.5);
        assert(Read(Clock).Rows.Num()==1);
        for(int T:{10064,10076,10089,10090,10094,10095}){
            At(Clock,T+.25);
            const auto Index=Read(Clock);
            const auto& Row=Find(Index,10064);
            assert(Row.Through==T&&Row.Last==std::min(T,10089)&&Row.Pushes==Row.Last-10063);
            assert(Row.ReleaseTick==(T>=10090?10090:0)&&Row.MealTick==(T>=10095?10095:0));
            assert(Row.Eater==(T>=10095?104:0)&&!Row.bAmbiguous);
        }
        assert(Clock.InPast()&&Clock.Present()==10160);
        std::puts("PASS clipped at pre-contact, first, repeated motion, release and meal with live tick unchanged");
    }

    void Faults(FLumeClock& Clock)
    {
        At(Clock,10160);
        FaultTick=10070;
        for(auto Test:{EFault::Foreign,EFault::Contested,EFault::Impossible,EFault::Unresolved}){
            Fault=Test;
            const auto Index=Read(Clock);
            const auto& Row=Find(Index,10064);
            assert(Row.Interrupted==FaultTick&&Row.bAmbiguous&&!Row.Eater&&!Row.MealTick&&!Row.Absorbed);
            assert(Row.bForeign==(Test==EFault::Foreign)&&Row.bImpossible==(Test==EFault::Impossible));
            assert(Row.bContested==(Test==EFault::Contested)&&Row.bUnresolved==(Test==EFault::Unresolved));
        }
        for(auto Test:{EFault::Incomplete,EFault::Era,EFault::Mismatch}){
            Fault=Test;
            FLightIndex Broken;
            int Calls=0;
            while(Clock.ReadLightEncounters(104,Broken))assert(!Broken.bReady&&++Calls<=31);
            assert(!Broken.bReady&&Broken.bGap&&Broken.Rows.IsEmpty());
        }
        FaultTick=9621;Fault=EFault::Missing;
        const auto Missing=Read(Clock);
        assert(Missing.Excluded==1&&Missing.Rows.Num()==1&&Missing.Rows[0].First==10064);
        Fault=EFault::None;
        std::puts("PASS excluded unavailable light, withheld ambiguous meals, rejected incomplete scope, era and endpoint");
    }

    void Invalidation(FLumeClock& Clock)
    {
        auto Index=Read(Clock);
        Clock.Frame.Focus=107;
        assert(!Clock.ReadLightEncounters(104,Index)&&!Index.bReady&&Index.Rows.IsEmpty());
        Clock.Frame.Focus=104;
        assert(Clock.ReadLightEncounters(104,Index)&&!Index.bReady);
        At(Clock,10159.5);
        assert(!Clock.ReadLightEncounters(104,Index)&&!Index.bReady&&Index.Rows.IsEmpty());
        Index=Read(Clock);
        assert(!Clock.ReadLightEncounters(107,Index)&&Index.Rows.IsEmpty());
        At(Clock,10160);
        Index=Read(Clock);
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        At(Clock,10160);
        assert(!Clock.ReadLightEncounters(104,Index)&&Index.Rows.IsEmpty());
        At(Clock,10869,107);
        const auto One=Read(Clock);
        const auto& Contact=Find(One,10869);
        assert(!Contact.bHeldBefore&&Contact.Piece==27&&Contact.Light.slot==270&&!Contact.MealTick);
        At(Clock,10870,107);
        const auto Meal=Read(Clock);
        assert(Find(Meal,10869).Eater==107&&Find(Meal,10869).Absorbed>13.f);
        At(Clock,14421);
        At(Clock,10095.125);
        const auto Clipped=Read(Clock);
        assert(Clipped.bClipped&&Clipped.Start==9621&&Clipped.Rows.Num()==1);
        assert(Clipped.Rows[0].First==10064&&Clipped.Rows[0].MealTick==10095);
        assert(Clock.ResetRules(709,LL_RULE_WILD));
        At(Clock,1,1);
        assert(!Clock.ReadLightEncounters(1,Index)&&!Index.bReady);
        std::puts("PASS focus, actor, cursor, restart and rule invalidation, first-tick grip, no autosave");
    }

    void BodyStudy(FLumeClock& Clock)
    {
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V2));
        At(Clock,3889,1);
        TArray<uint8> Independent;
        assert(Clock.CopyShore(Independent));
        auto Step=MakeUnique<LLShoreTick>();
        for(int T=3890;T<=4800;++T){
            assert(ll_shore_step(Independent.GetData(),Step.Get())&&Step->scope.complete);
            for(int I=0;I<Step->effects;++I){
                const auto& E=Step->effect[I];
                if(E.light.born>=T||E.contenders!=1)continue;
                At(Clock,T+96,E.holder);
                const auto Live=Read(Clock);
                const auto& Row=Find(Live,T);
                assert(Live.Rules==LL_RULE_WORKING_SHORE_V2&&Row.Pair==E.pair&&Row.Piece==E.reed.slot);
                assert(!std::memcmp(&Row.FirstEffect,&E,sizeof E));
                VerifyMotion(Clock,Row);
                At(Clock,T-1,E.holder);
                assert(Read(Clock).Rows.IsEmpty());
                At(Clock,T+.125,E.holder);
                const auto Past=Read(Clock);
                const auto& Initial=Find(Past,T);
                assert(Past.Rules==101&&Initial.Pushes==1&&!Initial.MealTick&&!Initial.ReleaseTick);
                assert(Clock.CopyShoreAt(T,Independent)&&Clock.Present()==T+96&&Clock.InPast());
                std::printf("PASS rule 101 holder %d tick %d piece %d pair %d, live, rewound and cached\n",
                    E.holder,T,E.reed.slot,E.pair);
                return;
            }
        }
        std::abort();
    }
}

int main()
{
    FCommandLine::Flags="-LumeProof";
    std::setvbuf(stdout,nullptr,_IONBF,0);
    FLumeClock Clock;
    assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
    At(Clock,10160);
    const auto Live=Read(Clock);
    for(const auto& R:Live.Rows){
        std::printf("tick %d..%d through %d piece %d since %d light %d/%d/%u pushes %d gap %.6f height %.6f release %d cause %d interrupt %d meal %d eater %d\n",
            R.First,R.Last,R.Through,R.Piece,R.HeldSince,R.Light.slot,R.Light.born,R.Light.generation,R.Pushes,
            R.StartGap,R.StartHeight,R.ReleaseTick,R.ReleaseCause,R.Interrupted,R.MealTick,R.Eater);
    }
    const auto& First=Find(Live,9621);
    const auto& Next=Find(Live,10064);
    assert(Live.DistinctLights==2&&Live.Rows.Num()==2&&!Live.bTruncated);
    assert(First.bFirstLight&&Next.bFirstLight&&First.HeldSince<Next.HeldSince);
    assert(First.Piece==139&&First.Light.slot==304&&First.Pushes==1&&First.ReleaseTick==9622);
    assert(Next.Piece==136&&Next.Light.slot==199&&Next.Last==10089&&Next.Pushes==26);
    assert(Next.ReleaseTick==10090&&Next.ReleaseCause==LL_SHORE_RELEASE_GRIP&&Next.MealTick==10095&&Next.Eater==104);
    VerifyMotion(Clock,First);VerifyMotion(Clock,Next);
    Cutoffs(Clock);
    Faults(Clock);
    Invalidation(Clock);
    BodyStudy(Clock);
    std::printf("PASS %d distinct lights, %d rows, %zu bytes per row\n",Live.DistinctLights,Live.Rows.Num(),sizeof(FLightEncounter));
}
