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

    LLShoreBody Pose(const FLumeClock& Clock,int Id,int Pair,int Reed)
    {
        const auto* Actor=Clock.Frame.Get(Id);
        assert(Actor&&Actor->bHasShoreBody&&Actor->Holding==Reed);
        const auto& Body=Actor->ShoreBody;
        assert(Body.poseValid&&Body.scope.complete&&Body.scope.tick==Clock.Frame.Tick);
        assert(Body.scope.rules==LL_RULE_WORKING_SHORE_V2&&Body.scope.epoch==Clock.Frame.Epoch);
        assert(Body.grip.activePair==Pair&&Body.grip.reed.slot==Reed&&Body.grip.id==Id);
        assert(Actor->bHasShoreGrip==bool(Body.grip.boundPair));
        assert(Body.birth.hasBias&&Body.birth.bias==Body.appliedBias);
        FLifeRow Life;
        assert(Clock.Ledger.ReadOne(Id,Clock.Frame.Tick,Life)&&!Life.Death);
        MatchBirth(Life,Body.birth);
        int Supports=0;
        float Total=0;
        for(int I=0;I<Body.grip.pairs;++I){
            const auto& Limb=Body.pair[I];
            Supports+=Limb.support[0]+Limb.support[1]>0;
            for(int J=0;J<2;++J){
                Total+=Limb.support[J];
                if(I+1==Pair){
                    assert(Limb.contact[J]==LL_SHORE_GRASP&&!Limb.support[J]&&!Limb.stroke[J]);
                    assert(Limb.x[J]==Body.grip.loadedX&&Limb.y[J]==Body.grip.loadedY);
                }else assert(Limb.contact[J]==(Limb.support[J]>=Limb.stroke[J]?LL_SHORE_FOOT:LL_SHORE_PADDLE));
            }
        }
        assert(Supports==Body.supportCount&&std::abs(Total-Body.support)<.00001f);
        if(Pair)assert(Body.grip.boundPair==Pair&&Body.load>0&&Body.propulsion<1);
        else assert(!Body.load&&Body.propulsion==1);
        return Body;
    }

    void NaturalCarry()
    {
        // No injected bindings. These are observations on the v2 path in
        // Sea 709. Compare every selected endpoint with the unbroken run.
        FLumeClock Clock;
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V2));
        TArray<uint8> Control,Copy;
        Control.SetNumZeroed(ll_size());
        assert(ll_init_rules(Control.GetData(),709,LL_RULE_WORKING_SHORE_V2));
        auto Step=MakeUnique<LLShoreTick>();
        const auto Check=[&](int Tick){
            Clock.Seek(Tick);Clock.Render();
            assert(Clock.CopyShore(Copy)&&Copy==Control&&Clock.Present()==Tick);
        };
        const auto Forward=[&](int Tick){
            const int Count=Tick-ll_tick(Control.GetData());
            assert(Count>0);
            ll_step(Control.GetData(),Count);
            Check(Tick);
        };
        LLShoreBody Other{};
        Check(0);
        assert(!Pose(Clock,1,0,0).grip.boundPair);
        Forward(3992);
        const auto Tilted=Pose(Clock,52,1,104);
        assert(Tilted.supportCount==1&&Tilted.tilt>1.f&&Tilted.slip>0.f);
        assert(Clock.ReadOppositeLoad(52,3992,Other)&&Other.scope.tick==3987&&!Other.grip.activePair);
        Forward(3997);
        const auto Free=Pose(Clock,52,0,0);
        assert(!Free.grip.boundPair&&!Free.tilt&&Free.supportCount==2&&Free.growth>Tilted.growth);
        assert(!std::memcmp(&Tilted.birth,&Free.birth,sizeof Free.birth));
        Forward(4116);
        Clock.Frame.Focus=51;
        const auto Held=Pose(Clock,51,2,18);
        assert(Held.grip.pairs==3&&Held.supportCount==2);
        assert(Clock.ReadOppositeLoad(51,4116,Other)&&Other.scope.tick==4111&&!Other.grip.activePair);
        const auto File=Clock.Export();
        assert(!File.IsEmpty());
        const auto Library=Clock.Library();
        const auto* Item=Library.FindByPredicate([&](const FSeaSave& S){return S.Leaf==FS::path(*File).filename().string();});
        assert(Item&&Item->Rules==LL_RULE_WORKING_SHORE_V2&&Item->Tick==4116&&Item->Focus==51);
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        assert(Clock.Restore(*Item)&&Clock.CopyShore(Copy)&&Copy==Control&&Clock.Frame.Focus==51);
        const auto Restored=Pose(Clock,51,2,18);
        assert(!std::memcmp(&Held,&Restored,sizeof Held));
        bool Moved=false;
        for(int T=4117;T<=4154;++T){
            assert(ll_shore_step(Control.GetData(),Step.Get())&&Step->scope.complete&&Step->scope.tick==T);
            Check(T);
            int Found=0;
            for(int I=0;I<Step->hauls;++I){
                const auto& H=Step->haul[I];
                if(H.holder!=51)continue;
                assert(H.reed.slot==18&&H.reed.born==Held.grip.reed.born&&H.pair==2);
                assert(H.release==(T==4154?LL_SHORE_RELEASE_GRIP:LL_SHORE_HELD));
                if(T<4154&&(H.before.x!=H.after.x||H.before.y!=H.after.y))Moved=true;
                ++Found;
            }
            assert(Found==1);
            if(T<4154)Pose(Clock,51,2,18);
        }
        const auto Released=Pose(Clock,51,0,0);
        assert(Moved&&!Released.grip.boundPair&&Released.supportCount==3);
        assert(!std::memcmp(&Held.birth,&Released.birth,sizeof Held.birth));
        assert(Clock.ReadOppositeLoad(51,4154,Other)&&Other.scope.tick==4153&&Other.grip.activePair==2);

        Forward(5376);
        assert(ll_shore_step(Control.GetData(),Step.Get())&&Step->scope.complete);
        Check(5377);
        bool DeathRelease=false;
        for(int I=0;I<Step->hauls;++I)
            if(Step->haul[I].holder==52&&Step->haul[I].release==LL_SHORE_RELEASE_DEATH)DeathRelease=true;
        assert(DeathRelease&&!Clock.Frame.Get(52)&&!Clock.ReadBodyAt(52,5377,Other)&&!Other.scope.complete);
        Forward(5562);
        FLifeRow Child;
        assert(Clock.Ledger.ReadOne(66,5562,Child)&&Child.Parent==51&&Child.Birth==5562);
        const auto Young=Pose(Clock,66,0,0);
        assert(!Young.growth&&!Young.grip.boundPair);
        Forward(7095);
        assert(!Clock.Frame.Get(51)&&!Clock.ReadOppositeLoad(51,7095,Other)&&!Other.scope.complete);
        Forward(7119);
        assert(Clock.Ledger.ReadOne(88,7119,Child)&&Child.Parent==71&&Child.Birth==7119);
        assert(Clock.Ledger.ReadOne(51,7119,Child)&&Child.Death==7095);
        assert(Clock.ReadBodyAt(51,7094,Other)&&!Clock.ReadBodyAt(51,7095,Other));
        const auto Run=Clock.Ledger.RunId();
        Clock.Seek(4116.75);Clock.Render();
        const auto Rewound=Pose(Clock,51,2,18);
        assert(!std::memcmp(&Held,&Rewound,sizeof Held));
        assert(Clock.ReadOppositeLoad(51,4116,Other)&&Other.scope.tick==4111);
        assert(!Clock.ReadBodyAt(51,4154,Other)&&!Other.scope.complete);
        assert(!Clock.Ledger.ReadOne(66,4116,Child)&&!Child.Id);
        assert(Clock.Ledger.ReadOne(51,4116,Child)&&!Child.Death);
        assert(Clock.Present()==7119&&Clock.Cursor()==4116.75&&Clock.Frame.Focus==51&&Clock.Ledger.RunId()==Run);
        Check(7119);
        std::printf("PASS unmodified v2 709 holder 51 pair 2 reed 18 saved 4116 released 4154 child 66 at 5562 death 7095, "
            "later child 88 of 71 at 7119, world %u tide %u\n",Clock.StateHash(),Clock.TideHash());
    }

    void BiasFamily()
    {
        FLumeClock Clock;
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V2)&&Clock.IsWorkingShore());
        Clock.Seek(9600);Clock.Render();
        TArray<FLifeRow> Rows;
        Clock.Ledger.ReadAt(9600,Rows);
        assert(Clock.Ledger.Complete()&&Rows.Num()==Clock.Record().serial);
        int Subject=0;
        for(const auto& Life:Rows){
            assert(Life.bHasBody&&Life.bHasBias);
            if(!Life.Parent){assert(Life.Bias==Life.Mutation);continue;}
            const auto& Parent=Rows[Life.Parent-1];
            assert(Parent.Era==Life.Era&&Parent.Gen+1==Life.Gen&&Parent.Root==Life.Root);
            const float Draw=Parent.Bias+Life.Mutation;
            assert(Life.Bias==(Draw>1?2-Draw:Draw< -1?-2-Draw:Draw));
            if(Parent.Parent&&!Life.Death&&Life.Entered>Clock.Oldest())Subject=Life.Id;
        }
        assert(Subject>0);
        const auto& Child=Rows[Subject-1];
        const auto& Parent=Rows[Child.Parent-1];
        const auto& Grandparent=Rows[Parent.Parent-1];
        Clock.Frame.Focus=Subject;
        TArray<uint8> Before,After;
        assert(Clock.CopyShore(Before));
        const auto Run=Clock.Ledger.RunId();
        const auto* Living=Clock.Frame.Get(Subject);
        assert(Living&&Living->bHasShoreBody);
        MatchBirth(Child,Living->ShoreBody.birth);
        LLShoreBody First{},Now{},Invalid{};
        assert(Clock.ReadBodyAt(Subject,Child.Entered,First)&&First.growth==0);
        assert(Clock.ReadBodyAt(Subject,9600,Now)&&Now.growth>=First.growth);
        assert(!std::memcmp(&Now,&Living->ShoreBody,sizeof Now));
        MatchBirth(Child,First.birth);
        const float LivingGrowth=Now.growth;
        assert(!Clock.ReadBodyAt(Subject,Child.Entered-1,Invalid)&&!Invalid.scope.complete);
        assert(!Clock.ReadOppositeLoad(Subject,Child.Entered,Invalid)&&!Invalid.scope.complete);
        assert(!Clock.ReadBodyAt(Subject,9601,Invalid)&&!Invalid.scope.complete);
        assert(Clock.CopyShore(After)&&After==Before&&Clock.Ledger.RunId()==Run);
        assert(Clock.Frame.Focus==Subject&&Clock.Cursor()==9600&&!Clock.InPast());

        const auto File=Clock.Export();
        assert(!File.IsEmpty()&&FS::path(*File).filename().string().find("Lumenlife-126Weight-709-9600-")==0);
        const auto Saves=Clock.Library();
        assert(Saves.Num()==1&&Saves[0].Rules==LL_RULE_WORKING_SHORE_V2);
        auto Wrong=Saves[0];Wrong.Rules=LL_RULE_WORKING_SHORE_V1;
        assert(!Clock.Restore(Wrong)&&Clock.CopyShore(After)&&After==Before);
        assert(Clock.Restore(Saves[0])&&Clock.CopyShore(After)&&After==Before&&Clock.Ledger.RunId()!=Run);
        for(const auto* Entry:{&Grandparent,&Parent,&Child}){
            FLifeRow Resumed;
            assert(Clock.Ledger.ReadOne(Entry->Id,9600,Resumed)&&Resumed.Parent==Entry->Parent);
            assert(Resumed.Reach==Entry->Reach&&Resumed.Power==Entry->Power&&Resumed.Bias==Entry->Bias&&
                Resumed.MutationKey==Entry->MutationKey&&Resumed.Mutation==Entry->Mutation);
        }
        Clock.Seek(Child.Entered-1);Clock.Render();
        assert(!Clock.ReadBodyAt(Subject,Child.Entered,Now)&&!Now.scope.complete);
        assert(!Clock.ReadOppositeLoad(Subject,9600,Now)&&!Now.scope.complete);
        assert(!Clock.Frame.Get(Subject)&&Clock.Present()==9600);
        std::printf("PASS v2 family %d / %d / %d, bias %.6f / %.6f / %.6f, birth %d growth %.6f to %.6f\n",
            Grandparent.Id,Parent.Id,Child.Id,Grandparent.Bias,Parent.Bias,Child.Bias,Child.Birth,
            First.growth,LivingGrowth);
    }
}

int main()
{
    FCommandLine::Flags="-LumeProof";
    for(uint32 Rules:{LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2})ShortLife(Rules);
    Family();
    BiasFamily();
    NaturalCarry();
    std::printf("PASS %zu bytes per life, %zu bytes per body sample, no portrait cache\n",sizeof(FLifeRow),sizeof(LLShoreBody));
}
