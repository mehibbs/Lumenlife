#include "../../Source/Lumenlife/MealView.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <type_traits>
#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
using namespace LumeMeals;

// Synthetic inputs for the projection. The source keys need not be
// consecutive and a light can have survived a change of era.
FClip Fixture()
{
    static_assert(std::is_trivially_copyable_v<FClip>);
    const FFood Fleck{17,37,900,EPattern::Halo};
    const FFood Grain{439,811,100,EPattern::Rim};
    FClip C;
    C.Verified=true;
    auto& M=C.Meals[C.Count++];
    M.Sea={{1,2,3,4},71038,LL_RULE_BLUEPRINT,2};
    M.Light={71038,1,75,800,2,Grain,{100,200}};
    M.Pushes[M.PushCount++]={1001,2,42,15,910,1,{104,200},{104,184},{104,216}};
    M.Tick=1002;
    M.At={104,200};
    M.Mouth={101,205};
    M.Radius=8;
    M.Eater={55,960,960};
    M.Parent={42,850,900};
    M.Units=-1;
    M.Before=114;
    M.Gross=10;
    M.Base=10;
    M.Debit=.12f;
    M.Other=Fleck;
    M.Ordinary={10,8};
    M.Inherited={10.105f,8};
    M.Swapped=M.Reversed={9.895f,8};
    M.Diet.Range=100;
    M.Diet.Lights[M.Diet.Count++]={Grain,1,1,8};
    M.Diet.Lights[M.Diet.Count++]={Fleck,0,2,0};
    M.Diet.Lights[M.Diet.Count++]={{49157,2909,500,EPattern::Plain},1,0,9};
    auto& P=C.Meals[C.Count++];
    P=M;
    P.Eater=M.Parent;
    P.Parent={};
    P.Light.Slot=45;
    P.Light.Food=Fleck;
    P.Other=Grain;
    P.PushCount=0;
    P.At=P.Light.Origin;
    P.Tick=980;
    P.Diet={};
    P.Units=0;
    P.Inherited=P.Swapped=P.Reversed=P.Ordinary;
    return C;
}

void Validation(const FClip& Clip)
{
    assert(Clip.Valid());
    int Count=0;
    const auto Invalid=[&](auto Corrupt){
        FClip D=Clip;
        Corrupt(D.Meals[0]);
        assert(!D.Valid());
        ++Count;
    };
    Invalid([](FMeal& M){M.Sea.Run={};});
    Invalid([](FMeal& M){M.Light.Seed=1;});
    Invalid([](FMeal& M){M.Light.Slot=0;});
    Invalid([](FMeal& M){M.Light.Generation=0;});
    Invalid([](FMeal& M){M.Light.Era=3;});
    Invalid([](FMeal& M){M.Light.Food.Source=0;});
    Invalid([](FMeal& M){M.Light.Food.PartA=900;});
    Invalid([](FMeal& M){M.PushCount=MaxPushes+1;});
    Invalid([](FMeal& M){M.Pushes[0].Tick=M.Tick;});
    Invalid([](FMeal& M){M.Pushes[0].To=M.Light.Origin;});
    Invalid([](FMeal& M){M.Pushes[0].Piece=193;});
    Invalid([](FMeal& M){M.At.X+=.1f;});
    Invalid([](FMeal& M){M.Radius=5;});
    Invalid([](FMeal& M){M.Mouth.X=std::numeric_limits<float>::quiet_NaN();});
    Invalid([](FMeal& M){M.Eater.Entered=M.Tick;});
    Invalid([](FMeal& M){M.Parent.Id=M.Eater.Id;});
    Invalid([](FMeal& M){M.Units=-2;});
    Invalid([](FMeal& M){M.Inherited.Absorbed=M.Inherited.Offered;});
    Invalid([](FMeal& M){M.Swapped.Offered=M.Inherited.Offered;});
    Invalid([](FMeal& M){M.Inherited.Offered+=.1f;});
    Invalid([](FMeal& M){M.Diet.Count=MaxFoods+1;});
    Invalid([](FMeal& M){M.Diet.Lights[2]=M.Diet.Lights[1];});
    Invalid([](FMeal& M){M.Diet.Lights[0].Nearby=320;});
    Invalid([](FMeal& M){M.Diet.Lights[0].Absorbed=0;});
    Invalid([](FMeal& M){M.Diet.Stolen=-1;});
    FClip D=Clip;
    D.Verified=false;assert(!D.Valid());
    D.Verified=true;
    D.Meals[1].Light.Slot=D.Meals[0].Light.Slot;
    assert(!D.Valid());
    ++D.Meals[1].Light.Generation;
    assert(D.Valid());
    std::printf("PASS %d invalid field changes plus missing verification and slot reuse\n",Count);
}

