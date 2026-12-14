#include "../../Source/Lumenlife/MealView.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <type_traits>
#include "Canvas.h"
#ifdef MEAL_VIEW_RECORDING
#include "MealRecord.inl"
#endif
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
    Invalid([](FMeal& M){M.Parent.Birth-=1;});
    Invalid([](FMeal& M){M.ParentUnits=-1;});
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

void Layout(const FClip& C,int Width,int Height,float Scale)
{
    FMealCanvas Canvas(Width,Height);
    FPanel P,Cancel;
    P.TextScale=Cancel.TextScale=Scale;
    P.Reduced=Width==1920;
    const bool Capture=Width==1280&&Scale==2;
    const auto Click=[&](EKey Key){Canvas.Click(P,Key);};
    Canvas.Render(Cancel);
    assert(Canvas.Has("Checking"));
    Canvas.Click(Cancel,EKey::Escape);
    assert(Cancel.Returning()&&Canvas.Captions.empty());
    assert(P.Open(C));
    Canvas.Render(P);
    assert(Canvas.Has("appears")&&!Canvas.Has("#55")&&!Canvas.Has("1002")&&!Canvas.Has("Reed 15"));
    if(Capture)Canvas.Save(L"FixtureArrival.png");
    Click(EKey::L);
    assert(Canvas.Has("Pick a light")&&Canvas.Has("Fleck")&&Canvas.Has("Grain")&&!Canvas.Has("#55"));
    if(Capture)Canvas.Save(L"FixturePicker.png");
    Click(EKey::One);
    Click(EKey::Right);
    assert(Canvas.Has("Reed 15 moved")&&Canvas.Has("#42")&&!Canvas.Has("#55")&&!Canvas.Has("1002"));
    if(Capture)Canvas.Save(L"FixturePush.png");
    Click(EKey::Right);
    assert(Canvas.Has("#55")&&Canvas.Has("1002")&&Canvas.Has("8.0000")&&Canvas.Has("2.0000"));
    assert(Canvas.Has("survived from era 1 into era 2"));
    if(Capture)Canvas.Save(L"FixtureContact.png");
    Click(EKey::C);
    assert(Canvas.Has("At the cap")&&Canvas.Has("10.1050")&&Canvas.Has("9.8950"));
    if(Capture)Canvas.Save(L"FixtureCopies.png");
    Click(EKey::D);
    assert(Canvas.Has("P2909")&&Canvas.Has("49157")&&Canvas.Has("Pearls")&&Canvas.Has("earlier removals"));
    if(Capture)Canvas.Save(L"FixtureDiet.png");
    Click(EKey::F);
    assert(Canvas.Has("#42")&&Canvas.Has("#55")&&Canvas.Has("980"));
    if(Capture)Canvas.Save(L"FixtureFamily.png");
    Click(EKey::F);
    assert(P.Tick()==980&&!Canvas.Has("#55")&&!Canvas.Has("1002")&&!Canvas.Has("1001"));
    Click(EKey::D);assert(Canvas.Has("No verified intake"));
    Click(EKey::F);assert(Canvas.Has("No earlier meal")&&Canvas.Has("Founder"));
    Click(EKey::R);Click(EKey::Tab);
    assert(!P.Meal()&&!P.Pushes());
    Click(EKey::M);Click(EKey::Left);
    assert(!Canvas.Has("#55")&&!Canvas.Has("1002"));
    Click(EKey::A);assert(!Canvas.Has("1001"));
    Click(EKey::Space);
    P.Advance(.25f);Canvas.Render(P);assert(P.Tick()==1001);
    Click(EKey::Space);assert(!P.Running());
    Click(EKey::Escape);assert(P.Returning());
    std::printf("PASS %d frames %dx%d at %.0f%%, minimum text fit %.2f%%\n",
        Canvas.Frames,Width,Height,100.*Scale,100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
}

void Boundaries(FClip C)
{
    FMealCanvas Canvas(1280,720);
    FPanel P;
    P.TextScale=2;
    // Six unrelated recorded items and three appearances. Artwork and
    // position in the list cannot select a meal by themselves.
    for(int I=2;I<6;++I){
        auto& M=C.Meals[I];
        M=C.Meals[1];
        M.Light.Slot+=I;
        M.Tick+=I;
        M.Light.Food={49150+I,2900+I,500,I==2?EPattern::Plain:EPattern::Halo};
        M.Other=M.Light.Food;
        ++C.Count;
    }
    auto& Full=C.Meals[4];
    Full.Before=122;
    Full.Ordinal=2;
    Full.Light.Era=Full.Sea.Era;
    Full.Inherited.Absorbed=Full.Ordinary.Absorbed=Full.Reversed.Absorbed=Full.Swapped.Absorbed=0;
    auto& Diet=C.Meals[0].Diet;
    for(int I=Diet.Count;I<MaxFoods;++I){
        Diet.Lights[I]={{313+I,450+I,500,EPattern::Rim},1,0,7};
        ++Diet.Count;
    }
    Diet.Pearls=12;
    Diet.Remains=2;
    Diet.Lost=1;
    Diet.Received=5.25;
    Diet.Given=4.5;
    assert(P.Open(C));
    Canvas.Render(P);
    const auto Click=[&](EKey K){Canvas.Click(P,K);};
    Click(EKey::M);Click(EKey::D);
    assert(Canvas.Has("P457")&&Canvas.Has("5.2500")&&Canvas.Has("4.5000"));
    Click(EKey::L);
    assert(Canvas.Has("Page 1 of 2")&&Canvas.Has("P2902")&&!Canvas.Has("P2905"));
    Click(EKey::Four);
    assert(P.Index()==3&&Canvas.Has("P2903"));
    Click(EKey::L);Click(EKey::Tab);
    assert(Canvas.Has("Page 2 of 2")&&Canvas.Has("P2905")&&!P.Enabled(EKey::Three));
    Click(EKey::Two);assert(P.Index()==5&&Canvas.Has("P2905"));
    Click(EKey::L);Click(EKey::One);Click(EKey::M);
    assert(Canvas.Has("Meal 2")&&Canvas.Has("zero energy"));
    Click(EKey::C);assert(Canvas.Has("Every copy kept zero"));
    Click(EKey::Escape);
    FClip Empty;
    Empty.Verified=true;
    FPanel NoMeal,Gap;
    assert(NoMeal.Open(Empty));Canvas.Render(NoMeal);assert(Canvas.Has("No verified contact"));
    Empty.Interrupted=true;
    assert(Gap.Open(Empty));Canvas.Render(Gap);assert(Canvas.Has("interrupted"));
    std::printf("PASS %d frames, six choices, eight profiles, zero credit and interrupted record, fit %.2f%%\n",
        Canvas.Frames,100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
}

void NoHindsight(FClip C)
{
    FPanel Earlier,Later;
    assert(Earlier.Open(C));
    // Change the future tick, eater and position at contact without
    // changing the first recorded push or the arrival.
    auto& M=C.Meals[0];
    M.Tick+=20;
    ++M.Eater.Id;
    M.Mouth.X+=3;
    M.Pushes[M.PushCount++]={1005,2,46,16,920,1,{105,201},{102,190},{109,215}};
    M.At={105,201};
    assert(Later.Open(C));
    FMealCanvas Canvas(1280,720);
    for(int Step=0;Step<3;++Step){
        Canvas.Render(Earlier);
        const auto Pixels=Canvas.Pixels();
        Canvas.Render(Later);
        assert((Pixels==Canvas.Pixels())==(Step<2));
        Earlier.Handle(EKey::Right);
        Later.Handle(EKey::Right);
    }
    std::puts("PASS different later events leave arrival and first push pixel-identical");
}

#ifdef MEAL_VIEW_RECORDING
void RecordedSizes(const FClip& C,int Width,int Height,float Size)
{
    FPanel P;
    P.TextScale=Size;
    P.Reduced=true;
    assert(P.Open(C));
    FMealCanvas Canvas(Width,Height);
    for(int I=0;I<C.Count;++I){
        assert(P.Index()==I);
        Canvas.Render(P);
        for(auto Key:{EKey::M,EKey::C,EKey::D,EKey::F}){
            P.Handle(Key);
            Canvas.Render(P);
        }
        if(I==3){
            P.Handle(EKey::R);P.Handle(EKey::Left);Canvas.Render(P);
            assert(P.Tick()==4890&&Canvas.Has("Reed 8"));
        }
        P.Handle(EKey::Tab);
    }
    P.Handle(EKey::L);Canvas.Render(P);
    P.Handle(EKey::Tab);Canvas.Render(P);
    std::printf("PASS %d recorded frames %dx%d at %.0f%%, fit %.2f%%\n",
        Canvas.Frames,Width,Height,100.*Size,100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
}

void Recording()
{
    FClip C;
    assert(LumeMealRecord::Read(C,{1,2,3,4})&&C.Count==6);
    unsigned char Before[sizeof C];
    std::memcpy(Before,&C,sizeof C);
    FPanel P;
    FMealCanvas Canvas(1280,720);
    P.TextScale=2;
    assert(P.Open(C));
    const auto Click=[&](EKey Key){Canvas.Click(P,Key);};
    Canvas.Render(P);
    assert(P.Tick()==872&&!P.Meal()&&!Canvas.Has("#32")&&!Canvas.Has("1002"));
    Canvas.Save(L"Arrival162.png");
    Click(EKey::L);
    assert(Canvas.Has("Page 1 of 2")&&!Canvas.Has("#32")&&!Canvas.Has("1193"));
    Canvas.Save(L"Lights.png");
    Click(EKey::One);Click(EKey::Right);
    assert(P.Tick()==1002&&P.Meal()->Eater.Id==32&&Canvas.Has("9.9364"));
    Canvas.Save(L"Grain32.png");
    Click(EKey::C);
    assert(Canvas.Has("+0.1082")&&Canvas.Has("-0.1082")&&Canvas.Has("10.0446")&&!Canvas.Has("1193"));
    Canvas.Save(L"Copies32.png");
    Click(EKey::D);
    assert(P.Meal()->Diet.Lights[0].Meals==0&&P.Meal()->Diet.Lights[1].Nearby==1);
    Click(EKey::Tab);Click(EKey::M);Click(EKey::C);
    assert(P.Tick()==1193&&P.Meal()->Eater.Id==32&&Canvas.Has("Fleck  -0.1082"));
    Canvas.Save(L"Fleck32.png");
    Click(EKey::D);
    assert(P.Meal()->Diet.Lights[0].Meals==1&&P.Meal()->Diet.Lights[1].Nearby==4);
    Click(EKey::F);
    assert(P.Relative()==2&&Canvas.Has("#29")&&Canvas.Has("979"));
    Canvas.Save(L"Family32.png");
    Click(EKey::F);
    assert(P.Tick()==979&&!Canvas.Has("#32")&&!Canvas.Has("1002")&&!Canvas.Has("1193"));
    Click(EKey::D);
    assert(Canvas.Has("7.9945")&&Canvas.Has("1.9459")&&Canvas.Has("6.2199"));
    Canvas.Save(L"Transfers29.png");
    Click(EKey::Tab);
    assert(P.Tick()==4014&&!P.Pushes()&&!Canvas.Has("Reed 8")&&!Canvas.Has("4894"));
    Click(EKey::Space);
    for(int I=0;I<30;++I){
        P.Advance(.25f);
        Canvas.Render(P);
        assert(P.Tick()==4861+I&&P.Pushes()==I+1&&P.Push(I)->Piece==8&&!P.Push(I+1));
        assert(Canvas.Has("Reed 8")&&!Canvas.Has("4894")&&!Canvas.Has("Recorded gain"));
        assert(!P.Meal()&&!P.RelatedMeal()&&!P.Enabled(EKey::D));
    }
    Canvas.Save(L"Reed8.png");
    P.Advance(.25f);
    Canvas.Render(P);
    assert(!P.Running()&&P.Tick()==4894&&Canvas.Has("#50")&&Canvas.Has("10.7579"));
    Click(EKey::C);
    assert(Canvas.Has("At the cap")&&Canvas.Has("16.0067")&&Canvas.Has("15.9512"));
    Canvas.Save(L"Cap50.png");
    Click(EKey::R);Click(EKey::Left);
    assert(P.Tick()==4890&&!P.Meal()&&!Canvas.Has("10.7579"));
    Click(EKey::L);Click(EKey::Tab);Click(EKey::One);
    assert(P.Tick()==5313&&!Canvas.Has("#62"));
    Click(EKey::M);
    assert(P.Tick()==6412&&Canvas.Has("Meal 2")&&Canvas.Has("zero energy"));
    Canvas.Save(L"Full62.png");
    Click(EKey::D);
    const auto& D=P.Meal()->Diet;
    assert(D.Lights[0].Nearby==6&&D.Lights[1].Nearby==7&&Canvas.Has("earlier removals"));
    Canvas.Save(L"Nearby62.png");
    Click(EKey::Tab);assert(P.Tick()==6577&&P.Light()->Era==1&&!Canvas.Has("era 2")&&!Canvas.Has("7864"));
    Click(EKey::Right);
    assert(P.Tick()==7864&&Canvas.Has("survived from era 1 into era 2")&&Canvas.Has("#59"));
    Canvas.Save(L"Era59.png");
    Click(EKey::F);
    assert(Canvas.Has("Founder")&&Canvas.Has("7714")&&Canvas.Has("7864")&&P.Relative()==-1);
    Click(EKey::R);Click(EKey::Left);
    assert(!P.Meal()&&!Canvas.Has("#59")&&!Canvas.Has("7864"));
    Click(EKey::Escape);
    assert(P.Returning()&&!std::memcmp(Before,&C,sizeof C));
    std::printf("PASS %d recorded HUD frames, six lights, 30 moves, earlier-era founder, family, cap and zero, fit %.2f%%\n",
        Canvas.Frames,100.*Canvas.MinFit);
    assert(Canvas.MinFit>.97f);
    RecordedSizes(C,1280,720,1);
    RecordedSizes(C,1920,1080,1);
    RecordedSizes(C,1920,1080,2);
}
#endif
}

int main()
{
    const auto Clip=Fixture();
    assert(Clip.Meals[0].Inherited.Lost()>2&&Clip.Meals[0].Ordinary.Lost()==2);
    assert(Clip.Meals[0].Diet.Count==3&&Clip.Meals[0].Light.Era<Clip.Meals[0].Sea.Era);
    Validation(Clip);
    Navigation(Clip);
    std::printf("PASS value clip %zu bytes, three profiles, earlier creation era, saturation\n",sizeof Clip);
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token=0;
    assert(Gdiplus::GdiplusStartup(&Token,&Setup,nullptr)==Gdiplus::Ok);
    for(float Scale:{1.f,2.f}){
        Layout(Clip,1280,720,Scale);
        Layout(Clip,1920,1080,Scale);
    }
    Boundaries(Clip);
    NoHindsight(Clip);
#ifdef MEAL_VIEW_RECORDING
    Recording();
#endif
    Gdiplus::GdiplusShutdown(Token);
}
