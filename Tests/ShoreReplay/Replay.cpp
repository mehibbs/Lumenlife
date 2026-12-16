// Compile the game clock and its checkpoint and ledger code without Unreal.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"

extern "C" void fixture_second_pair(int);

namespace
{
    void Visit(FLumeClock& Clock,int Tick)
    {
        Clock.Seek(Tick);
        Clock.Render();
        assert(Clock.Frame.Tick==Tick&&Clock.Record().tick==Tick&&Clock.Ledger.Complete());
        if(!Clock.Frame.Get(Clock.Frame.Focus))
            Clock.Frame.Focus=Clock.Frame.Bodies.IsEmpty()?0:Clock.Frame.Bodies[0].Id;
    }

    void Trace(const char* Caption,const FLumeClock& Clock)
    {
        std::printf("%s seed=%u live=%d cursor=%.2f focus=%d world=%u tide=%u social=%u lives=%d visible=%d\n",
            Caption,Clock.Frame.Seed,Clock.Present(),Clock.Cursor(),Clock.Frame.Focus,Clock.StateHash(),
            Clock.TideHash(),Clock.SocialHash(),Clock.Ledger.Num(),Clock.Record().serial);
    }

    void Match(const FLumeClock& A,const FLumeClock& B)
    {
        LLShoreHashes X{},Y{};
        assert(A.Frame.Rules==B.Frame.Rules&&A.ShoreHashes(X)&&B.ShoreHashes(Y)&&!std::memcmp(&X,&Y,sizeof X));
        assert(A.Frame.Tick==B.Frame.Tick&&A.Frame.Seed==B.Frame.Seed);
        assert(A.StateHash()==B.StateHash()&&A.TideHash()==B.TideHash()&&A.SocialHash()==B.SocialHash());
        assert(!std::memcmp(&A.Record(),&B.Record(),sizeof(LLHistory)));
        assert(!std::memcmp(&A.Sample().materials,&B.Sample().materials,sizeof(LLMaterials)));
        if(A.IsWorkingShore()){
            TArray<uint8> One,Two;
            assert(A.CopyShore(One)&&B.CopyShore(Two)&&One==Two);
        }
    }

    FSeaSave Save(FLumeClock& Clock,bool Auto=false)
    {
        const FString File=Clock.Export(Auto);
        assert(!File.IsEmpty());
        for(const FSeaSave& Item:Clock.Library()){
            if(Item.Leaf!=FS::path(*File).filename().string())continue;
            assert(Item.Tick==Clock.Frame.Tick&&Item.Seed==Clock.Frame.Seed&&Item.Focus==Clock.Frame.Focus);
            assert(Item.Rules==Clock.Frame.Rules);
            assert(Item.bWild==Clock.Frame.bWild&&Item.bSocial==Clock.HasSocialMemory()&&Item.bAuto==Auto);
            return Item;
        }
        std::abort();
    }

    void Carry()
    {
        FLumeClock Live;
        Live.Reset(71003,true);
        Visit(Live,12584);
        Live.Frame.Focus=105;
        assert(Live.Sample().materials.pieces[117].owner==105&&Live.Frame.Get(105)->Holding==118);
        Trace("carrying",Live);
        assert(!Live.Export().IsEmpty());
        FLumeClock Resumed;
        assert(Resumed.ResumeLatest()&&Resumed.Frame.Focus==105&&Resumed.Present()==12584);
        Match(Live,Resumed);
        Trace("resumed",Resumed);
        for(int Tick:{12585,12640,12645}){
            Visit(Live,Tick);Visit(Resumed,Tick);Match(Live,Resumed);
            if(Tick==12585){
                assert(!Live.Frame.Get(105)&&!Live.Sample().materials.pieces[117].owner);
                Trace("released",Resumed);
            }
        }
    }

    int PinLastLesson(FLumeClock& Clock)
    {
        const LLHistory& H=Clock.Record();
        for(int Seq=H.total;Seq>std::max(0,H.total-LL_HISTORY_CAP);--Seq){
            const LLMemory& Event=H.events[(Seq-1)%LL_HISTORY_CAP];
            if(Event.type!=LL_TAUGHT)continue;
            assert(Clock.TogglePin({Clock.Frame.Seed,1,H.epoch,Event.tick,Event.a,Event.b,Seq}));
            return Seq;
        }
        std::abort();
    }

