#include "../../Source/Lumenlife/MealView.h"
#include <cassert>
#include <cstdio>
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
    return C;
}
}

int main()
{
    const auto Clip=Fixture();
    assert(Clip.Meals[0].Inherited.Lost()>2&&Clip.Meals[0].Ordinary.Lost()==2);
    assert(Clip.Meals[0].Diet.Count==3&&Clip.Meals[0].Light.Era<Clip.Meals[0].Sea.Era);
    std::printf("PASS value clip %zu bytes, three profiles, earlier creation era, saturation\n",sizeof Clip);
}
