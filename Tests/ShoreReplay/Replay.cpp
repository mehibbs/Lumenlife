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

    void Rotation()
    {
        FLumeClock Clock;
        Clock.Reset(306);
        Visit(Clock,160);
        assert(Clock.Export(true).IsEmpty());
        const auto Manual=Save(Clock);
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
        int Mask[2]={},Count[2]={};
        bool Found=false;
        for(const auto& Item:Clock.Library()){
            if(Item.Leaf==Manual.Leaf)Found=true;
            if(!Item.bAuto)continue;
            assert(Item.bWild&&Item.Seed==709&&Item.Tick>=480&&Item.Tick<=960&&!(Item.Tick%160));
            ++Count[Item.bSocial];Mask[Item.bSocial]|=1<<(Item.Tick/160);
        }
        assert(Found&&Count[0]==4&&Count[1]==4&&Mask[0]==120&&Mask[1]==120);
        assert(Clock.Restore(Manual)&&!Clock.Frame.bWild&&!Clock.HasSocialMemory());
        std::puts("PASS four autos each for ordinary and social, failed move, manual classic");
    }
}

int main()
{
    assert(!FS::exists(*FPaths::ProjectSavedDir()));
    FCommandLine::Flags="-LumeProof";
    Carry();
    Past();
    Rotation();
    PROCESS_MEMORY_COUNTERS Memory{};
    assert(GetProcessMemoryInfo(GetCurrentProcess(),&Memory,sizeof Memory));
    std::printf("bytes context=%u world=%u history=%zu ring=%zu life=%zu peak-working-set=%zu\n",
        ll_size(),ll_state_size(),sizeof(LLHistory),32*(ll_size()+sizeof(LLHistory)),sizeof(FLifeRow),Memory.PeakWorkingSetSize);
}
