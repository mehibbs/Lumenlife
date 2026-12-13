// Compile the game clock and its checkpoint and ledger code without Unreal.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"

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

    void Paths()
    {
        for(const auto* Flag:{"-LumeProof","-LumeAudioProof","-LumeDawnProof","-LumeLearnProof",
            "-LumeWatch","-LumeCapture","-LumeBench","-LumeTour"}){
            FCommandLine::Flags=Flag;
            assert(SaveFolder()=="ReplayFixture/ProofWorlds100");
        }
        FCommandLine::Flags="";
        assert(SaveFolder()=="ReplayFixture/Worlds100");
        for(const char* Name:{"Worlds96","ProofWorlds96","Worlds100","ProofWorlds100"}){
            const auto Dir=FPaths::Combine(FPaths::ProjectSavedDir(),Name);
            FS::create_directories(*Dir);
            Write(Dir+"/Lumenlife-96H-709-160-1-11223344-12345678.lumen","older");
        }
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
        const auto Name=[](int Tick){return SaveLeaf("Lumenlife-100V-",~0u,Tick,1,"8888FEEE","test");};
        assert(ReadSaveName(Name(FLumeClock::MaxReplayTicks),Item,Nonce)&&Item.Seed==~0u&&Item.Tick==FLumeClock::MaxReplayTicks);
        assert(!ReadSaveName(Name(FLumeClock::MaxReplayTicks+1),Item,Nonce)&&!ReadSaveName(Name(-1),Item,Nonce));
        assert(!ReadSaveName("Lumenlife-100Export-709-4800-00001111.lumen",Item,Nonce));
        assert(!ReadSaveName("Lumenlife-100V-0709-40-1-00000000-AAAAAAAA.lumen",Item,Nonce));
        assert(!ReadSaveName("Lumenlife-100V-709-40-1-0000000G-AAAAAAAA.lumen",Item,Nonce));
        assert(!ReadSaveName("Lumenlife-100V-709-40-1-00000000-AAAAAAAQ.lumen",Item,Nonce));
        std::puts("PASS player, proof, reference and old folders isolated, seven-day metadata boundary");
    }

    void Rotation()
    {
        FLumeClock Clock;
        Clock.Reset(306);
        Visit(Clock,160);
        assert(Clock.Export(true).IsEmpty());
        const auto Manual=Save(Clock);
        // Exercise the reserved rule bucket with filenames only. The native
        // contract rejects creation until the physics is available.
        FString Newest;
        for(int I=1;I<=6;++I){
            Newest=SaveLeaf("Lumenlife-100ReachAuto-",709,I*160,1,"10000000","name only");
            Write(FPaths::Combine(SaveFolder(),Newest),"name only");
        }
        for(bool Social:{false,true}){
            Clock.Reset(709,true,Social);
            for(int I=1;I<=6;++I){
                Visit(Clock,I*160);
                Save(Clock,true);
            }
        }
        IFileManager::Get().FailMove=true;
        assert(Clock.Export(true).IsEmpty());
        IFileManager::Get().FailMove=false;
        int Reserved=0;
        for(const auto& Item:Clock.Library())if(Item.Rules==LL_RULE_WORKING_SHORE_V1)++Reserved;
        assert(Reserved==6);
        RotateAutosaves(Clock.Library(),SaveFolder(),Newest,LL_RULE_WORKING_SHORE_V1);
        int Mask[3]={},Count[3]={};
        bool Found=false;
        for(const auto& Item:Clock.Library()){
            if(Item.Leaf==Manual.Leaf)Found=true;
            if(!Item.bAuto)continue;
            assert(Item.bWild&&Item.Seed==709&&Item.Tick>=480&&Item.Tick<=960&&!(Item.Tick%160));
            const int Index=Item.Rules==LL_RULE_WORKING_SHORE_V1?2:Item.bSocial?1:0;
            ++Count[Index];Mask[Index]|=1<<(Item.Tick/160);
        }
        assert(Found);
        for(int I=0;I<3;++I)assert(Count[I]==4&&Mask[I]==120);
        assert(Clock.Restore(Manual)&&!Clock.Frame.bWild&&!Clock.HasSocialMemory());
        std::puts("PASS four autos per rule (Working Shore names, ordinary and social saves), failed move, manual classic");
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
        assert(Json.StartsWith("{\"format\":\"lumen-10.0\",\"schema\":100001,\"rules\":3,"));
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
        assert(!Clock.ResetRules(306,LL_RULE_WORKING_SHORE_V1));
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
            Bad.Leaf=SaveLeaf("Lumenlife-100V-",Bad.Seed,Bad.Tick,Bad.Focus,"CAFEBABE",Text);
            const auto Path=FPaths::Combine(SaveFolder(),Bad.Leaf);
            Write(Path,Text);
            Reject(Bad);
            IFileManager::Get().Delete(*Path);
        };
        Reseal(Altered);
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
        assert(Social.Leaf.StartsWith("Lumenlife-100W-709-9600-"));
        assert(Clock.Restore(Social)&&Clock.SocialHash()==1353585997u&&Clock.Present()==9600);
        assert(Clock.Restore(Original)&&Clock.Frame.Rules==LL_RULE_WILD&&Clock.Present()==160);
        Clock.Seek(161);
        assert(Clock.Export().IsEmpty());
        std::printf("PASS %d rejected saves, preserved live run and preview, social and wild restore\n",Rejections);
    }
}

int main()
{
    assert(!FS::exists(*FPaths::ProjectSavedDir()));
    Paths();
    Carry();
    Past();
    Rotation();
    Damage();
    PROCESS_MEMORY_COUNTERS Memory{};
    assert(GetProcessMemoryInfo(GetCurrentProcess(),&Memory,sizeof Memory));
    std::printf("bytes context=%u world=%u history=%zu ring=%zu life=%zu peak-working-set=%zu\n",
        ll_size(),ll_state_size(),sizeof(LLHistory),32*(ll_size()+sizeof(LLHistory)),sizeof(FLifeRow),Memory.PeakWorkingSetSize);
}
