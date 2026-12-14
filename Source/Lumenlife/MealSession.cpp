#include "Landfall.h"
#include "MealView.h"
#include "MealRecord.inl"

void ALumeStage::OpenMeals()
{
    auto Clip=MakeUnique<LumeMeals::FClip>();
    const auto Run=FGuid::NewGuid();
    auto Panel=MakeShared<LumeMeals::FPanel>();
    Panel->Reduced=bReducedMotion;
    Panel->TextScale=1.f+.5f*ExplorerZoom;
    if(bMealProof&&FParse::Param(FCommandLine::Get(),TEXT("LumeMealsLarge")))Panel->TextScale=2;
    if(!LumeMealRecord::Read(*Clip,{Run.A,Run.B,Run.C,Run.D})||!Panel->Open(*Clip)){
        SaveError=TEXT("Could not verify the recorded lights.");
        return;
    }
    Meals=Panel;
    Hits.Reset();
}

void ALumeStage::MealInput(FKey Button)
{
    using LumeMeals::EKey;
    const struct {FKey Code;EKey Command;} Bindings[]={
        {EKeys::Escape,EKey::Escape},{EKeys::End,EKey::End},{EKeys::SpaceBar,EKey::Space},
        {EKeys::Left,EKey::Left},{EKeys::Right,EKey::Right},{EKeys::Tab,EKey::Tab},
        {EKeys::A,EKey::A},{EKeys::M,EKey::M},{EKeys::C,EKey::C},{EKeys::D,EKey::D},
        {EKeys::F,EKey::F},{EKeys::R,EKey::R},{EKeys::L,EKey::L},
        {EKeys::One,EKey::One},{EKeys::Two,EKey::Two},{EKeys::Three,EKey::Three},{EKeys::Four,EKey::Four}
    };
    for(const auto& Binding:Bindings){
        if(Button.IsValid()?Binding.Code==Button:Observer->WasInputKeyJustPressed(Binding.Code)){
            Meals->Handle(Binding.Command);
            break;
        }
    }
}

void ALumeStage::UpdateMeals(float Dt)
{
    if(Meals->Returning()){
        Meals.Reset();
        Hits.Reset();
    }else Meals->Advance(Dt);
}
