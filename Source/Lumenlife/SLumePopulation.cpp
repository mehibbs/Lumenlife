#include "SLumePopulation.h"
#if UE_BUILD_SHIPPING
// Slate captures __FILE__ in each widget. Keep only the source name.
#line 5 "SLumePopulation.cpp"
#endif
#include "LifeExplorer.h"
#include "LifeStyle.h"
#include "PopulationSeries.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace LumePopulation
{
    using namespace LifeStyle;
    using FModel=TSharedRef<FLifeExplorer>;
    using FData=TSharedRef<FSeries>;
    using FControl=TSharedRef<SWidget>;

    static FControl Block(FLinearColor Colour,float Height)
    {
        return SNew(SBox).HeightOverride(Height)
            [SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Colour)];
    }

    static FControl Action(FControl Contents,FName Tag,TFunction<void()> Do,bool Chosen=false,float Inset=7.f)
    {
        return SNew(SButton).Tag(Tag).ButtonStyle(&ExplorerButtonStyle(Chosen)).ContentPadding(FMargin(Inset,4))
            .HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            .OnClicked_Lambda([Do=MoveTemp(Do)](){Do();return FReply::Handled();})[Contents];
    }

    static int CursorTick(const FModel& Model)
    {
        const auto& State=Model->State;
        return State.ChartCursor>=0?FMath::Min(State.Tick,State.ChartCursor):State.Tick;
    }

    static void ProposeTime(const FModel& Model,int Tick)
    {
        Model->State.ChartCursor=Tick;
        Model->At(Tick);
    }

    // Pixel reduction affects only painting. Cursor and table values come
    // from the full change log, including ticks with zero net change.
    class SPopulationPlot : public SLeafWidget
    {
        TSharedPtr<FSeries> Series;
        TSharedPtr<FLifeExplorer> Model;
        mutable std::vector<int> Visible;
        mutable int PaintedWidth=0;
        static constexpr float Margin=48.f;

        int Point(const FGeometry& G,const FPointerEvent& E) const
        {
            const double X=G.AbsoluteToLocal(E.GetScreenSpacePosition()).X;
            const double Span=FMath::Max(1.,double(G.GetLocalSize().X)-2*Margin);
            return FMath::RoundToInt(FMath::Clamp((X-Margin)/Span,0.,1.)*Series->Through);
        }
        void PointTo(int Value)
        {
            if(Model->State.ChartCursor!=Value)
            {
                Model->State.ChartCursor=Value;
                Invalidate(EInvalidateWidgetReason::Paint);
            }
        }
    public:
        SLATE_BEGIN_ARGS(SPopulationPlot){}
        SLATE_END_ARGS()
        void Construct(const FArguments&,FModel InModel,FData InData)
        {
            Series=InData;
            Model=InModel;
            SetCursor(EMouseCursor::Crosshairs);
        }
        virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(600,190);}
        virtual bool SupportsKeyboardFocus() const override {return true;}
        virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
        {
            if(!E.GetCursorDelta().IsNearlyZero())PointTo(Point(G,E));
            return FReply::Handled();
        }
        virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
        {
            if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
            PointTo(Point(G,E));
            ProposeTime(Model.ToSharedRef(),Model->State.ChartCursor);
            return FReply::Handled().SetUserFocus(AsShared(),EFocusCause::Mouse);
        }
        virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
        {
            const FKey Key=E.GetKey();
            const int T=CursorTick(Model.ToSharedRef());
            const int I=Series->IndexAt(T);
            if(Key==EKeys::Left)
                PointTo(Series->Changes[FMath::Max(0,I-int32(Series->Changes[I].Tick==T))].Tick);
            else if(Key==EKeys::Right)
                PointTo(I+1<int(Series->Changes.size())?Series->Changes[I+1].Tick:Series->Through);
            else if(Key==EKeys::Up)PointTo(FMath::Min(T+1,Series->Through));
            else if(Key==EKeys::Down)PointTo(FMath::Max(T-1,0));
            else if(Key==EKeys::Home)PointTo(0);
            else if(Key==EKeys::End)PointTo(Series->Through);
            else if(Key==EKeys::Enter||Key==EKeys::SpaceBar)ProposeTime(Model.ToSharedRef(),T);
            else return FReply::Unhandled();
            return FReply::Handled();
        }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
            int32 Layer,const FWidgetStyle&,bool) const override
        {
            const float Width=float(G.GetLocalSize().X),Height=float(G.GetLocalSize().Y);
            const float Right=Width-Margin,Top=14,Base=Height-33;
            if(Right<=Margin||Base<=Top)return Layer;
            const int End=Series->Through;
            const int Step=Series->PopulationStep();
            const int Levels=FMath::Max(1,(Series->Peak+Step-1)/Step);
            const auto X=[&](int Tick){return Margin+float(double(Tick)/FMath::Max(End,1))*(Right-Margin);};
            const auto Y=[&](int Count){return Base-(Base-Top)*Count/(Step*Levels);};
            const auto FontInfo=Font(13);
            const auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const auto* Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
            const auto Rect=[&](float U,float V,float W,float H,FLinearColor Ink,int Z=0)
            {
                if(W<=0 || H<=0)return;
                FSlateDrawElement::MakeBox(Out,Layer+Z,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(U,V))),
                    Brush,ESlateDrawEffect::None,Ink);
            };
            const auto Caption=[&](FString Value,float U,float V,float Align)
            {
                const float W=float(Metrics->Measure(Value,FontInfo).X);
                const auto Slice=G.ToPaintGeometry(FVector2f(W+2,26),FSlateLayoutTransform(
                    FVector2f(FMath::Clamp(U-Align*W,0.f,Width-W),V)));
                FSlateDrawElement::MakeText(Out,Layer+1,Slice,Value,FontInfo,ESlateDrawEffect::None,Muted);
            };

            for(int I=0;I<=Levels;++I)
            {
                const float V=Y(I*Step);
                Rect(Margin,V,Right-Margin,1,Edge);
                Caption(FString::FromInt(I*Step),Margin-9,V-11,1);
            }
            const int Interval=Series->TimeStep(int((Right-Margin)/124));
            Caption(FLifeExplorer::Time(0),Margin,Base+5,.5f);
            for(int64 T=Interval;T<End;T+=Interval)
            {
                if(Right-X(int(T))<112.f)break;
                Caption(FLifeExplorer::Time(int(T)),X(int(T)),Base+5,.5f);
            }
            if(End>=16)Caption(FLifeExplorer::Time(End),Right,Base+5,.5f);

            const int Columns=FMath::Max(1,int(Right-Margin));
            if(Columns!=PaintedWidth)
            {
                Visible=Series->Columns(Columns);
                PaintedWidth=Columns;
            }
            TArray<FVector2f> Sea,Line;
            float LastX=Margin;
            int Previous=0,LastFamily=0;
            const FLinearColor Wash(.05f,.32f,.34f,.26f);
            for(int Index:Visible)
            {
                const auto& C=Series->Changes[Index];
                const float U=X(C.Tick);
                if(U>LastX && Previous>0)Rect(LastX,Y(Previous),U-LastX,Base-Y(Previous),Wash,1);
                if(C.Tick>0 && (C.Founders||!C.Alive))
                    Rect(U-1,Top,2,Base-Top,C.Founders?Gold:Muted,1);
                if(!Index||C.Alive!=Previous)
                {
                    if(Index)Sea.Emplace(U,Y(Previous));
                    Sea.Emplace(U,Y(C.Alive));
                }
                if(!Index||C.InLine!=LastFamily)
                {
                    if(Index)Line.Emplace(U,Y(LastFamily));
                    Line.Emplace(U,Y(C.InLine));
                }
                LastX=U;
                Previous=C.Alive;
                LastFamily=C.InLine;
            }
            // A change at the exact right edge may affect only one trace,
            // or neither when entries and exits cancel. Extend each separately.
            Rect(LastX,Y(Previous),X(End)-LastX,Base-Y(Previous),Wash,1);
            if(Sea.Last().X<X(End))Sea.Emplace(X(End),Y(Previous));
            if(Line.Last().X<X(End))Line.Emplace(X(End),Y(LastFamily));
            if(Sea.Num()>1)FSlateDrawElement::MakeLines(Out,Layer+2,G.ToPaintGeometry(),
                MoveTemp(Sea),ESlateDrawEffect::None,Mint,true,2.4f);
            if(Line.Num()>1)FSlateDrawElement::MakeDashedLines(Out,Layer+3,G.ToPaintGeometry(),
                MoveTemp(Line),ESlateDrawEffect::None,Gold,2.2f,7.f);

            const int T=CursorTick(Model.ToSharedRef());
            const auto& At=Series->At(T);
            Rect(X(T)-.5f,Top,1,Base-Top,Muted,4);
            Rect(X(T)-5,Y(At.Alive)-5,10,10,Mint,5);
            Rect(X(T)-7,Y(At.InLine)-2,14,4,Gold,6);
            if(HasKeyboardFocus())
            {
                Rect(0,0,Width,2,Mint,7);Rect(0,Height-2,Width,2,Mint,7);
                Rect(0,0,2,Height,Mint,7);Rect(Width-2,0,2,Height,Mint,7);
            }
            return Layer+7;
        }
    };

    static FControl Summary(FModel Model,FData Data)
    {
        auto Row=SNew(SHorizontalBox);
        const auto Count=[&](const FString& Title,int Value,const FString& Detail,FName Tag,FLifeFilter Filter)
        {
            Row->AddSlot().FillWidth(1.f).Padding(3,0)
            [
                Action(SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight().Padding(7,2,7,1)[Text(Title,13,Muted)]
                    +SVerticalBox::Slot().AutoHeight().Padding(7,0)[Text(FString::FromInt(Value),22,Mint,true)]
                    +SVerticalBox::Slot().AutoHeight().Padding(7,1,7,2)[Text(Detail,13,White)],
                    Tag,[Model,Filter](){Model->Results(Filter);})
            ];
        };
        FLifeFilter Alive,Dead,Born,Founders,Highest;
        Alive.Status=1;Dead.Status=2;Born.MinGen=2;Founders.MaxGen=1;
        Highest.MinGen=Highest.MaxGen=Data->Highest;
        Count(TEXT("Alive"),Data->Alive,FString::Printf(TEXT("Peak %d at %s"),Data->Peak,*FLifeExplorer::Time(Data->PeakTick)),TEXT("LifeAlive"),Alive);
        Count(TEXT("Births"),Data->Births,TEXT("Excludes founders"),TEXT("LifeBirths"),Born);
        Count(TEXT("Deaths"),Data->Deaths,FString::Printf(TEXT("%d lives recorded"),Data->Alive+Data->Deaths),TEXT("LifeDeaths"),Dead);
        const auto First=Row;
        if(Model->Zoom)Row=SNew(SHorizontalBox);
        Count(TEXT("Founders"),int(Data->Lines.size()),FString::Printf(TEXT("%d lines still living"),Data->LivingLines),TEXT("LifeFounders"),Founders);
        Count(TEXT("Highest generation"),Data->Highest,Data->Alive?FString::Printf(TEXT("Living high   %d"),Data->HighestAlive):TEXT("No living Lumes"),TEXT("LifeHighest"),Highest);
        if(Model->Zoom)
        {
            Count(TEXT("All Lumes"),Data->Alive+Data->Deaths,TEXT("Every era through now"),TEXT("LifeAll"),{});
            return SNew(SVerticalBox)
                +SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Bottom).Padding(0,4)[First]
                +SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Top).Padding(0,4)[Row];
        }
        return Row;
    }

    static FControl ChangeCells(const TArray<FString>& Cells,bool Header,bool Compact)
    {
        auto Strip=SNew(SHorizontalBox);
        for(int32 I=0;I<Cells.Num();++I)
            Strip->AddSlot().FillWidth(Compact?(I<2?1.5f:1.f):(I==2?1.6f:1.f)).HAlign(HAlign_Center)
            [Text(Cells[I],13,Header?Muted:I==2?Mint:I==3?Gold:White,Header)];
        return Strip;
    }

    static FControl ChangesTable(FModel Model,FData Data)
    {
        constexpr int PageSize=4;
        const int Count=int(Data->Changes.size());
        const int Pages=(Count+PageSize-1)/PageSize;
        const bool Compact=Model->Zoom>0;
        auto& Page=Model->State.ChartPage;
        Page=FMath::Clamp(Page,0,Pages-1);
        auto Results=SNew(SVerticalBox);
        Results->AddSlot().AutoHeight().Padding(7,1)
        [ChangeCells({TEXT("Tick"),TEXT("Time"),Compact?TEXT("Alive"):TEXT("Total alive"),
          Compact?TEXT("Line"):TEXT("Line alive"),Compact?TEXT("Founders"):TEXT("Founders in"),TEXT("Born"),TEXT("Died")},true,Compact)];
        for(int I=Count-1-Page*PageSize;I>=0 && I>=Count-(Page+1)*PageSize;--I)
        {
            const auto& C=Data->Changes[I];
            const auto Cells=ChangeCells({FString::FromInt(C.Tick),FLifeExplorer::Time(C.Tick),FString::FromInt(C.Alive),
                FString::FromInt(C.InLine),FString::FromInt(C.Founders),FString::FromInt(C.Births),FString::FromInt(C.Deaths)},false,Compact);
            Results->AddSlot().AutoHeight().Padding(0,1)[Action(Cells,FName(*FString::Printf(TEXT("LifeChange%d"),C.Tick)),
                [Model,Tick=C.Tick](){ProposeTime(Model,Tick);},C.Tick==CursorTick(Model))];
        }
        const auto Flip=[Model,Pages](int By)
        {
            auto& At=Model->State.ChartPage;
            At=(At+By+Pages)%Pages;
            Model->Refresh();
        };
        Results->AddSlot().FillHeight(1.f)[SNew(SSpacer)];
        Results->AddSlot().AutoHeight()
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
            [Text(Compact?TEXT("Select a change to view that tick."):TEXT("Select a change to view the world through that tick."),13,Muted)]
            +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Newer"),[Flip](){Flip(-1);},false,13)]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16,0)
                [Text(FString::Printf(TEXT("%d / %d"),Page+1,Pages),13)]
            +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Earlier"),[Flip](){Flip(1);},false,13)]
        ];
        return Results;
    }

    static FControl History(FModel Model,FData Data)
    {
        const bool Table=Model->State.bTable;
        const auto Toggle=ExplorerButton(Table?TEXT("Show graph"):TEXT("Exact changes"),[Model,Data]()
        {
            auto& Page=Model->State;
            Page.bTable=!Page.bTable;
            if(Page.bTable)Page.ChartPage=(int(Data->Changes.size())-1-Data->IndexAt(CursorTick(Model)))/4;
            Model->Refresh();
        },Table,13,TEXT("LifeTable"));

        FControl Display=Toggle;
        if(Table)
        {
            Display=ChangesTable(Model,Data);
            Model->PreferredFocus=Toggle;
        }
        else
        {
            const auto Plot=SNew(SPopulationPlot,Model,Data).Tag(TEXT("LifePlot"));
            Model->PreferredFocus=Plot;
            Display=Plot;
        }

        const bool Compact=Model->Zoom>0;
        auto Top=SNew(SHorizontalBox);
        auto Actions=SNew(SHorizontalBox);
        if(Compact)
        {
            Top->AddSlot().AutoWidth().VAlign(VAlign_Center)
            [
                SNew(STextBlock).Font(Font(14,true)).ColorAndOpacity(Mint)
                .Text_Lambda([Model,Data](){
                    return FText::FromString(FString::Printf(TEXT("World   %d alive"),Data->At(CursorTick(Model)).Alive));
                })
            ];
            Top->AddSlot().FillWidth(1).Padding(20,0).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Gold)
                .Text_Lambda([Model,Data,Name=Model->Label(Data->Root)](){
                    return FText::FromString(FString::Printf(TEXT("– –   %s’s line   %d"),*Name,Data->At(CursorTick(Model)).InLine));
                })
            ];
            Actions->AddSlot().FillWidth(1).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Font(Font(13)).ColorAndOpacity(White)
                .Text_Lambda([Model](){
                    const int T=CursorTick(Model);
                    return FText::FromString(FString::Printf(TEXT("%s   /   Tick %d"),*FLifeExplorer::Time(T),T));
                })
            ];
        }
        else
        {
            Top->AddSlot().AutoWidth().VAlign(VAlign_Center)[Text(TEXT("Living population"),18,White,true)];
            Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(22,0,12,0)[Text(TEXT("Whole world"),14,Mint,true)];
            Top->AddSlot().AutoWidth().VAlign(VAlign_Center)
             [Text(FString::Printf(TEXT("  – –   %s’s line"),*Model->Label(Data->Root)),14,Gold)];
            Top->AddSlot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(8,0,18,0)
             [
                SNew(STextBlock).Font(Font(14)).ColorAndOpacity(White)
                .Text_Lambda([Model,Data](){
                    const int T=CursorTick(Model);
                    const auto& C=Data->At(T);
                    return FText::FromString(FString::Printf(TEXT("%s    /    Tick %d    /    %d alive    /    %d in line"),
                        *FLifeExplorer::Time(T),T,C.Alive,C.InLine));
                })
             ];
            Actions->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
            [Text(Table?TEXT("Counts include all eras. Events at the same tick share a row."):
                TEXT("Click to inspect    /    Left and right step between changes    /    Enter selects"),13,Muted)];
        }
        Top->AddSlot().AutoWidth()[Toggle];
        if(Data->FirstEmpty>=0)
            Actions->AddSlot().AutoWidth().Padding(4,0)[ExplorerButton(TEXT("First extinction"),[Model,Data](){ProposeTime(Model,Data->FirstEmpty);},false,13)];
        Actions->AddSlot().AutoWidth().Padding(4,0)[ExplorerButton(TEXT("View peak"),[Model,Data](){ProposeTime(Model,Data->PeakTick);},false,13,TEXT("LifePeak"))];
        if(Data->Alive)
            Actions->AddSlot().AutoWidth().Padding(4,0)[ExplorerButton(FString::Printf(TEXT("See %d alive"),Data->Alive),[Model](){
                FLifeFilter Filter;Filter.Status=1;Model->Results(Filter);
            },false,13,TEXT("LifeSeeAlive"))];
        else if(Data->LastLost)
            Actions->AddSlot().AutoWidth().Padding(4,0)[ExplorerButton(Compact?FString(TEXT("Last alive")):TEXT("Last alive   ")+Model->Label(Data->LastLost),
                [Model,Data](){Model->Select(Data->LastLost);},false,13,TEXT("LifeLast"))];

        return Box(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()[Top]
            +SVerticalBox::Slot().FillHeight(1.f).Padding(0,4)[Display]
            +SVerticalBox::Slot().AutoHeight()[Actions],Panel,Compact?FMargin(9,3):FMargin(15,8));
    }

    static FControl Histogram(FModel Model,FData Data)
    {
        const int Trait=FMath::Clamp(Model->State.Trait,0,4);
        const auto& Bins=Data->Bins[Trait];
        const int MaxBin=*std::max_element(Bins.begin(),Bins.end());
        auto Choices=SNew(SHorizontalBox);
        for(int I=0;I<5;++I)
        {
            Choices->AddSlot().FillWidth(1.f).Padding(2,0)
                [ExplorerButton(Model->TraitName(I),[Model,I](){Model->State.Trait=I;Model->Refresh();},
                    I==Trait,13,FName(*FString::Printf(TEXT("LifeTrait%d"),I)))];
        }
        auto Bars=SNew(SHorizontalBox);
        for(int I=0;I<10;++I)
        {
            const int Lo=FSeries::Low(I),Hi=FSeries::High(I);
            const float Height=MaxBin?(Model->Zoom==1?160.f:80.f)*Bins[I]/MaxBin:0;
            const auto Column=SNew(SVerticalBox)
                +SVerticalBox::Slot().FillHeight(1.f)[SNew(SSpacer)]
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(FString::FromInt(Bins[I]),13,White,true)]
                +SVerticalBox::Slot().AutoHeight().Padding(1,3)[Block(Mint,Height)]
                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(FString::Printf(TEXT("%d–%d"),Lo,Hi),13,Muted)];
            Bars->AddSlot().FillWidth(1.f).Padding(1,0)
            [
                Action(Column,FName(*FString::Printf(TEXT("LifeBin%d"),I)),[Model,Trait,Lo,Hi](){
                    FLifeFilter Filter;
                    Filter.Status=1;Filter.Min[Trait]=Lo;Filter.Max[Trait]=Hi;
                    Model->Results(Filter);
                },false,2.f)
            ];
        }
        return Box(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(2,0)[Text(FString::Printf(TEXT("Inherited traits   /   %d alive"),Data->Alive),17,White,true)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,7)[Choices]
            +SVerticalBox::Slot().FillHeight(1.f)[Bars]
            +SVerticalBox::Slot().AutoHeight().Padding(2,6,0,0)[Text(Data->Alive?
                FString::Printf(TEXT("%s (%%)    /    Select a bar to find the matching Lumes."),Model->TraitName(Trait)):
                TEXT("No Lumes are alive at this time."),13,Muted)],Panel,FMargin(13,10));
    }

    static void FillLines(TSharedRef<SVerticalBox> List,FModel Model,FData Data)
    {
        List->ClearChildren();
        auto& State=Model->State;
        const FString Query=State.FounderSearch.TrimStartAndEnd();
        const FString IdString=Query.StartsWith(TEXT("#"))?Query.Mid(1):Query;
        const bool ById=!IdString.IsEmpty()&&IdString.IsNumeric();
        const int32 Number=ById?FCString::Atoi(*IdString):0;
        constexpr int PerPage=4;
        TArray<FLine> Lines;
        for(const auto& Item:Data->Lines)
        {
            if(Query.IsEmpty()||(ById?Item.Id==Number:Model->Name(Item.Id).Contains(Query)))Lines.Add(Item);
        }
        Lines.Sort([ByEra=State.bEraSort](const FLine& A,const FLine& B){
            if(ByEra && A.Era!=B.Era)return A.Era<B.Era;
            if(!ByEra && A.Alive!=B.Alive)return A.Alive>B.Alive;
            return A.Id<B.Id;
        });
        if(!Lines.Num())
        {
            List->AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [Text(TEXT("No matching founder. Clear the search to see all lines."),13,Muted)];
            return;
        }
        const int Pages=(Lines.Num()+PerPage-1)/PerPage;
        State.LinePage=FMath::Clamp(State.LinePage,0,Pages-1);
        const int Start=State.LinePage*PerPage;
        for(int I=Start;I<FMath::Min(Start+PerPage,Lines.Num());++I)
        {
            const auto& L=Lines[I];
            const bool Selected=L.Id==Data->Root;
            const float Fraction=Data->Alive?float(L.Alive)/Data->Alive:0;
            const auto Contents=SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth()
                [SNew(SBox).WidthOverride(220)[Text(Model->Label(L.Id),13,Selected?Gold:White,Selected)]]
                +SHorizontalBox::Slot().AutoWidth()
                [SNew(SBox).WidthOverride(102)[Text(FString::Printf(TEXT("Era %d"),L.Era),13,Muted)]]
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(Fraction)[Block(Gold,6)]
                    +SHorizontalBox::Slot().FillWidth(1.f-Fraction)[Block(Navy,6)]
                ]
                +SHorizontalBox::Slot().AutoWidth()
                [SNew(SBox).WidthOverride(98).HAlign(HAlign_Right)[Text(FString::Printf(TEXT("%d alive"),L.Alive),13,White)]];
            List->AddSlot().AutoHeight().Padding(0,1)
            [
                Action(Contents,FName(*FString::Printf(TEXT("LifeLine%d"),L.Id)),[Model,Id=L.Id](){
                    Model->State.Line=Id;
                    Model->State.GraphPane=0;
                    Model->Refresh();
                },Selected)
            ];
        }
        TWeakPtr<SVerticalBox> Target=List;
        const auto Flip=[Model,Data,Target,Pages](int Delta){
            auto& Page=Model->State.LinePage;
            Page=(Page+Delta+Pages)%Pages;
            if(auto Pinned=Target.Pin())FillLines(Pinned.ToSharedRef(),Model,Data);
        };
        List->AddSlot().FillHeight(1.f)[SNew(SSpacer)];
        List->AddSlot().AutoHeight().Padding(0,3,0,0)
        [
            SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
            [Text(Data->Alive?FString::Printf(TEXT("Share of %d living   /   Select a line to plot."),Data->Alive):TEXT("No living lines. Select a founder to plot."),13,Muted)]
            +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Prev"),[Flip](){Flip(-1);},false,13)]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0)
            [Text(FString::Printf(TEXT("%d / %d"),State.LinePage+1,Pages),13)]
            +SHorizontalBox::Slot().AutoWidth()[ExplorerButton(TEXT("Next"),[Flip](){Flip(1);},false,13)]
        ];
    }

    static FControl Ranking(FModel Model,FData Data)
    {
        auto Lines=SNew(SVerticalBox);
        const auto Search=SNew(SEditableTextBox).Tag(TEXT("LifeLineSearch"))
            .Font(Font(13)).Padding(FMargin(8,5))
            .Text(FText::FromString(Model->State.FounderSearch))
            .ForegroundColor(White).FocusedForegroundColor(White)
            .SelectAllTextWhenFocused(true).MaximumLength(48).AllowContextMenu(false)
            .OnTextChanged_Lambda([Model,Data,Lines](const FText& Value){
                Model->State.FounderSearch=Value.ToString();
                Model->State.LinePage=0;
                FillLines(Lines,Model,Data);
            });
        Model->SearchBox=Search;
        Model->HandleKey=[Weak=TWeakPtr<SEditableTextBox>(Search)](FKey K)
        {
            if(K!=EKeys::Escape)return false;
            const auto Field=Weak.Pin();
            if(!Field||!Field->HasAnyUserFocusOrFocusedDescendants()||Field->GetText().IsEmpty())return false;
            Field->SetText(FText::GetEmpty());
            return true;
        };
        FillLines(Lines,Model,Data);
        return Box(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
                    [Text(TEXT("Founder lines"),17,White,true)]
                +SHorizontalBox::Slot().AutoWidth()
                    [ExplorerButton(TEXT("See ")+Model->Label(Data->Root)+TEXT("’s line"),[Model,Data](){
                        FLifeFilter Filter;Filter.Root=Data->Root;Model->Results(Filter);
                    },false,13,TEXT("LifeFounder"))]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)
            [
                SNew(SHorizontalBox)
                +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)
                    [Text(TEXT("Name or #ID    /"),13,Muted)]
                +SHorizontalBox::Slot().FillWidth(1)[Search]
                +SHorizontalBox::Slot().AutoWidth().Padding(5,0)
                    [ExplorerButton(TEXT("Clear"),[Search](){Search->SetText(FText::GetEmpty());},false,13)]
                +SHorizontalBox::Slot().AutoWidth()
                    [ExplorerButton(Model->State.bEraSort?TEXT("Sort by size"):TEXT("Sort by era"),[Model](){
                        Model->State.bEraSort=!Model->State.bEraSort;Model->State.LinePage=0;Model->Refresh();
                    },false,13,TEXT("LifeLineSort"))]
            ]
            +SVerticalBox::Slot().FillHeight(1)[Lines],Panel,FMargin(13,8));
    }

    // At 150% and 200% the same controls get one section at a time. Each
    // section fits the viewport, including keyboard navigation and paging.
    static FControl Enlarged(FModel Model,FData Data)
    {
        const int Pane=FMath::Clamp(Model->State.GraphPane,0,3);
        const TCHAR* Names[]={TEXT("Population graph"),TEXT("Traits"),TEXT("Founder lines"),TEXT("Totals")};
        auto Tabs=SNew(SHorizontalBox);
        for(int I=0;I<4;++I)
        {
            const auto Tab=ExplorerButton(Names[I],[Model,I](){
                if(Model->State.GraphPane==I)return;
                Model->State.GraphPane=I;
                Model->Refresh();
            },Pane==I,13,FName(*FString::Printf(TEXT("LifeGraphPane%d"),I)));
            Tabs->AddSlot().FillWidth(1).Padding(2,0)[Tab];
            if(Pane==I)Model->PreferredFocus=Tab;
        }
        const FControl Content=Pane==0?History(Model,Data):Pane==1?Histogram(Model,Data):
                               Pane==2?Ranking(Model,Data):Summary(Model,Data);
        return Box(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,4)[Tabs]
            +SVerticalBox::Slot().FillHeight(1)[Content],Navy,FMargin(2));
    }

    static FControl Population(FModel Model)
    {
        if(Model->Rows.IsEmpty())
            return Box(Text(TEXT("No life records available at this time."),18,Muted));
        const auto* Subject=Model->Find(Model->State.Selected);
        int Root=Model->State.Line;
        if(!Model->Find(Root))Root=Subject?Subject->Root:0;
        auto Data=MakeShared<FSeries>();
        Data->Build(Model->Rows,Model->State.Tick,Root,[&](const FLifeRow& Row,int I){return Model->Percent(Row,I);});
        if(Data->Lines.empty())
            return Box(Text(TEXT("Founder records unavailable. Population counts are incomplete."),18,Gold));
        Model->State.Line=Data->Root;
        if(Model->Zoom>0)return Enlarged(Model,Data);
        const auto Dashboard=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,2)[Summary(Model,Data)]
            +SVerticalBox::Slot().FillHeight(1).Padding(3,4)[History(Model,Data)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,4)
            [
                SNew(SBox).HeightOverride(271)
                [
                    SNew(SHorizontalBox)
                    +SHorizontalBox::Slot().FillWidth(1.12f).Padding(3,0)[Histogram(Model,Data)]
                    +SHorizontalBox::Slot().FillWidth(1.f).Padding(3,0)[Ranking(Model,Data)]
                ]
            ];
        return Box(Dashboard,Navy,FMargin(3,0));
    }
}

TSharedRef<SWidget> BuildLumePopulation(TSharedRef<FLifeExplorer> Model)
{
    return LumePopulation::Population(Model);
}
