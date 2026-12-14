#pragma once
#include "../ShoreReplay/Standalone.h"
#define UE_ARRAY_COUNT(A) std::size(A)
#include "../../Source/Lumenlife/LumeNames.h"
#include "../../Source/Lumenlife/BlueprintView.h"
#include "../BlueprintView/Canvas.h"

// Keep the released 11.0 software font, hit dimensions and colour checks.
// Only the stage member and the actual control codes differ in this HUD.
struct FTipCanvas:BlueprintCanvas::FCanvas
{
    using FCanvas::FCanvas;
    using FKey=LumeTips::EKey;
    using FPanel=LumeTips::FPanel;
    struct EKeys {
        static constexpr auto AnyKey=FKey::None,Escape=FKey::Escape,Left=FKey::Left,Right=FKey::Right,
            B=FKey::B,C=FKey::C,Tab=FKey::Tab,SpaceBar=FKey::Space,
            One=FKey::One,Two=FKey::Two,Three=FKey::Three,Four=FKey::Four;
    };
    struct FTarget {Bounds Area;FKey Key;};
    std::vector<FTarget> Targets;
    std::vector<Bounds> Strokes;
    int Shields=0,Frames=0;
    float MouseX=-1,MouseY=-1;

    bool Target(float X,float Y,float Width,float Height,FKey Key)
    {
        Bounds R{X,Y,Width*K,Height*K};
        Inside(R);
        if(Key==FKey::None){
            assert(!X&&!Y&&std::abs(W-R.Width)<.01f&&std::abs(H-R.Height)<.01f);
            ++Shields;
            return false;
        }
        assert(R.Width>=38&&R.Height>=38);
        for(const auto& Other:Targets)assert(!R.IntersectsWith(Other.Area));
        Targets.push_back({R,Key});
        return R.Contains(MouseX,MouseY);
    }
    void DrawLine(float X,float Y,float U,float V,Ink Colour,float Weight)
    {
        Bounds R(std::min(X,U)-Weight*.5f,std::min(Y,V)-Weight*.5f,
            std::abs(U-X)+Weight,std::abs(V-Y)+Weight);
        Inside(R);Strokes.push_back(R);
        FCanvas::DrawLine(X,Y,U,V,Colour,Weight);
    }
    void Fit(const FString& S,float X,float Y,float Px,float Limit,Ink Colour,float Align)
    {
        const auto Width=TextWidth(S,Px);
        if(Width>Limit*1.03f)std::printf("Fit %.2f for %s\n",Limit/Width,*S);
        FCanvas::Fit(S,X,Y,Px,Limit,Colour,Align);
    }
    void Paint(FPanel& State)
    {
        struct FStage {FPanel* Tips;};
        const FStage Host{&State};
        const auto* A=&Host;
#define FLinearColor Gdiplus::Color
#include "../../Source/Lumenlife/TipView.inl"
#undef FLinearColor
    }
    void Render(FPanel& State)
    {
        Targets.clear();Labels.clear();Captions.clear();Strokes.clear();Shields=0;
        Draw.Clear(Ink(12,39,52));
        Paint(State);++Frames;
        assert(Shields==1);
        for(const auto& Line:Strokes)for(const auto& Label:Labels)assert(!Label.IntersectsWith(Line));
        for(int Id=int(FKey::Left);Id<=int(FKey::Escape);++Id){
            const auto Key=FKey(Id);
            const auto N=std::count_if(Targets.begin(),Targets.end(),[&](const FTarget& T){return T.Key==Key;});
            assert(N==int(State.Enabled(Key)));
        }
    }
    void Click(FPanel& State,FKey Key)
    {
        const auto Found=std::find_if(Targets.begin(),Targets.end(),[&](const FTarget& T){return T.Key==Key;});
        assert(Found!=Targets.end());
        MouseX=Found->Area.X+Found->Area.Width*.5f;
        MouseY=Found->Area.Y+Found->Area.Height*.5f;
        Render(State);
        FKey Pressed=FKey::None;
        for(const auto& T:Targets)if(T.Area.Contains(MouseX,MouseY))Pressed=T.Key;
        assert(Pressed==Key&&State.Enabled(Pressed));
        State.Handle(Pressed);
        MouseX=MouseY=-1;
        Render(State);
    }
};
