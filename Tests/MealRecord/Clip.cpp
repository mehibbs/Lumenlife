#include "../../Source/Lumenlife/MealRecord.inl"
#include "../FoodCatalogue/Examples.h"
#include "../../LumenCore/Core/food_yield.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
using namespace LumeMeals;
constexpr std::array<unsigned,4> Run{1,2,3,4};

void CheckOffer(const FMeal& M,const FGain& Gain,int PartA,int Units)
{
    float Value=0;
    assert(ll_food_offer(&Value,LL_FOOD_YIELD_VERSION,M.Base,M.Ordinary.Offered,PartA,Units,.5f));
    assert(Gain.Offered==Value);
    assert(Gain.Absorbed==std::min(Value,122.f-M.Before));
}

void CheckMeal(const FMeal& M)
{
    assert(M.Sea.Run==Run&&M.Sea.Rules==LL_RULE_BLUEPRINT);
    const auto& L=M.Light;
    LLFoodBook Book;
    LLFoodItem Item;
    assert(ll_food_open(&Book,M.Sea.Seed,M.Sea.Rules,&mixed));
    assert(ll_food_assign(&Book,L.Era,L.Slot,L.Born,L.Generation,L.Origin.X,L.Origin.Y,&Item));
    assert(Item.tag.source==L.Food.Source&&Item.tag.profile==L.Food.Profile);
    assert(ll_food_profile(&Book.table,Item.tag.profile)->partA==L.Food.PartA);
    LLFoodAllocation Gene;
    assert(ll_food_birth(&Gene,LL_FOOD_YIELD_VERSION,M.Sea.Seed,M.Sea.Era,
                         M.Parent.Id,M.Eater.Id,M.ParentUnits,0));
    assert(Gene.units==M.Units);
    CheckOffer(M,M.Ordinary,L.Food.PartA,0);
    CheckOffer(M,M.Inherited,L.Food.PartA,M.Units);
    CheckOffer(M,M.Swapped,M.Other.PartA,M.Units);
    CheckOffer(M,M.Reversed,L.Food.PartA,-M.Units);
    assert(M.Diet.Count==2&&M.Diet.Range>M.Radius);
    assert(M.Diet.Lights[0].Food.Profile==FLECK&&M.Diet.Lights[1].Food.Profile==GRAIN);
}

void CheckCursor(const FClip& Clip)
{
    FPanel Panel;
    assert(Panel.Open(Clip));
    for(int I=0;I<Clip.Count;++I){
        const auto& M=Clip.Meals[I];
        assert(Panel.Index()==I&&Panel.Tick()==M.Light.Born&&Panel.Position().Same(M.Light.Origin));
        for(int J=0;J<=M.PushCount;++J){
            assert(!Panel.Meal()&&Panel.Relative()==-1&&!Panel.Push(J)&&Panel.Pushes()==J);
            for(auto Key:{EKey::C,EKey::D,EKey::F}){
                assert(!Panel.Enabled(Key));
                Panel.Handle(Key);
                assert(Panel.Page()==EPage::Route&&!Panel.Meal());
            }
            if(J==M.PushCount)break;
            Panel.Handle(EKey::Right);
            const auto* Push=Panel.Push(J);
            assert(Push&&Push->Tick==4861+J&&Push->Holder==50&&Push->Piece==8&&Push->Born==3852);
            assert(Push->Revision==2&&Push->Tick==Panel.Tick()&&!Push->A.Same(Push->B));
            assert(Panel.Position().Same(M.Pushes[J].To));
        }
        Panel.Handle(EKey::Right);
        assert(Panel.Meal()&&Panel.Tick()==M.Tick&&Panel.Position().Same(M.At));
        assert(Panel.Meal()->Eater.Same(M.Eater)&&Panel.Relative()==(I<2?2:-1));
        Panel.Handle(EKey::C);
        assert(Panel.Page()==EPage::Copies);
        Panel.Handle(EKey::D);
        assert(Panel.Page()==EPage::Diet);
        Panel.Handle(EKey::R);
        Panel.Handle(EKey::Left);
        assert(!Panel.Meal()&&Panel.Relative()==-1&&Panel.Tick()<M.Tick);
        Panel.Handle(EKey::Tab);
    }
    Panel.Handle(EKey::M);
    Panel.Handle(EKey::F);
    Panel.Handle(EKey::F);
    assert(Panel.Index()==2&&Panel.Tick()==979&&Panel.Relative()==-1);
    Panel.Handle(EKey::L);
    assert(!Panel.Meal()&&Panel.Relative()==-1&&!Panel.Push(0));
    Panel.Handle(EKey::Tab);
    Panel.Handle(EKey::One);
    assert(Panel.Index()==4&&!Panel.Meal()&&Panel.Tick()==5313);
    Panel.Handle(EKey::Tab);
    assert(Panel.Index()==5&&!Panel.Meal()&&Panel.Tick()==6577&&Panel.Light()->Era==1);
    Panel.Handle(EKey::M);
    assert(Panel.Meal()->Sea.Era==2&&Panel.Tick()==7864&&Panel.Relative()==-1);
    Panel.Handle(EKey::Left);
    assert(!Panel.Meal()&&Panel.Tick()==6577);
    Panel.Handle(EKey::Escape);
    assert(Panel.Returning()&&!Panel.Meal()&&!Panel.Light());
}
}

