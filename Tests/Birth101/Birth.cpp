// Compile the actual ledger, projection and persistence paths without Unreal.
#include "../ShoreReplay/Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"

extern "C" void birth101_arrange(void* Data);
extern "C" void birth101_expire(void* Data);

namespace
{
    void MatchEntry(const FLifeRow& Row,const LLActor& Actor)
    {
        assert(Row.Id==Actor.id&&Row.Parent==Actor.parent&&Row.Gen==Actor.gen);
        assert(Row.Clan==Actor.clan&&Row.Pairs==Actor.pairs&&Row.Birth==Actor.birthTick);
        assert(!std::memcmp(Row.Gene,Actor.gene,sizeof Row.Gene));
        assert(Row.bHasBody&&Row.Reach==Actor.reach&&Row.Power==Actor.power);
    }

    void MatchBirth(const FLifeRow& Row,const LLShoreBirth& Birth)
    {
        assert(Birth.version==LL_SHORE_BODY_ABI&&Row.bHasBody&&Row.bHasBias==bool(Birth.hasBias));
        assert(Row.Reach==Birth.reach&&Row.Power==Birth.power&&Row.Bias==Birth.bias);
        assert(Row.MutationKey==Birth.mutationKey&&Row.Mutation==Birth.mutation);
    }

    void ShortLife(uint32 Rules)
    {
        TArray<uint8> Data;
        Data.SetNumZeroed(ll_size());
        assert(ll_init_rules(Data.GetData(),709,Rules));
        FLifeLedger Ledger;
        auto History=MakeUnique<LLHistory>();
        Ledger.Begin(Data.GetData(),*History);
        assert(Ledger.Complete()&&Ledger.Num()==30);
        birth101_arrange(Data.GetData());
        Ledger.Advance(Data.GetData(),*History,1);
        auto Picture=MakeUnique<LLPicture>();
        ll_view(Data.GetData(),Picture.Get());
        const LLActor& Baby=Picture->actors[5];
        assert(Baby.id==31&&Baby.parent==30&&Baby.birthTick==1);
        assert(Baby.reach!=Baby.originReach||Baby.power!=Baby.originPower);
        LLShoreBody Observed{};
        if(Rules==LL_RULE_WORKING_SHORE_V2||Rules==LL_RULE_WORKING_SHORE_V1)
            assert(ll_shore_body(Data.GetData(),31,&Observed)&&Observed.growth==0);
        birth101_expire(Data.GetData());
        Ledger.Advance(Data.GetData(),*History,159);
        assert(History->tick==160&&Ledger.Complete());
        FLifeRow Row;
        assert(Ledger.ReadOne(31,160,Row)&&Row.Death==2&&Row.Entered==1&&Row.Root==30);
        MatchEntry(Row,Baby);
        assert(Row.bHasBias==(Rules==LL_RULE_WORKING_SHORE_V2));
        if(Observed.scope.complete)MatchBirth(Row,Observed.birth);
        assert(Ledger.ReadOne(31,1,Row)&&!Row.Death);
        MatchEntry(Row,Baby);
        assert(!Ledger.ReadOne(31,0,Row)&&!Row.Id&&!Row.bHasBody&&!Row.bHasBias);
        assert(Ledger.ReadOne(6,1,Row)&&Row.Death==1);
        TArray<FLifeRow> Visible;
        Ledger.ReadAt(1,Visible);
        assert(Visible.Num()==31&&!Visible[30].Death&&Visible[5].Death==1);
        MatchEntry(Visible[30],Baby);
        Ledger.ReadAt(0,Visible);
        assert(Visible.Num()==30&&!Visible[5].Death);
        assert(!Ledger.ReadOne(-1,1,Row)&&!Ledger.ReadOne(Ledger.Num()+1,160,Row));
        std::printf("rule %u one-tick life %d parent %d reach %.6f power %.6f parent values %.6f %.6f\n",
            Rules,Baby.id,Baby.parent,Baby.reach,Baby.power,Baby.originReach,Baby.originPower);
    }

    void Family()
    {
        FLumeClock Clock;
        assert(Clock.Reset(709,true));
        Clock.Seek(9600);Clock.Render();
        assert(Clock.StateHash()==3312381551u&&Clock.TideHash()==3506400662u);
        const auto Run=Clock.Ledger.RunId();
        Clock.Seek(8734.75);Clock.Render();
        Clock.Frame.Focus=83;
        const uint32 Before=Clock.StateHash();
        FLifeRow Child;
        assert(Clock.Ledger.ReadOne(83,8734,Child)&&Child.Parent==62&&Child.Root==8);
        const auto Ancestors=Clock.Forebears(83);
        assert(Ancestors.Num()>=2&&Ancestors.Num()<=5);
        for(const auto& Body:Ancestors){
            FLifeRow Parent;
            assert(Clock.Ledger.ReadOne(Child.Parent,8734,Parent));
            assert(Body.Id==Parent.Id&&Body.Parent==Parent.Parent&&Body.Generation==Child.Gen-1);
            assert(Body.Birth==Parent.Birth&&Body.Pairs==Parent.Pairs&&Body.Family==Parent.Clan);
            assert(Child.Era==Parent.Era&&Child.Root==Parent.Root&&Parent.Entered<=Child.Entered);
            assert(!std::memcmp(Body.Traits,Parent.Gene,sizeof Parent.Gene));
            assert(!Body.bHasShoreGrip&&!Body.Holding&&!Body.bHasShoreBody);
            assert(Body.Reach==Parent.Reach&&Body.Power==Parent.Power&&!Parent.bHasBias);
            Child=Parent;
        }
        assert(Clock.Forebears(0).IsEmpty()&&Clock.Forebears(121).IsEmpty());
        assert(Clock.Ledger.ReadOne(62,8734,Child)&&!Child.Death);
        assert(Clock.Ledger.ReadOne(62,8735,Child)&&Child.Death==8735);
        assert(Clock.Present()==9600&&Clock.Cursor()==8734.75&&Clock.Frame.Focus==83);
        assert(Clock.StateHash()==Before&&Clock.Ledger.RunId()==Run);
        Clock.Seek(8735);Clock.Render();
        assert(!Clock.Frame.Get(62)&&Clock.Forebears(83)[0].Id==62);
        std::printf("PASS family %d / 62 / 83 before and after death, cursor 8734.75 live 9600\n",
            Ancestors[1].Id);
    }
}

int main()
{
    FCommandLine::Flags="-LumeProof";
    for(uint32 Rules:{LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2})ShortLife(Rules);
    Family();
    std::printf("PASS admission records %zu bytes per life, no portrait cache\n",sizeof(FLifeRow));
}
