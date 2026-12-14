#pragma once
#include "../ShoreReplay/Standalone.h"
#define UE_ARRAY_COUNT(A) std::size(A)
#include "../../Source/Lumenlife/LumeNames.h"
#include "../../Source/Lumenlife/BlueprintView.h"
#include "../BlueprintView/Canvas.h"

// Exercise the HUD include against the same software type metrics and
// hit size as the family study. Check every enabled key and visible mark.
struct FMealCanvas:BlueprintCanvas::FCanvas
{
    using FCanvas::FCanvas;
    using FKey=LumeMeals::EKey;
    using FPanel=LumeMeals::FPanel;
    struct EKeys {
        static constexpr auto AnyKey=FKey::None,Escape=FKey::Escape,Left=FKey::Left,Right=FKey::Right,
            A=FKey::A,M=FKey::M,C=FKey::C,D=FKey::D,F=FKey::F,L=FKey::L,R=FKey::R,Tab=FKey::Tab,SpaceBar=FKey::Space,
            One=FKey::One,Two=FKey::Two,Three=FKey::Three,Four=FKey::Four;
    };
    struct FTarget {Bounds Area;FKey Key;};
    std::vector<FTarget> Targets;
    std::vector<Bounds> Marks;
    int Shields=0,Frames=0;
    float PointerX=-1,PointerY=-1;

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
        return R.Contains(PointerX,PointerY);
    }
    void DrawLine(float X,float Y,float U,float V,Ink Colour,float Weight)
    {
        Bounds Area(std::min(X,U)-Weight*.5f,std::min(Y,V)-Weight*.5f,
            std::abs(U-X)+Weight,std::abs(V-Y)+Weight);
        Inside(Area);
        Marks.push_back(Area);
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
        struct FStage {FPanel* Meals;};
        const FStage Host{&State};
        const auto* A=&Host;
#define FLinearColor Gdiplus::Color
#include "../../Source/Lumenlife/MealView.inl"
#undef FLinearColor
    }
    void Render(FPanel& State)
    {
        Targets.clear();Labels.clear();Captions.clear();Marks.clear();Shields=0;
        Draw.Clear(Ink(12,39,52));
        Paint(State);++Frames;
        assert(Shields==1);
        for(const auto& Line:Marks)for(const auto& Label:Labels)assert(!Label.IntersectsWith(Line));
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
        PointerX=Found->Area.X+Found->Area.Width*.5f;
        PointerY=Found->Area.Y+Found->Area.Height*.5f;
        Render(State);
        FKey Pressed=FKey::None;
        for(const auto& T:Targets)if(T.Area.Contains(PointerX,PointerY))Pressed=T.Key;
        assert(Pressed==Key&&State.Enabled(Pressed));
        State.Handle(Pressed);
        PointerX=PointerY=-1;
        Render(State);
    }
    std::vector<unsigned char> Pixels()
    {
        Draw.Flush(Gdiplus::FlushIntentionSync);
        Gdiplus::Rect Area(0,0,int(W),int(H));
        Gdiplus::BitmapData Data{};
        assert(Image.LockBits(&Area,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&Data)==Gdiplus::Ok);
        std::vector<unsigned char> Output;
        for(unsigned I=0;I<Data.Height;++I){
            const auto* Row=static_cast<const unsigned char*>(Data.Scan0)+int(I)*Data.Stride;
            Output.insert(Output.end(),Row,Row+4*Data.Width);
        }
        assert(Image.UnlockBits(&Data)==Gdiplus::Ok);
        return Output;
    }
};