    void Past()
    {
        FLumeClock Clock;
        Clock.Reset(709,true);
        Visit(Clock,4800);
        const int First=PinLastLesson(Clock);
        Visit(Clock,9600);
        const int Later=PinLastLesson(Clock);
        Clock.Seek(9600.25);Clock.Render();
        const auto Run=Clock.Ledger.RunId();
        const int Focus=Clock.Frame.Focus;
        assert(Clock.StateHash()==3312381551u&&Clock.TideHash()==3506400662u&&!Clock.SocialHash());
        assert(Clock.Oldest()==4800&&Clock.Cursor()==9600.25&&Clock.Ledger.Num()==121);
        Trace("before",Clock);
        Clock.Seek(4799);Clock.Render();
        assert(Clock.Cursor()==4800&&Clock.Present()==9600&&Clock.InPast()&&Clock.Export(true).IsEmpty());
        Clock.Frame.Focus=Clock.Frame.Bodies[0].Id;
        Trace("oldest",Clock);
        const FSeaSave Prior=Save(Clock);
        FLumeClock Restored;
        assert(Restored.Restore(Prior)&&Restored.Ledger.RunId()!=Run&&!Restored.InPast());
        assert(Restored.Present()==4800&&Restored.Ledger.Num()==Clock.Record().serial&&Restored.Ledger.Num()<121);
        assert(Restored.IsPinned(First)&&!Restored.IsPinned(Later)&&Clock.IsPinned(Later));
        Match(Clock,Restored);
        Trace("past resume",Restored);
        Clock.Seek(9600.25);Clock.Render();Clock.Frame.Focus=Focus;
        assert(Run==Clock.Ledger.RunId()&&!Clock.InPast()&&Clock.Cursor()==9600.25&&Clock.Frame.Get(Focus));
        Visit(Restored,9600);
        Match(Clock,Restored);
        Trace("after",Clock);
    }

    void Write(const FString& Path,const FString& Text)
    {
        assert(FFileHelper::SaveStringToFile(Text,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    }

    void OlderFiles(bool Create)
    {
        // Also leave prior names in both current folders. Neither listing
        // nor rotation may touch those files even when copied by hand.
        for(const char* Version:{"96","100","101","102","103","104","105","106","110","111","112","120","121","122","123","124","125","126","127","128","129","130","131","132","133","134","135","136","137","138","139","140","141","142","143"})for(const char* Prefix:{"Worlds","ProofWorlds"}){
            const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),FString(Prefix)+Version);
            if(Create)FS::create_directories(*Dir);
            for(const char* Kind:{"96H","100ReachAuto","101WeightAuto","102ReachAuto","103ReachAuto","104ReachAuto","105ReachAuto","106ReachAuto","106WeightAuto","110FormsAuto","111FormsAuto","112FormsAuto","112TasteAuto","120FormsAuto","120TasteAuto","121FormsAuto","121TasteAuto","122FormsAuto","122TasteAuto","123FormsAuto","123TasteAuto","124FormsAuto","124TasteAuto","125FormsAuto","125TasteAuto","126FormsAuto","126TasteAuto","127FormsAuto","127TasteAuto","128FormsAuto","128TasteAuto"}){
                const auto Path=FPaths::Combine(Dir,FString::Printf("Lumenlife-%s-709-160-1-11223344-12345678.lumen",Kind));
                if(Create)Write(Path,Kind);
                else{
                    FString Text;
                    assert(FFileHelper::LoadFileToString(Text,*Path)&&Text==Kind);
                }
            }
        }
    }

