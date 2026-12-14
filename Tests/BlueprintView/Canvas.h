#pragma once
// Exercise the actual HUD include against a software canvas. The reserved
// camera area stays empty. This tests the layout, not the engine font or mesh.
#include <objidl.h>
using std::min;
using std::max;
#include <gdiplus.h>

namespace BlueprintCanvas
{
using LumeBlueprint::FPanel;
using LumeBlueprint::EKey;
using FKey=EKey;
struct EKeys
{
    static constexpr auto AnyKey=EKey::None,Escape=EKey::Escape,One=EKey::One,Two=EKey::Two,Three=EKey::Three;
    static constexpr auto Left=EKey::Left,Right=EKey::Right,SpaceBar=EKey::Space,Tab=EKey::Tab;
    static constexpr auto J=EKey::J,A=EKey::A,B=EKey::B,R=EKey::R,M=EKey::M,C=EKey::C,G=EKey::G,V=EKey::V,I=EKey::I;
};

struct FCanvas
{
    using Ink=Gdiplus::Color;
    using Bounds=Gdiplus::RectF;
    struct FHit {Bounds Area;EKey Key;};
    const float W,H,K;
    Gdiplus::Bitmap Image;
    Gdiplus::Graphics Draw;
    std::vector<FHit> Hits;
    std::vector<FString> Captions;
    std::vector<Bounds> Labels;
    float MinFit=1;
    const Ink ReedBand{255,91,76,64},GripGuide{255,79,102,113};
    const Ink Panel{252,2,13,24},Navy{241,2,8,18},Petrol{251,7,58,66},Mint{147,249,230},
              Gold{255,207,145},White{241,248,255},Gray{184,206,220};

    FCanvas(int Width,int Height):W(float(Width)),H(float(Height)),K(std::min(W/1440.f,H/810.f)),
        Image(Width,Height,PixelFormat32bppARGB),Draw(&Image)
    {
        Draw.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Draw.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    }
    static Ink Alpha(Ink C,float A){return Ink(BYTE(A*255),C.GetR(),C.GetG(),C.GetB());}
    void Inside(Bounds R) const
    {
        assert(R.X>=-.1f&&R.Y>=-.1f&&R.Width>=0&&R.Height>=0&&R.GetRight()<=W+.1f&&R.GetBottom()<=H+.1f);
    }
    void Box(float X,float Y,float Width,float Height,Ink Colour)
    {
        const Bounds R(X,Y,Width*K,Height*K);
        Inside(R);Gdiplus::SolidBrush Brush(Colour);Draw.FillRectangle(&Brush,R);
    }
    void DrawLine(float X,float Y,float U,float V,Ink Colour,float Weight)
    {
        Inside({X,Y,0,0});Inside({U,V,0,0});assert(Weight>=1);
        Gdiplus::Pen Pen(Colour,Weight);
        Draw.DrawLine(&Pen,X,Y,U,V);
    }
    bool Target(float X,float Y,float Width,float Height,EKey Key)
    {
        const Bounds R(X,Y,Width*K,Height*K);
        Inside(R);
        if(Key==EKey::None)return false;
        assert(R.Width>=38&&R.Height>=38);
        for(const auto& Other:Hits)assert(!R.IntersectsWith(Other.Area));
        Hits.push_back({R,Key});
        return false;
    }
    static std::wstring Wide(const FString& S)
    {
        const int N=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,*S,S.Len(),nullptr,0);
        std::wstring Output(N,0);
        assert(N>0&&MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,*S,S.Len(),Output.data(),N)==N);
        return Output;
    }
    float TextWidth(const FString& S,float Px)
    {
        Gdiplus::Font Font(L"Segoe UI",Px*K*.86f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Bounds B;
        Draw.MeasureString(Wide(S).c_str(),-1,&Font,Gdiplus::PointF{},Gdiplus::StringFormat::GenericTypographic(),&B);
        return B.Width/K;
    }
    void Fit(const FString& S,float X,float Y,float Px,float Limit,Ink Colour,float Align)
    {
        const float Length=TextWidth(S,Px);
        assert(Length>0);
        const float Ratio=std::min(1.f,Limit/Length);
        MinFit=std::min(MinFit,Ratio);
        const float Height=Px*Ratio*K,Span=Length*Ratio*K;
        const Bounds R(X-Align*Span,Y,Span,Height);
        Inside(R);
        for(const auto& Other:Labels)assert(!R.IntersectsWith(Other));
        Gdiplus::Font Font(L"Segoe UI",Height*.86f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        Gdiplus::SolidBrush Brush(Colour);
        Draw.DrawString(Wide(S).c_str(),-1,&Font,Gdiplus::PointF(R.X,R.Y),
            Gdiplus::StringFormat::GenericTypographic(),&Brush);
        Captions.push_back(S);Labels.push_back(R);
    }
    void Render(FPanel& State)
    {
        Hits.clear();Captions.clear();Labels.clear();Draw.Clear(Ink(12,39,52));
        struct FStage {FPanel* Blueprint;};
        const FStage Host{&State};
        const auto* A=&Host;
#define FLinearColor Gdiplus::Color
#include "../../Source/Lumenlife/BlueprintView.inl"
#undef FLinearColor
    }
    bool Has(const char* Text) const
    {
        for(const auto& S:Captions)if(S.find(Text)!=FString::npos)return true;
        return false;
    }
    void Click(FPanel& P,EKey Key) const
    {
        for(const auto& Button:Hits)if(Button.Key==Key){
            const auto& R=Button.Area;
            const float X=R.X+R.Width*.5f,Y=R.Y+R.Height*.5f;
            for(const auto& Hit:Hits)if(Hit.Area.Contains(X,Y)){
                assert(Hit.Key==Key&&P.Enabled(Key));
                P.Handle(Hit.Key);return;
            }
        }
        assert(false);
    }
    void Save(const wchar_t* Name)
    {
        constexpr CLSID Png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        assert(Image.Save(Name,&Png)==Gdiplus::Ok);
    }
};
}