int main()
{
    FClip Clip;
    assert(LumeMealRecord::Read(Clip,Run)&&Clip.Verified&&Clip.Valid()&&Clip.Count==6);
    for(int I=0;I<Clip.Count;++I)CheckMeal(Clip.Meals[I]);
    const auto& First=Clip.Meals[0];
    const auto& Second=Clip.Meals[1];
    const auto& Parent=Clip.Meals[2];
    const auto& Pushed=Clip.Meals[3];
    const auto& Full=Clip.Meals[4];
    const auto& Founder=Clip.Meals[5];
    assert(First.Tick==1002&&First.Eater.Id==32&&Second.Tick==1193&&Second.Eater.Same(First.Eater));
    assert(First.Inherited.Absorbed>First.Ordinary.Absorbed&&Second.Inherited.Absorbed<Second.Ordinary.Absorbed);
    assert(First.Diet.Lights[0].Meals==0&&Second.Diet.Lights[0].Meals==1&&Second.Diet.Lights[1].Meals==2);
    assert(First.Diet.Lights[1].Nearby==1&&Second.Diet.Lights[1].Nearby==4);
    assert(Parent.Eater.Same(First.Parent)&&Parent.Eater.Id==29&&Parent.Eater.Birth==-92);
    assert(Parent.Diet.Stolen>0&&Parent.Diet.Lost>0&&Parent.Diet.Received>0);
    assert(Pushed.PushCount==30&&Pushed.Tick==4894&&Pushed.Eater.Id==50);
    assert(Pushed.Inherited.Offered>Pushed.Ordinary.Offered&&Pushed.Inherited.Absorbed==Pushed.Ordinary.Absorbed);
    assert(Pushed.Diet.Given>0&&Pushed.Diet.Received>0&&Pushed.Diet.Lights[1].Meals==12);
    assert(Full.Tick==6412&&Full.Ordinal==2&&Full.Before==122&&Full.Ordinary.Absorbed==0);
    assert(Full.Diet.Lights[0].Meals==1&&!Full.Diet.Lights[0].Absorbed&&Full.Diet.Lights[1].Meals==8);
    assert(Full.Diet.Lights[0].Nearby==6&&Full.Diet.Lights[1].Nearby==7);
    assert(Founder.Sea.Seed==71013&&Founder.Eater.Id==59&&Founder.Eater.Entered==Founder.Tick);
    assert(Founder.Eater.Birth==7714&&Founder.Tick==7864&&Founder.Ordinal==1&&!Founder.Parent.Id);
    assert(Founder.Light.Era==1&&Founder.Sea.Era==2&&Founder.Light.Slot==93&&Founder.Light.Generation==5);
    assert(!Founder.Diet.Lights[0].Meals&&Founder.Diet.Lights[1].Meals==1);
    CheckCursor(Clip);
    FClip Other;
    assert(LumeMealRecord::Read(Other,{4,3,2,1})&&!Other.Meals[0].Sea.Same(First.Sea));
    Other.Meals[0]=First;
    assert(!Other.Valid());
    Other=Clip;
    Other.Meals[3].Pushes[4].Tick=Other.Meals[3].Pushes[3].Tick;
    assert(!Other.Valid());
    assert(!LumeMealRecord::Read(Other,{})&&!Other.Verified&&!Other.Count&&!Other.Valid());
    assert(Clip.Valid());
    std::puts("PASS six verified clips, 30 dated pushes, ordered credit, era boundary, family link, rewind and fresh run");
}