    void Paths()
    {
        for(const auto* Flag:{"-LumeProof","-LumeAudioProof","-LumeDawnProof","-LumeLearnProof",
            "-LumeWatch","-LumeCapture","-LumeBench","-LumeTour"}){
            FCommandLine::Flags=Flag;
            assert(SaveFolder()=="ReplayFixture/ProofWorlds143");
        }
        FCommandLine::Flags="";
        assert(SaveFolder()=="ReplayFixture/Worlds143");
        OlderFiles(true);
        FLumeClock Clock;
        assert(Clock.Library().IsEmpty());
        Clock.Reset(709,true);
        Visit(Clock,160);
        const auto Player=Save(Clock);
        assert(Player.Rules==LL_RULE_WILD);
        FCommandLine::Flags="-LumeReference";
        assert(Clock.Library().IsEmpty()&&!Clock.Restore(Player));
        Clock.Reset(306,true);
        Visit(Clock,160);
        const auto Reference=Save(Clock);
        assert(Reference.Rules==LL_RULE_REFERENCE&&Clock.Export(true).IsEmpty()&&Clock.Restore(Reference));
        FCommandLine::Flags="";
        assert(Clock.Library().Num()==1&&!Clock.Restore(Reference)&&Clock.Restore(Player));
        FCommandLine::Flags="-LumeProof";
        assert(Clock.Library().IsEmpty()&&!Clock.Restore(Player));
        FSeaSave Item;
        FString Nonce;
        const auto Name=[](int Tick){return SaveLeaf("Lumenlife-129V-",~0u,Tick,1,"8888FEEE","test");};
        assert(ReadSaveName(Name(FLumeClock::MaxReplayTicks),Item,Nonce)&&Item.Seed==~0u&&Item.Tick==FLumeClock::MaxReplayTicks);
        assert(!ReadSaveName(Name(FLumeClock::MaxReplayTicks+1),Item,Nonce)&&!ReadSaveName(Name(-1),Item,Nonce));
        assert(!ReadSaveName(SaveLeaf("Lumenlife-100Reach-",709,10869,107,"11223344","old"),Item,Nonce));
        assert(!ReadSaveName(SaveLeaf("Lumenlife-101Weight-",709,4116,51,"11223344","old"),Item,Nonce));
        assert(!ReadSaveName(SaveLeaf("Lumenlife-102Reach-",709,10064,104,"11223344","old"),Item,Nonce));
        assert(!ReadSaveName(SaveLeaf("Lumenlife-103Reach-",709,10064,104,"11223344","old"),Item,Nonce));
        for(const char* Version:{"104","105","106","110","111","112","120","121","122","123","124","125","126","127","128"}){
            for(const char* Kind:{"R","S","V","H","W","A","Reach","ReachAuto","Weight","WeightAuto","Forms","FormsAuto","Taste","TasteAuto"}){
                const auto Old=FString::Printf("Lumenlife-%s%s-",Version,Kind);
                assert(!ReadSaveName(SaveLeaf(*Old,709,10064,104,"11223344","old"),Item,Nonce));
            }
        }
        assert(!ReadSaveName("Lumenlife-129Export-709-4800-00001111.lumen",Item,Nonce));
        assert(!ReadSaveName("Lumenlife-129V-0709-40-1-00000000-AAAAAAAA.lumen",Item,Nonce));
        assert(!ReadSaveName("Lumenlife-129V-709-40-1-0000000G-AAAAAAAA.lumen",Item,Nonce));
        assert(!ReadSaveName("Lumenlife-129V-709-40-1-00000000-AAAAAAAQ.lumen",Item,Nonce));
        std::puts("PASS player, proof, reference and old folders isolated, seven-day metadata boundary");
    }

    void Rotation()
    {
        FLumeClock Clock;
        Clock.Reset(306);
        Visit(Clock,160);
        assert(Clock.Export(true).IsEmpty());
        const auto Manual=Save(Clock);
        for(uint32 Rules:{LL_RULE_WILD,LL_RULE_SOCIAL,LL_RULE_WORKING_SHORE_V1,LL_RULE_WORKING_SHORE_V2}){
            assert(Clock.ResetRules(709,Rules)&&Clock.Frame.Rules==Rules);
            for(int I=1;I<=6;++I){
                Visit(Clock,I*160);
                Save(Clock,true);
            }
        }
        IFileManager::Get().FailMove=true;
        assert(Clock.Export(true).IsEmpty());
        IFileManager::Get().FailMove=false;
        int Mask[4]={},Count[4]={};
        bool Found=false;
        for(const auto& Item:Clock.Library()){
            if(Item.Leaf==Manual.Leaf)Found=true;
            if(!Item.bAuto)continue;
            assert(Item.bWild&&Item.Seed==709&&Item.Tick>=480&&Item.Tick<=960&&!(Item.Tick%160));
            const int Index=Item.Rules==LL_RULE_WORKING_SHORE_V2?3:Item.Rules==LL_RULE_WORKING_SHORE_V1?2:Item.bSocial?1:0;
            ++Count[Index];Mask[Index]|=1<<(Item.Tick/160);
            if(Item.Tick==960)assert(Clock.Restore(Item)&&Clock.Frame.Rules==Item.Rules);
        }
        assert(Found);
        for(int I=0;I<4;++I)assert(Count[I]==4&&Mask[I]==120);
        assert(Clock.Restore(Manual)&&!Clock.Frame.bWild&&!Clock.HasSocialMemory());
        std::puts("PASS four autos per wild rule, failed move, manual classic");
    }

