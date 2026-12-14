#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"
#include "../../Source/Lumenlife/MealView.cpp"
#include "../../Source/Lumenlife/MealRecord.inl"

int main()
{
    using namespace LumeMeals;
    FLumeClock Host;
    assert(Host.ResetRules(71038,110));
    Host.Seek(4699);Host.Seek(3857.5);Host.Render();
    TArray<uint8> Before,After;
    assert(Host.CopyShore(Before));
    const auto Run=Host.Ledger.RunId();
    const auto History=MakeUnique<LLHistory>(Host.Record());
    auto Clip=MakeUnique<FClip>();
    assert(LumeMealRecord::Read(*Clip,{1,2,3,4})&&Clip->Valid()&&Clip->Count==6);
    auto Panel=MakeUnique<FPanel>();
    assert(Panel->Open(*Clip));
    const int Dates[]={1002,1193,979,4894,6412,7864};
    const int Eaters[]={32,32,29,50,62,59};
    for(int I=0;I<Clip->Count;++I){
        const auto& M=Clip->Meals[I];
        assert(Panel->Index()==I&&Panel->Tick()==M.Light.Born&&!Panel->Meal()&&Panel->Relative()<0);
        assert(!Panel->Enabled(EKey::C)&&!Panel->Enabled(EKey::F)&&!Panel->Enabled(EKey::D));
        assert(M.Tick==Dates[I]&&M.Eater.Id==Eaters[I]&&M.Sea.Rules==110&&M.Diet.Count==2);
        for(int J=0;J<M.PushCount;++J){
            assert(!Panel->Push(J));
            Panel->Handle(EKey::Right);
            assert(Panel->Push(J)&&Panel->Tick()==M.Pushes[J].Tick&&!Panel->Meal());
        }
        Panel->Handle(EKey::Right);
        assert(Panel->Meal()&&Panel->Tick()==M.Tick&&Panel->Pushes()==M.PushCount);
        assert(M.Reversed.Absorbed==M.Swapped.Absorbed);
        if(I<2){
            assert(M.Parent.Id==29&&Panel->Relative()==2&&M.Units==-1);
            assert(I?M.Inherited.Absorbed<M.Ordinary.Absorbed:M.Inherited.Absorbed>M.Ordinary.Absorbed);
        }else if(I==2){
            assert(!M.Parent.Id&&!M.Units&&Panel->Relative()<0&&M.Tick<Clip->Meals[0].Tick);
        }else if(I==3){
            assert(M.PushCount==30&&M.Inherited.Offered>M.Ordinary.Offered);
            assert(M.Inherited.Absorbed==M.Ordinary.Absorbed&&M.Inherited.Lost()>0);
        }else if(I==4){
            assert(M.Ordinal==2&&M.Before==122&&M.Ordinary.Absorbed==0&&M.Debit>0);
            assert(M.Diet.Lights[0].Nearby+M.Diet.Lights[1].Nearby==13);
        }else{
            assert(M.Sea.Era==2&&M.Light.Era==1&&M.Light.Born==6577);
            assert(M.Eater.Entered==7864&&!M.Parent.Id&&!M.Units&&Panel->Relative()<0);
        }
        Panel->Handle(EKey::Left);
        assert(!Panel->Meal()&&Panel->Relative()<0);
        Panel->Handle(EKey::Tab);
    }
    assert(Panel->Index()==0);
    Panel->Handle(EKey::Escape);
    assert(Panel->Returning()&&!Panel->Meal()&&Host.CopyShore(After)&&Before==After);
    assert(Host.Ledger.RunId()==Run&&Host.Cursor()==3857.5&&Host.Present()==4699);
    assert(!std::memcmp(History.Get(),&Host.Record(),sizeof(LLHistory)));
    puts("PASS six meals, hidden contacts, 30 pushes, reversed gains, cap, zero, earlier light and paused host");
}
