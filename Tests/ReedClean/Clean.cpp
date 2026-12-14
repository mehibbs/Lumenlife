#include "Canvas.h"
#include <cstdio>
using ShoreCanvas::FCanvas;
namespace EKeys=ShoreCanvas::EKeys;
using namespace LumeReach;
namespace ReedArchive {constexpr int StudyIndex=3;}
struct FKey
{
    EKeys::Key Code;
    FKey(EKeys::Key K=EKeys::Invalid):Code(K){}
    bool IsValid() const{return Code!=EKeys::Invalid;}
    bool operator==(FKey K) const{return Code==K.Code;}
};
struct ALumeStage
{
    ALumeStage* Observer=this;
    ALumeStage* ReedSession=this;
    bool Cancel=false;
    int Example=0;
    FPanel Model;
    FPanel* Reach=&Model;
    FKey Pressed;
    bool WasInputKeyJustPressed(FKey K) const{return Pressed==K;}
    void OpenReed(bool,int Index,int=-1){Example=Index;}
    void ReedInput(FKey Button);
    void Press(FKey Key)
    {
        Pressed=Key;
        ReedInput({});
        Pressed={};
    }
};
#include "Input.inl"

static void Route(int Width,int Height,float Scale,bool Miss)
{
    ALumeStage Host;
    auto& Panel=Host.Model;
    auto& View=Panel.View;
    FCanvas Canvas;
    Canvas.W=float(Width);
    Canvas.H=float(Height);
    Panel.TextScale=Scale;
    Panel.CanSwitch=true;
    const FSea Sea{{1,2,3,4},17,100,2};
    const FWindow Window{Sea,90,200,true};
    const FSubject Subject{Sea,{7,-8,2},23,5,2,70,3,14,89,9};
    FPass Pass{{Subject,100,{{13,10},{10,10},{30,10},{30,12}},true},
        {Subject,100,{{13,11},{10,11},{30,11},{30,13}},true},EPass::Displaced};
    if(Miss){
        Pass.Kind=EPass::NearMiss;
        Pass.After.Pose.Light=Pass.Before.Pose.Light;
    }
    assert(View.Open(EEntry::Home,Window,&Pass,nullptr,true));
    Panel.Scene.Current=Pass.After;
    Panel.Scene.Centre={10,10};
    Panel.Scene.Radius=10;
    Panel.Scene.HalfWidth=2;
    Panel.Scene.Pairs=3;
    Panel.Scene.LightRadius=1;
    const auto Click=[&](EKeys::Key Key){
        Canvas.Draw(Panel);
        for(const auto& Button:Canvas.Hits){
            if(Button.Key!=Key)continue;
            const float X=Button.X+Button.W*.5f;
            const float Y=Button.Y+Button.H*.5f;
            for(auto It=Canvas.Hits.rbegin();It!=Canvas.Hits.rend();++It){
                if(X<=It->X||Y<=It->Y||X>=It->X+It->W||Y>=It->Y+It->H)continue;
                assert(It->Key==Key);
                Host.ReedInput(Key);
                return;
            }
        }
        assert(false);
    };
    Click(EKeys::SpaceBar);
    View.Advance(.25);
    Canvas.Draw(Panel);
    assert(View.Running()&&View.Tick()==100&&View.CleanView());
    assert(!Canvas.Lines&&!Canvas.Says(L"light")&&!Canvas.Says(L"Tick"));
    assert(Canvas.Says(L"Show evidence")&&!Canvas.Offers(EKeys::B));
    const auto Lens=Panel.Camera(16./9.);
    Click(EKeys::H);
    View.Advance(.5);
    Canvas.Draw(Panel);
    assert(!View.Running()&&!View.CleanView()&&View.Tick()==100);
    assert(Canvas.Lines&&Canvas.Says(Miss?L"stayed in place":L"moved the light"));
    assert(Lens.Valid()&&Lens.Distance==Panel.Camera(16./9.).Distance);
    Host.Press(EKeys::H);
    assert(View.CleanView());
    Host.Press(EKeys::H);
    Click(EKeys::Right);
    assert(View.Tick()==101);
    Host.Press(EKeys::B);
    assert(View.Tick()==100&&View.Outline());
    Click(EKeys::H);
    Host.Press(EKeys::Left);
    assert(!View.CleanView()&&View.Tick()==99&&!View.Facts().HasOutline());
    Host.Press(EKeys::Escape);
    assert(View.Current()==EPage::Returning);
}
int main()
{
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440},std::pair{3840,2160}})
        for(float Scale:{1.f,1.5f,2.f})
            for(bool Miss:{false,true})Route(Size.first,Size.second,Scale,Miss);
    std::puts("PASS 24 clean play, evidence, keyboard, pointer, layout, contact, miss and return cases");
}