    void CheckGrip(const FLumeClock& Clock,int Actor,int Reed,int Pair)
    {
        const auto* Body=Clock.Frame.Get(Actor);
        if(!Body||Body->Holding!=Reed||!Body->bHasShoreGrip)
            std::fprintf(stderr,"tick %d actor %d holds %d, expected %d, grip available %d\n",
                Clock.Frame.Tick,Actor,Body?Body->Holding:-1,Reed,Body&&Body->bHasShoreGrip);
        assert(Body&&Body->Holding==Reed&&Body->bHasShoreGrip);
        const auto& Grip=Body->ShoreGrip;
        assert(Body->bHasShoreBody&&Body->ShoreBody.scope.tick==Clock.Frame.Tick&&
            !std::memcmp(&Grip,&Body->ShoreBody.grip,sizeof Grip));
        assert(Grip.id==Actor&&Grip.birth==Body->Birth&&Grip.pairs==Body->Pairs);
        assert(Grip.boundPair==Pair&&Grip.activePair==(Reed?Pair:0)&&Grip.reed.slot==Reed);
        if(!Reed){
            assert(!Grip.reed.born&&!Grip.loadedX&&!Grip.loadedY&&!Grip.grabOffset);
            return;
        }
        const auto& Piece=Clock.Frame.Fronds[Reed-1];
        const auto& Source=Clock.Sample().materials.pieces[Reed-1];
        assert(Piece.Owner==Actor&&Piece.Born==Grip.reed.born&&Piece.Born==Source.born);
        assert(Piece.Revision==Source.revision&&Piece.Placed==Source.placed);
        assert(Grip.grabOffset==Source.grabOffset&&Grip.slipX==Source.slipX&&Grip.slipY==Source.slipY);
        TArray<uint8> Copy;
        LLShoreGrip Native{};
        assert(Clock.CopyShore(Copy)&&ll_shore_grip(Copy.GetData(),Actor,&Native));
        assert(!std::memcmp(&Native,&Grip,sizeof Grip));
    }