void Navigation(FClip C)
{
    FPanel P,Cancel;
    Cancel.Handle(EKey::Escape);
    assert(Cancel.Returning()&&!Cancel.Open(C));
    assert(P.Open(C)&&!P.Open(C)&&P.Active());
    C.Meals[0].Tick=5000;
    assert(P.Tick()==800&&!P.Meal()&&!P.Push(0)&&!P.Choice(1));
    assert(P.Light()->Era==1&&P.Position().Same({100,200})&&P.Relative()==-1);
    for(auto Key:{EKey::Left,EKey::C,EKey::D,EKey::F,EKey::Two}){
        assert(!P.Enabled(Key));P.Handle(Key);assert(P.Tick()==800&&!P.Meal());
    }
    P.Handle(EKey::Space);
    P.Advance(std::numeric_limits<float>::quiet_NaN());
    P.Advance(.125f);assert(P.Step()==0&&P.Running());
    P.Advance(100);assert(P.Tick()==1001&&!P.Meal()&&P.Push(0)->Piece==15&&!P.Push(1));
    P.Advance(.25f);assert(P.Tick()==1002&&P.Meal()&&!P.Running());
    P.Handle(EKey::C);assert(P.Page()==EPage::Copies&&P.Meal()->Inherited.Lost()>0);
    P.Handle(EKey::D);assert(P.Page()==EPage::Diet&&P.Meal()->Diet.Count==3);
    P.Handle(EKey::F);assert(P.Page()==EPage::Family&&P.Relative()==1);
    P.Handle(EKey::F);assert(P.Index()==1&&P.Tick()==980&&P.Relative()==-1);
    P.Handle(EKey::L);assert(P.Choice(0)&&!P.Meal()&&!P.Push(0));
    P.Handle(EKey::One);assert(P.Tick()==800&&P.Page()==EPage::Route);
    P.Handle(EKey::M);assert(P.Tick()==1002);
    P.Handle(EKey::Left);assert(P.Tick()==1001&&!P.Meal()&&P.Relative()==-1);
    P.Handle(EKey::A);assert(!P.Pushes()&&P.Position().Same({100,200}));
    P.Handle(EKey::Tab);assert(P.Index()==1&&P.Tick()==800);
    P.Handle(EKey::End);
    assert(P.Returning()&&!P.Light()&&!P.Meal()&&!P.Running()&&!P.Enabled(EKey::Escape));
    std::puts("PASS picker, earlier parent meal, replay, rewind, cancellation and detached copy");
}
}

int main()
{
    const auto Clip=Fixture();
    assert(Clip.Meals[0].Inherited.Lost()>2&&Clip.Meals[0].Ordinary.Lost()==2);
    assert(Clip.Meals[0].Diet.Count==3&&Clip.Meals[0].Light.Era<Clip.Meals[0].Sea.Era);
    Validation(Clip);
    Navigation(Clip);
    std::printf("PASS value clip %zu bytes, three profiles, earlier creation era, saturation\n",sizeof Clip);
}
