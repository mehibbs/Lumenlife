#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include "../../Source/Lumenlife/TipView.cpp"
#include "../../Source/Lumenlife/TipArchive.h"
#include "../../Source/Lumenlife/TipTrials.inl"

int main()
{
    using namespace LumeTips;
    FLumeClock Host;
    assert(Host.ResetRules(71038,110));
    Host.Seek(4699);Host.Seek(3857.5);Host.Render();
    TArray<uint8> Before,After;
    assert(Host.CopyShore(Before));
    const auto Run=Host.Ledger.RunId();
    const auto History=MakeUnique<LLHistory>(Host.Record());
    FTipArchive Archive;
    auto Clip=MakeUnique<FClip>();
    assert(Archive.Begin()&&Archive.Advance(*Clip)&&Archive.Tick()==128&&!Clip->BirthCount);
    Archive.Cancel();
    assert(!Archive.Advance(*Clip)&&!Clip->BirthCount&&!Clip->Verified);
    assert(Archive.Begin());
    int Slices=0;
    while(!Clip->BirthCount){
        const int T=Archive.Tick();
        assert(++Slices<=225&&Archive.Advance(*Clip)&&!Clip->Verified);
        if(!Clip->BirthCount)assert(Archive.Tick()==T+128);
    }
    assert(Slices==225&&Clip->BirthCount==10);
    for(int I=0;I<Clip->BirthCount;++I){
        const auto& B=Clip->Births[I];
        assert(B.Child.Birth==B.Through&&!B.Parent.Death&&!B.Child.Death);
        assert(B.Sea.Seed==71013&&B.Sea.Rules==110&&B.Sea.Era==2);
        if(I)assert(B.Parent.Id==Clip->Births[I-1].Child.Id);
    }
    assert(LumeTipTrials::Read(*Clip,{1,2,3,4})&&Clip->TurnCount==2);
    Clip->Verified=true;
    FPanel P;
    assert(P.Open(*Clip)&&P.Birth()->Added()==154&&!P.Birth()->Child.Spread);
    P.Handle(EKey::Tab);
    assert(P.Index()==8&&P.Birth()->Child.Id==292&&P.Birth()->Child.Spread==-1);
    P.Handle(EKey::Tab);
    assert(P.Index()==9&&P.Birth()->Lost()==79&&P.Birth()->Child.Key[0]==154);
    P.Handle(EKey::C);
    for(int Trial=0;Trial<2;++Trial){
        assert(P.Turn()&&P.Index()==Trial&&P.Step()==0);
        for(int J=0;J<16;++J)P.Handle(EKey::Right);
        int Arm=0;
        for(auto Key:{EKey::One,EKey::Two,EKey::Three,EKey::Four}){
            P.Handle(Key);
            assert(P.Step()==16&&P.Arm()==EArm(Arm++)&&P.Pose(P.Arm()));
            assert(P.Pose(P.Arm())->Cost>0);
        }
        P.Handle(EKey::Tab);
    }
    assert(P.Index()==0&&P.Step()==0);
    P.Handle(EKey::B);
    assert(P.Birth()->Child.Id==308);
    P.Handle(EKey::Escape);
    assert(P.Returning()&&!P.Birth()&&Host.CopyShore(After)&&Before==After);
    assert(Host.Ledger.RunId()==Run&&Host.Cursor()==3857.5&&Host.Present()==4699);
    assert(!std::memcmp(History.Get(),&Host.Record(),sizeof(LLHistory)));
    puts("PASS ten consecutive projected births, split, spread, loss, cancellation and paused player isolation");
}