    void Sweep()
    {
        FLumeClock Clock;
        assert(Clock.Reset(709,true,false,true)&&Clock.IsWorkingShore());
        Visit(Clock,10868);
        Clock.Frame.Focus=107;
        CheckGrip(Clock,107,0,1);
        const auto Before=Save(Clock);
        assert(Before.Leaf.StartsWith("Lumenlife-129Reach-709-10868-107-"));
        TArray<uint8> Expected,Copy;
        assert(Clock.CopyShore(Expected));
        auto Info=MakeUnique<LLShoreTick>();
        assert(ll_shore_step(Expected.GetData(),Info.Get())&&Info->scope.complete);
        assert(Info->scope.version==LL_SHORE_ABI&&Info->scope.tick==10869&&Info->scope.seed==709&&
            Info->scope.epoch==Clock.Frame.Epoch&&Info->scope.rules==LL_RULE_WORKING_SHORE_V1);
        const LLShoreEffect* Move=nullptr;
        for(int I=0;I<Info->effects;++I)if(Info->effect[I].light.slot==270)Move=&Info->effect[I];
        assert(Move&&Move->holder==107&&Move->pair==1&&Move->reed.slot==27&&
            Move->reed.born==Clock.Frame.Fronds[26].Born&&Move->light.born==10568&&Move->light.generation==4);
        const LLShoreEffect Effect=*Move;
        Visit(Clock,10869);
        assert(Clock.CopyShore(Copy)&&Copy==Expected);
        const auto After=Save(Clock);
        CheckGrip(Clock,107,27,1);
        LLShoreBody Prior{};
        assert(Clock.ReadOppositeLoad(107,10869,Prior)&&Prior.scope.tick==10868&&!Prior.grip.activePair);
        assert(!Clock.ReadBodyAt(107,10870,Prior)&&!Prior.scope.complete);
        Trace("sweep",Clock);
        LLShoreHashes Hash{};
        assert(Clock.ShoreHashes(Hash)&&Hash.rules&&Hash.body&&Hash.lights);
        std::printf("Working Shore rules=%u rulesHash=%u bodyHash=%u lightsHash=%u\n",
            Clock.Frame.Rules,Hash.rules,Hash.body,Hash.lights);
        {
            FLumeClock Earlier;
            assert(Earlier.Restore(Before));
            CheckGrip(Earlier,107,0,1);
            Visit(Earlier,10869);Match(Clock,Earlier);
        }
        FLumeClock Later;
        assert(Later.Restore(After));
        Match(Clock,Later);
        assert(ll_shore_step(Expected.GetData(),Info.Get())&&Info->scope.complete&&Info->scope.tick==10870);
        int Found=0;
        for(int I=0;I<Info->meals;++I){
            const LLShoreMeal& Meal=Info->meal[I];
            if(Meal.light.slot!=Effect.light.slot)continue;
            assert(Meal.light.born==Effect.light.born&&Meal.light.generation==Effect.light.generation);
            assert(Meal.eater==107&&std::abs(Meal.absorbed-13.5803442f)<.00001f);
            ++Found;
        }
        assert(Found==1);
        Visit(Clock,10870);Visit(Later,10870);Match(Clock,Later);
        assert(Clock.CopyShore(Copy)&&Copy==Expected);
        const auto Run=Clock.Ledger.RunId();
        Trace("before inspection",Clock);
        Clock.Seek(10868.75);Clock.Render();
        CheckGrip(Clock,107,0,1);
        assert(!Clock.Frame.Fronds[26].Owner);
        assert(!Clock.ReadOppositeLoad(107,10869,Prior)&&!Prior.scope.complete);
        assert(!Clock.ReadBodyAt(107,Clock.Oldest()-1,Prior)&&!Prior.scope.complete);
        assert(Clock.CopyShoreAt(Clock.Oldest(),Copy)&&ll_tick(Copy.GetData())==Clock.Oldest());
        assert(!Clock.CopyShoreAt(Clock.Oldest()-1,Copy)&&Copy.IsEmpty());
        assert(!Clock.CopyShoreAt(10869,Copy)&&Copy.IsEmpty());
        assert(Clock.CopyShoreAt(10868,Copy));
        TArray<uint8> Viewed;
        assert(Clock.CopyShore(Viewed)&&Copy==Viewed);
        ll_step(Copy.GetData(),2);
        assert(Copy==Expected&&Clock.InPast()&&Clock.Cursor()==10868.75&&Clock.Present()==10870);
        assert(Clock.CopyShore(Copy)&&Copy==Viewed&&Clock.Ledger.RunId()==Run&&Clock.Frame.Focus==107);
        Trace("viewed",Clock);
        Visit(Clock,10870);
        assert(Clock.CopyShore(Copy)&&Copy==Expected&&Clock.Ledger.RunId()==Run&&Clock.Frame.Focus==107);
        Trace("after inspection",Clock);
        Visit(Clock,10965);Visit(Later,10965);Match(Clock,Later);
        assert(Clock.Reset(709,true));
        Visit(Clock,160);
        assert(!Clock.IsWorkingShore()&&!Clock.Frame.Bodies[0].bHasShoreGrip);
        assert(!Clock.CopyShore(Copy)&&Copy.IsEmpty()&&!Clock.CopyShoreAt(1,Viewed)&&Viewed.IsEmpty());
        std::puts("PASS before and after sweep, exact light and eater, 96-tick continuation, private copies");
    }

