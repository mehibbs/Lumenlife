#pragma once

#include "LifeExplorer.h"
#include "LifeStyle.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace LumeFamily
{
    using namespace LifeStyle;

    // One drawing at a fixed scale, using the same outline, pigment and
    // appendage measurements as the atlas. No live actor needs to exist.
    class SLifePortrait final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SLifePortrait) : _Size(56.f) {}
            SLATE_ARGUMENT(FLifeRow, Life)
            SLATE_ARGUMENT(float, Size)
        SLATE_END_ARGS()

        void Construct(const FArguments& Args)
        {
            SetVisibility(EVisibility::HitTestInvisible);
            Size=Args._Size;
            const FLifeRow& Life=Args._Life;
            if(Life.Pairs<=0)return;
            const uint8 Palette[]={130,186,241,25,111};
            const auto Hue=uint8(int32(Palette[FMath::Clamp(Life.Clan,0,4)])+FMath::RoundToInt(.708f*Life.Hue));
            Tissue=.73f*FLinearColor::MakeFromHSV8(Hue,153,255)+.27f*White;
            const int32 Lobes=Life.Pairs+2;
            const float Radius=Size*.365f*(.79f+.21f*Life.Gene[2]);
            const float W=Radius*(.78f+.21f*Life.Gene[0]),H=Radius*(.72f+.22f*Life.Wild[1]);
            auto Point=[&](float Angle,float Factor){
                const float Scale=Factor*(1.f+(.065f+.054f*Life.Gene[1])*FMath::Cos(Lobes*Angle));
                return FVector2f(Size*.5f+Scale*W*FMath::Cos(Angle),Size*.5f+Scale*H*FMath::Sin(Angle));
            };
            Thickness=.95f+1.2f*Life.Wild[1];
            Veil=Life.Wild[2];
            for(int32 I=0;I<=48;++I){
                const float Angle=I*UE_TWO_PI/48.f;
                Outline.Add(Point(Angle,1.f));
                Inner.Add(Point(Angle,.55f));
                Shell.Add(Point(Angle,.78f));
            }
            for(int32 I=0;I<Lobes;++I){
                const float A=I*UE_TWO_PI/Lobes;
                Detail.Add(TArray<FVector2f>{Point(A-.2f,.98f),Point(A,.66f),Point(A,.12f),Point(A,.66f),Point(A+.2f,.98f)});
                const float Fin=1.09f+Life.Wild[3]*.12f;
                Detail.Add(TArray<FVector2f>{Point(A-.08f,Fin),Point(A,.98f),Point(A+.08f,Fin)});
            }
            for(float Side:{1.f,-1.f})
                Detail.Add(TArray<FVector2f>{Point(Side*.26f,.68f),Point(Side*.12f,1.f+.25f*Life.Wild[0])});
        }
        FVector2D ComputeDesiredSize(float) const override {return FVector2D(Size,Size);}
        int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,
            FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const auto Paint=Geometry.ToPaintGeometry();
            auto Stroke=[&](const TArray<FVector2f>& Points,int32 Z,FLinearColor Ink,float Width){
                FSlateDrawElement::MakeLines(Draws,Layer+Z,Paint,Points,ESlateDrawEffect::None,Ink,true,Width);
            };
            if(Outline.IsEmpty()){
                Stroke({{Size*.25f,Size*.5f},{Size*.75f,Size*.5f}},0,Muted,2.f);
                return Layer;
            }
            FLinearColor Wash=Tissue;
            Wash.A=.36f-.18f*Veil;
            Stroke(Shell,0,Wash,Size*.16f);
            Stroke(Inner,1,Tissue*.7f,1.f);
            Stroke(Outline,1,Tissue,Thickness);
            for(const auto& Line:Detail)Stroke(Line,2,Tissue,1.1f);
            const float Radius=FMath::Max(2.f,Size*.061f);
            FSlateDrawElement::MakeBox(Draws,Layer+3,
                Geometry.ToPaintGeometry(FVector2f(Radius*2.f),FSlateLayoutTransform(FVector2f(Size*.5f-Radius))),
                FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Gold);
            return Layer+3;
        }
    private:
        float Size=56.f,Thickness=1.f,Veil=0.f;
        FLinearColor Tissue=FLinearColor::White;
        TArray<FVector2f> Outline,Inner,Shell;
        TArray<TArray<FVector2f>> Detail;
    };

    // A stem joins one real parent to its children. Slot centres are
    // proportional so the same drawing tracks horizontal reflow.
    class SLifeLinks final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SLifeLinks) : _Stem(.5f), _Count(1), _Lit(-1) {}
            SLATE_ARGUMENT(float, Stem)
            SLATE_ARGUMENT(int32, Count)
            SLATE_ARGUMENT(int32, Lit)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args)
        {
            SetVisibility(EVisibility::HitTestInvisible);
            Stem=Args._Stem;Count=Args._Count;Lit=Args._Lit;
        }
        FVector2D ComputeDesiredSize(float) const override {return FVector2D(1,29);}
        int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,
            FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const FVector2f Span=Geometry.GetLocalSize();
            const float X=Stem*Span.X,Y=Span.Y*.5f;
            for(int32 I=0;I<Count;++I){
                const float To=(I+.5f)*Span.X/Count;
                const bool Emphasis=Lit<0||Lit==I;
                TArray<FVector2f> Path={{X,0.f}};
                if(FMath::Abs(X-To)>1.f){Path.Add({X,Y});Path.Add({To,Y});}
                Path.Add({To,Span.Y});
                FSlateDrawElement::MakeLines(Draws,Layer+int32(Emphasis),Geometry.ToPaintGeometry(),MoveTemp(Path),
                    ESlateDrawEffect::None,Emphasis?Mint:Muted,true,Emphasis?1.8f:1.f);
            }
            return Layer+1;
        }
    private:
        float Stem=.5f;
        int32 Count=1,Lit=-1;
    };

    class STraitLine final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(STraitLine) : _Value(0), _Reference(-1) {}
            SLATE_ARGUMENT(int32,Value)
            SLATE_ARGUMENT(int32,Reference)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args){
            SetVisibility(EVisibility::HitTestInvisible);
            Value=Args._Value;Reference=Args._Reference;
        }
        FVector2D ComputeDesiredSize(float) const override {return FVector2D(30,20);}
        int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,
            FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const FVector2f Span=Geometry.GetLocalSize();
            const float Width=FMath::Max(1.f,Span.X-4.f);
            auto Rect=[&](int32 Z,float X,float W,float H,FLinearColor Ink){
                FSlateDrawElement::MakeBox(Draws,Layer+Z,Geometry.ToPaintGeometry(
                    FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,(Span.Y-H)*.5f))),
                    FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Ink);
            };
            Rect(0,2.f,Width,6.f,Edge);
            if(Value>0)Rect(1,2.f,.01f*Value*Width,6.f,Mint);
            if(Reference>=0)Rect(2,.5f+.01f*Reference*Width,3.f,18.f,Gold);
            return Layer+2;
        }
    private:
        int32 Value=0,Reference=-1;
    };

    class SContextLine final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SContextLine) {}
        SLATE_END_ARGS()
        void Construct(const FArguments&){SetVisibility(EVisibility::HitTestInvisible);}
        FVector2D ComputeDesiredSize(float) const override {return FVector2D(1,1);}
        int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,
            FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const FVector2f Span=Geometry.GetLocalSize();
            FSlateDrawElement::MakeDashedLines(Draws,Layer,Geometry.ToPaintGeometry(),
                TArray<FVector2f>{{2,2},{Span.X-2,2},{Span.X-2,Span.Y-2},{2,Span.Y-2},{2,2}},
                ESlateDrawEffect::None,Muted,1.f,6.f);
            return Layer;
        }
    };
}