    void SecondPair()
    {
        fixture_second_pair(1);
        FLumeClock Clock;
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        Visit(Clock,0);
        const auto Genesis=Save(Clock);
        const uint32 World=Clock.StateHash(),Tide=Clock.TideHash();
        LLShoreHashes Bound{},Normal{};
        assert(Clock.ShoreHashes(Bound));
        fixture_second_pair(0);
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        Visit(Clock,0);
        assert(Clock.StateHash()==World&&Clock.TideHash()==Tide&&Clock.ShoreHashes(Normal));
        assert(Bound.body!=Normal.body&&Bound.rules==Normal.rules&&Bound.lights==Normal.lights);
        assert(!Clock.Restore(Genesis));
        fixture_second_pair(1);
        TArray<uint8> Control;
        Control.SetNumZeroed(ll_size());
        assert(ll_init_rules(Control.GetData(),709,LL_RULE_WORKING_SHORE_V1));
        LLShoreGrip Grip{};
        int Tick=0;
        for(int T=1;T<=9600&&!Tick;++T){
            ll_step(Control.GetData(),1);
            const auto& M=*ll_materials(Control.GetData());
            for(int I=0;I<M.count;++I){
                const LLFrond& P=M.pieces[I];
                if(P.owner&&P.grabTick<T&&ll_shore_grip(Control.GetData(),P.owner,&Grip)&&Grip.activePair==2){
                    Tick=T;
                    break;
                }
            }
        }
        assert(Tick==3893&&Grip.id==41&&Grip.reed.slot==153);
        assert(Clock.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        Visit(Clock,Tick);
        Clock.Frame.Focus=Grip.id;
        CheckGrip(Clock,Grip.id,Grip.reed.slot,2);
        const auto File=Save(Clock);
        TArray<uint8> Copy;
        assert(Clock.CopyShore(Copy)&&Copy==Control);
        const auto Run=Clock.Ledger.RunId();
        fixture_second_pair(0);
        assert(!Clock.Restore(File)&&Clock.Ledger.RunId()==Run&&Clock.CopyShore(Copy)&&Copy==Control);
        fixture_second_pair(1);
        assert(Clock.Restore(File)&&Clock.CopyShore(Copy)&&Copy==Control);
        CheckGrip(Clock,Grip.id,Grip.reed.slot,2);
        Trace("alternate pair resume",Clock);
        LLShoreBody Previous{};
        assert(Clock.ReadOppositeLoad(41,3893,Previous)&&Previous.scope.tick==3891&&!Previous.grip.activePair);
        auto Step=MakeUnique<LLShoreTick>();
        bool Moved=false,Released=false;
        FLifeRow Child;
        for(int T=Tick+1;T<=4090;++T){
            assert(ll_shore_step(Control.GetData(),Step.Get())&&Step->scope.complete&&Step->scope.tick==T);
            for(int I=0;I<Step->hauls&&!Released;++I){
                const auto& Haul=Step->haul[I];
                if(Haul.holder!=Grip.id)continue;
                assert(Haul.pair==2&&Haul.reed.slot==Grip.reed.slot&&Haul.reed.born==Grip.reed.born);
                if(Haul.release==LL_SHORE_HELD){
                    if(Haul.before.x!=Haul.after.x||Haul.before.y!=Haul.after.y)Moved=true;
                }else{
                    assert(Moved&&T==3898&&Haul.release!=LL_SHORE_UNKNOWN&&Haul.release!=LL_SHORE_RELEASE_DEATH);
                    Released=true;
                }
            }
            if(T>3898&&T<4089)continue;
            Visit(Clock,T);
            assert(Clock.CopyShore(Copy)&&Copy==Control);
            if(T<=3898)CheckGrip(Clock,Grip.id,Released?0:Grip.reed.slot,2);
            if(T==3898)assert(Clock.ReadOppositeLoad(41,T,Previous)&&Previous.scope.tick==3897&&Previous.grip.activePair==2);
            if(T==4089)assert(!Clock.Ledger.ReadOne(56,T,Child));
        }
        assert(Released&&Clock.Ledger.ReadOne(56,4090,Child)&&Child.Parent==41&&Child.Birth==4090);
        const auto Parents=Clock.Forebears(56);
        assert(!Parents.IsEmpty()&&Parents[0].Id==41);
        CheckGrip(Clock,56,0,2);
        Visit(Clock,Tick);
        CheckGrip(Clock,Grip.id,Grip.reed.slot,2);
        assert(!Clock.Ledger.ReadOne(56,Clock.Frame.Tick,Child)&&!Child.Id);
        fixture_second_pair(0);
        std::printf("PASS pair 2 holder %d reed %d saved %d, moved, released 3898, child 56 born 4090, wrong binding rejected\n",
            Grip.id,Grip.reed.slot,Tick);
    }

    void Reseed()
    {
        FLumeClock Live,Restored;
        assert(Live.Reset(70020,true));
        Visit(Live,7882);
        assert(Live.Frame.Bodies.IsEmpty()&&!Live.Frame.Focus);
        const auto Empty=Save(Live);
        assert(!Empty.Focus&&Restored.Restore(Empty));
        Match(Live,Restored);
        Visit(Live,7930);Visit(Restored,7930);
        Match(Live,Restored);
        assert(Live.Frame.Epoch==2&&Live.Frame.Bodies.Num()==30);
        const auto NewEra=Save(Live);
        assert(Restored.Restore(NewEra));
        Match(Live,Restored);
        Visit(Restored,7929);
        assert(Restored.Frame.Epoch==1&&Restored.Frame.Bodies.IsEmpty());
        std::puts("PASS empty sea, new era and rewind before new founders");
    }

    void Damage()
    {
        FLumeClock Clock;
        assert(Clock.ResetRules(709,LL_RULE_WILD));
        Visit(Clock,160);
        const FSeaSave Original=Save(Clock);
        const auto File=FPaths::Combine(SaveFolder(),Original.Leaf);
        FString Json;
        assert(FFileHelper::LoadFileToString(Json,*File));
        assert(Json.StartsWith("{\"format\":\"lumen-12.9\",\"schema\":129001,\"rules\":3,"));
        assert(Json.find("\"rulesHash\":0,\"bodyHash\":0,\"lightsHash\":0,")!=FString::npos);

        // Try every bad file from a fractional past cursor in another ecology.
        assert(Clock.ResetRules(709,LL_RULE_SOCIAL));
        Visit(Clock,9620);
        Clock.Seek(9600.25);Clock.Render();
        Clock.Frame.Focus=Clock.Frame.Bodies[0].Id;
        const auto Run=Clock.Ledger.RunId();
        const auto Focus=Clock.Frame.Focus;
        const auto Record=Clock.Record();
        const int Lives=Clock.Ledger.Num();
        const auto Unchanged=[&]{
            assert(Clock.Ledger.RunId()==Run&&Clock.Frame.Focus==Focus&&Clock.Ledger.Num()==Lives);
            assert(Clock.Frame.Rules==LL_RULE_SOCIAL&&Clock.InPast()&&Clock.Cursor()==9600.25&&Clock.Present()==9620);
            assert(Clock.StateHash()==2582052840u&&Clock.TideHash()==2560111041u&&Clock.SocialHash()==1353585997u);
            assert(!std::memcmp(&Record,&Clock.Record(),sizeof Record));
        };
        Trace("before rejection",Clock);
        assert(!Clock.ResetRules(306,LL_RULE_UNKNOWN)&&!Clock.ResetRules(306,LL_SHORE_ABI));
        assert(!Clock.ResetRules(306,LL_RULE_SHORE_FIXED)&&!Clock.ResetRules(306,LL_RULE_SHORE_MARKER));
        assert(!Clock.Reset(306,true,true,true)&&!Clock.Reset(306,false,false,true));
        Unchanged();
        int Rejections=0;
        const auto Reject=[&](const FSeaSave& Bad){
            assert(!Clock.Restore(Bad));
            Unchanged();++Rejections;
        };
        FSeaSave Wrong=Original;
        ++Wrong.Seed;Reject(Wrong);
        Wrong=Original;++Wrong.Tick;Reject(Wrong);
        Wrong=Original;++Wrong.Focus;Reject(Wrong);
        Wrong=Original;Wrong.bAuto=true;Reject(Wrong);
        Wrong=Original;Wrong.bWild=false;Reject(Wrong);
        Wrong=Original;Wrong.bSocial=true;Reject(Wrong);
        Wrong=Original;Wrong.Rules=LL_RULE_WORKING_SHORE_V1;Reject(Wrong);
        Wrong=Original;Wrong.Leaf="../"+Wrong.Leaf;Reject(Wrong);
        Write(File,Json.Left(Json.Len()-1));Reject(Original);
        Write(File,Json.Left(100));Reject(Original);
        Write(File,Json+FString(256,'x'));Reject(Original);
        FString Altered=Json;
        Altered[Altered.find("\"origin\":\"")+20]='!';
        Write(File,Altered);Reject(Original);
        Write(File,Json);

        // Even a matching file checksum cannot substitute for reconstruction.
        const auto Reseal=[&](const FString& Text){
            FSeaSave Bad=Original;
            Bad.Leaf=SaveLeaf("Lumenlife-129V-",Bad.Seed,Bad.Tick,Bad.Focus,"CAFEBABE",Text);
            const auto Path=FPaths::Combine(SaveFolder(),Bad.Leaf);
            Write(Path,Text);
            Reject(Bad);
            IFileManager::Get().Delete(*Path);
        };
        Reseal(Altered);
        // A new filename and a recomputed checksum do not upgrade a save.
        for(const auto& Old:{std::pair{"lumen-10.0","100001"},std::pair{"lumen-10.1","101001"},
                             std::pair{"lumen-10.2","102001"},std::pair{"lumen-10.3","103001"},
                             std::pair{"lumen-10.4","104001"},std::pair{"lumen-10.5","105001"},std::pair{"lumen-10.6","106001"},std::pair{"lumen-11.0","110001"},std::pair{"lumen-11.1","111001"},std::pair{"lumen-11.2","112001"},std::pair{"lumen-12.0","120001"},std::pair{"lumen-12.1","121001"},std::pair{"lumen-12.2","122001"},std::pair{"lumen-12.3","123001"},std::pair{"lumen-12.4","124001"},std::pair{"lumen-12.5","125001"},std::pair{"lumen-12.6","126001"},std::pair{"lumen-12.7","127001"},std::pair{"lumen-12.8","128001"}}){
            FString Previous=Json;
            Previous.replace(Previous.find("lumen-12.9"),10,Old.first);
            Previous.replace(Previous.find("129001"),6,Old.second);
            Reseal(Previous);
        }
        for(const char* Field:{"schema","rules","hz","tick","seed","checksum","tide","social","rulesHash","bodyHash","lightsHash"}){
            FString Test=Json;
            const FString Key=FString::Printf("\"%s\":",Field);
            const auto At=Test.find(Key);
            assert(At!=FString::npos);
            char& Digit=Test[At+Key.size()];
            Digit=Digit=='1'?'2':'1';
            Reseal(Test);
        }
        const auto Pin=Json.find("\"pins\":\"")+8;
        for(const auto* Bad:{"161.1,","160.0,","1.1,1.2,1.3,1.4,1.5,"}){
            FString Test=Json;
            Test.insert(Pin,Bad);
            Reseal(Test);
        }
        // A nudge needs its own input log. This copy is valid but cannot
        // be reproduced from just the seed and clock in a standard save.
        std::vector<uint8> Copy(ll_size());
        ll_init_wild(Copy.data(),709);ll_step(Copy.data(),160);
        assert(ll_nudge(Copy.data(),1,326,514)&&ll_valid(Copy.data()));
        FString Nudged=SaveHeader(*SaveFormat(LL_RULE_WILD),709,160,Original.Focus);
        Nudged+=SaveChecks(ll_tide_hash(Copy.data()),0,ll_hash(Copy.data()),{});
        Nudged+=FBase64::Encode(ll_bytes(Copy.data()),ll_state_size());
        Nudged+="\"}";
        Reseal(Nudged);
        Trace("after rejection",Clock);
        const auto Social=Save(Clock);
        assert(Social.Leaf.StartsWith("Lumenlife-129W-709-9600-"));
        assert(Clock.Restore(Social)&&Clock.SocialHash()==1353585997u&&Clock.Present()==9600);
        assert(Clock.Restore(Original)&&Clock.Frame.Rules==LL_RULE_WILD&&Clock.Present()==160);
        Clock.Seek(161);
        assert(Clock.Export().IsEmpty());
        std::printf("PASS %d rejected saves, preserved live run and preview, social and wild restore\n",Rejections);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    assert(!FS::exists(*FPaths::ProjectSavedDir()));
    Paths();
    Carry();
    Past();
    Rotation();
    Damage();
    Sweep();
    SecondPair();
    Reseed();
    OlderFiles(false);
    PROCESS_MEMORY_COUNTERS Memory{};
    assert(GetProcessMemoryInfo(GetCurrentProcess(),&Memory,sizeof Memory));
    std::printf("bytes context=%u world=%u history=%zu ring=%zu life=%zu peak-working-set=%zu\n",
        ll_size(),ll_state_size(),sizeof(LLHistory),32*(ll_size()+sizeof(LLHistory)),sizeof(FLifeRow),Memory.PeakWorkingSetSize);
    std::printf("bytes grip=%zu caller-owned tick=%zu\n",sizeof(LLShoreGrip),sizeof(LLShoreTick));
}
