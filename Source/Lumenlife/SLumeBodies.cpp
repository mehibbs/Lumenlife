#include "SLumeBodies.h"
#if UE_BUILD_SHIPPING
#line 4 "SLumeBodies.cpp"
#endif
#include "FamilyPosture.h"
#include "LifeExplorer.h"
#include "SLumeFamilyArt.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace LumeBodies
{
using namespace LifeStyle;

class SBodyDiagram final : public SLeafWidget
{
    struct FPath {TArray<FVector2f> Points;FLinearColor Colour;float Thickness;};
    TArray<FPath> Paths;
    float Width=286;
    auto Stroke()
    {
        return [this](EStroke Ink,const auto& Points){
            auto& Path=Paths.AddDefaulted_GetRef();
            Path.Colour=Ink==EStroke::Grip||Ink==EStroke::Actual?Gold:Ink==EStroke::Foot||Ink==EStroke::Display?
                Mint:Ink==EStroke::Paddle?FLinearColor(.45f,.72f,1.f):
                Ink==EStroke::Radius||Ink==EStroke::Birth?Muted:White;
            Path.Thickness=Ink==EStroke::Grip||Ink==EStroke::Tilt||Ink==EStroke::Display?3.f:Ink==EStroke::Radius?1.1f:2.f;
            Path.Points.Reserve(int32(Points.size()));
            for(const auto& P:Points)Path.Points.Emplace(P.X,P.Y);
        };
    }
public:
    SLATE_BEGIN_ARGS(SBodyDiagram) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,const FPosture& Pose,float Extent)
    {
        SetVisibility(EVisibility::HitTestInvisible);
        LumeBodies::Draw(Pose,Extent,Stroke());
    }
    void Construct(const FArguments&,const FLine& Line,int Index,bool Matched)
    {
        SetVisibility(EVisibility::HitTestInvisible);
        Width=152;
        DrawGrowth(Line,Index,Matched,Stroke());
    }
    FVector2D ComputeDesiredSize(float) const override {return FVector2D(Width,160);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,
        FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle&,bool) const override
    {
        for(const auto& Path:Paths)FSlateDrawElement::MakeLines(Draws,Layer,Geometry.ToPaintGeometry(),
            Path.Points,ESlateDrawEffect::None,Path.Colour,true,Path.Thickness);
        return Layer;
    }
};

class SBodySheet final : public SCompoundWidget
{
    TSharedPtr<FLifeExplorer> Model;
    TSharedPtr<SScrollBox> Scroll;
    bool Compact=false;

    TSharedRef<SWidget> Note(const FString& Caption,FLinearColor Ink=Muted) const
    {
        return SNew(STextBlock).AutoWrapText(true).Font(Font(Compact?13:14))
            .ColorAndOpacity(Ink).Text(FText::FromString(Caption));
    }
    void SetMatched(bool Match)
    {
        if(Model->State.bBodyMatched==Match)return;
        Model->State.bBodyMatched=Match;
        Model->Refresh();
    }
    template<class Value>
    void AddRow(TSharedRef<SVerticalBox> List,const TCHAR* Label,Value Format) const
    {
        const FRecord& R=*Model->Bodies;
        const auto Row=SNew(SHorizontalBox);
        Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(158)[Text(Label,Compact?13:14,Muted)]];
        for(int I=0;I<R.Count;I++){
            Row->AddSlot().Padding(1,0)[Box(Text(Format(R.Members[I],I),Compact?14:15,I?White:Mint,!I),
                I?Panel:Rail,FMargin(9,3))];
        }
        List->AddSlot().AutoHeight().Padding(0,1)[Row];
    }
    TSharedRef<SWidget> Family() const
    {
        const FRecord& R=*Model->Bodies;
        const bool Match=Model->State.bBodyMatched;
        const auto List=SNew(SVerticalBox);
        const auto Names=SNew(SHorizontalBox);
        Names->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(158)
            [Text(FString::Printf(TEXT("Tick %d"),R.Tick),15,White,true)]];
        for(int I=0;I<R.Count;I++){
            const auto& M=R.Members[I];
            const auto* Life=Model->Find(M.Id);
            const FString Role=I==0?TEXT("Selected"):I==1?TEXT("Parent"):TEXT("Grandparent");
            const auto Header=SNew(SVerticalBox);
            Header->AddSlot().AutoHeight()[Text(Role,12,Muted)];
            Header->AddSlot().AutoHeight()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                .StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
                [Text(Model->Label(M.Id),16,I?White:Mint,true)]];
            Header->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Gen %d"),M.Gen),12,Muted)];
            const auto Identity=SNew(SHorizontalBox);
            if(Life&&!Compact)Identity->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,4,0)
                [SNew(LumeFamily::SLifePortrait).Life(*Life).Size(38.f)];
            Identity->AddSlot()[Header];
            Names->AddSlot().Padding(1,0)[Box(Identity,I?Panel:Active,FMargin(7,6))];
        }
        List->AddSlot().AutoHeight()[Names];
        if(R.MissingParent||R.Count==1)List->AddSlot().AutoHeight().Padding(0,5)
            [Note(R.MissingParent?TEXT("The next ancestor has no verified record."):
                TEXT("Founders have no recorded parent. Select a child in Family to compare the two."),Gold)];
        List->AddSlot().AutoHeight().Padding(0,8,0,3)[Text(TEXT("At birth or arrival"),16,Mint,true)];
        AddRow(List,TEXT("Limb pairs"),[](const FMember& M,int){return FString::FromInt(M.Pairs);});
        AddRow(List,TEXT("Reach"),[](const FMember& M,int){return M.HasBody?FString::Printf(TEXT("%.3f"),M.Reach):FString(TEXT("—"));});
        AddRow(List,TEXT("Power"),[](const FMember& M,int){return M.HasBody?FString::Printf(TEXT("%.3f"),M.Power):FString(TEXT("—"));});
        if(R.Members[0].HasBias){
            AddRow(List,TEXT("Capacity bias"),[](const FMember& M,int){return M.HasBias?FString::Printf(TEXT("%+.3f"),M.Bias):FString(TEXT("—"));});
            List->AddSlot().AutoHeight().Padding(0,4)[Note(TEXT("Positive values shift capacity toward the front pairs. Negative values shift it toward the rear."))];
        }
        List->AddSlot().AutoHeight().Padding(0,9,0,3)[Text(Match?TEXT("Growth at the selected stage"):TEXT("Growth at actual ages"),16,Mint,true)];
        AddRow(List,TEXT("Observed age"),[](const FMember& M,int){
            return FString::Printf(TEXT("%.2f s%s"),M.AgeTicks/16.,M.Death?TEXT("  *"):TEXT(""));
        });
        AddRow(List,TEXT("Maturity"),[&](const FMember&,int I){return FString::Printf(TEXT("%.1f%%"),100.*R.Stage(I,Match));});
        AddRow(List,TEXT("Body radius"),[&](const FMember&,int I){return FString::Printf(TEXT("%.2f units"),R.Radius(I,Match));});
        List->AddSlot().AutoHeight().Padding(0,5)[Note(Match?
            TEXT("Each radius is calculated at the selected Lume’s stage. Recorded ages and poses stay unchanged."):
            TEXT("Each radius uses that Lume’s age and inherited size."))];
        for(int I=0;I<R.Count;I++)if(R.Members[I].Death){
            List->AddSlot().AutoHeight()[Note(TEXT("* Last living tick before death."),Gold)];break;
        }
        const auto& Hand=R.Response;
        List->AddSlot().AutoHeight().Padding(0,10,0,4)[Text(TEXT("Last grip decision"),16,Mint,true)];
        if(Hand.HasDecision()){
            List->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Birth   %+.3f      Current   %+.3f      Command   %+.3f"),
                Hand.Birth,Hand.Current,Hand.Command),14,White,true)];
            List->AddSlot().AutoHeight().Padding(0,4)[Note(TEXT("Both controllers saw the same input. The command includes exploration. This comparison cannot establish skill."))];
        }else List->AddSlot().AutoHeight()[Note(Hand.Observed?TEXT("No hand decision yet."):TEXT("No decision record at this tick."))];
        return List;
    }
    TSharedRef<SWidget> PoseCard(const FPosture& Pose) const
    {
        const auto Info=SNew(SVerticalBox);
        const FString Heading=Pose.Pair?FString::Printf(TEXT("Carrying reed #%d"),Pose.Piece):FString(TEXT("Free"));
        Info->AddSlot().AutoHeight()[Text(Heading,16,Pose.Pair?Gold:Mint,true)];
        Info->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Tick %d"),Pose.Tick),13,Muted)];
        if(Pose.Pair)Info->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Grip pair %d    ·    Load %.2f"),Pose.Pair,Pose.Load),14,White)];
        Info->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Supporting pairs %d    ·    Tilt %+.1f°"),Pose.Supports,Pose.Tilt*57.2957795),13,White)];
        Info->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Support %.2f    ·    Stroke %.2f"),Pose.Support,Pose.Stroke),13,White)];
        Info->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Propulsion %.2f    ·    Slip %.2f"),Pose.Propulsion,Pose.Slip),13,White)];
        Info->AddSlot().AutoHeight()[Text(FString::Printf(TEXT("Applied bias %+.3f"),Pose.Applied),13,Muted)];
        return Box(SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBodyDiagram,Pose,Model->Bodies->Extent())]
            +SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(6,0)[Info],Panel,FMargin(6,3));
    }
    TSharedRef<SWidget> Posture() const
    {
        const FRecord& R=*Model->Bodies;
        const auto List=SNew(SVerticalBox);
        if(!R.Current.Valid()){
            const bool Matched=Model->State.bBodyMatched;
            List->AddSlot().AutoHeight()[Text(TEXT("Body size at one scale"),17,Mint,true)];
            const auto Sizes=SNew(SHorizontalBox);
            for(int I=0;I<R.Count;I++){
                const auto Diagram=SNew(SVerticalBox)
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(Model->Label(R.Members[I].Id),14,White,true)]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBodyDiagram,R,I,Matched)]
                    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                        [Text(FString::Printf(TEXT("%.2f units"),R.Radius(I,Matched)),14,Mint)];
                Sizes->AddSlot().Padding(0,0,3,0)[Box(Diagram,Panel,FMargin(6,12))];
            }
            List->AddSlot().AutoHeight().Padding(0,8)[Sizes];
            List->AddSlot().AutoHeight()[Note(Matched?
                TEXT("The bright ring shows the matched radius. Dashes mark a different actual size. The thin ring shows newborn size."):
                TEXT("The bright ring shows the radius at the recorded age. The thin ring shows newborn size. Match stages to compare growth."))];
            List->AddSlot().AutoHeight().Padding(0,20,0,5)[Text(TEXT("Recorded posture"),17,Mint,true)];
            List->AddSlot().AutoHeight()[Note(R.Members[0].Death?
                TEXT("This Lume had died by the selected tick. Its family record remains."):
                TEXT("No support or load reading is available here. The growth comparison uses the family record."))];
            return List;
        }
        List->AddSlot().AutoHeight().Padding(0,0,0,5)[Text(TEXT("Recorded posture"),17,Mint,true)];
        List->AddSlot().AutoHeight()[PoseCard(R.Current)];
        List->AddSlot().AutoHeight().Padding(0,6)[Note(TEXT("Facing right. Circles mark feet, chevrons mark paddles and diamonds mark the grip. In shallow water the stronger role sets the symbol. Both shares count."))];
        if(R.Earlier.Valid()){
            List->AddSlot().AutoHeight().Padding(0,6)[Text(TEXT("Earlier in the same life"),16,White,true)];
            List->AddSlot().AutoHeight()[PoseCard(R.Earlier)];
            List->AddSlot().AutoHeight().Padding(0,6)[Note(TEXT("The ground, water and movement can differ between these two ticks."))];
        }else List->AddSlot().AutoHeight()[Note(R.Current.Pair?
            TEXT("No earlier free posture in the verified samples."):TEXT("No earlier carry in the verified samples."),Gold)];
        return List;
    }
public:
    SLATE_BEGIN_ARGS(SBodySheet) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FLifeExplorer> InModel)
    {
        Model=InModel;Compact=Model->Zoom>0;
        Model->PreferredFocus=SharedThis(this);
        const bool Match=Model->State.bBodyMatched;
        const auto Header=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().VAlign(VAlign_Center)[Text(TEXT("Bodies"),Compact?18:24,White,true)]
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Actual ages"),[this]{SetMatched(false);},!Match,13,TEXT("BodyActual"))]
            +SHorizontalBox::Slot().AutoWidth().Padding(6,0)[Button(TEXT("Match stage   M"),[this]{SetMatched(true);},Match,13,TEXT("BodyMatch"))]
            +SHorizontalBox::Slot().AutoWidth()[Button(TEXT("Back   Esc"),[this]{Model->Send(ELifeAction::Back);},false,13,TEXT("BodyBack"))];
        const auto Content=SNew(SVerticalBox);
        if(Model->bShowGrips){
            Content->AddSlot().AutoHeight().Padding(0,0,0,6)
                [Button(TEXT("U   Compare this family’s grips"),[this]{
                    Model->Send(ELifeAction::Blueprint,Model->State.Selected);
                },false,13,TEXT("BodyGrips"))];
        }
        if(!Model->Bodies||!Model->Bodies->Count)
            Content->AddSlot().AutoHeight()[Note(TEXT("A verified family record is unavailable at this tick."))];
        else if(Compact){
            Content->AddSlot().AutoHeight()[Family()];
            Content->AddSlot().AutoHeight().Padding(0,18,0,4)[Posture()];
        }else Content->AddSlot().AutoHeight()[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1.2f).Padding(0,0,26,0)[Family()]
            +SHorizontalBox::Slot().FillWidth(1.f)[Posture()]];
        ChildSlot[Box(SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[Header]
            +SVerticalBox::Slot().FillHeight(1)[SAssignNew(Scroll,SScrollBox).Tag(TEXT("BodyScroll"))
                .AnimateWheelScrolling(!Model->bReduced).ScrollBarAlwaysVisible(true)
                +SScrollBox::Slot().Padding(0,0,8,0)[Content]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
                [Text(TEXT("M   Switch growth view       ·       PgUp / PgDn   Scroll       ·       Esc   Back"),13,Muted)],
            Navy,Compact?FMargin(12,8):FMargin(35,14))];
    }
    bool SupportsKeyboardFocus() const override {return true;}
    FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E) override
    {
        const FKey K=E.GetKey();
        if(K==EKeys::U&&Model->bShowGrips){
            if(!E.IsRepeat())Model->Send(ELifeAction::Blueprint,Model->State.Selected);
            return FReply::Handled();
        }
        if(K==EKeys::M){
            if(!E.IsRepeat())SetMatched(!Model->State.bBodyMatched);
            return FReply::Handled();
        }
        if(Scroll&&(K==EKeys::PageDown||K==EKeys::PageUp)){
            const float Delta=.85f*float(Scroll->GetCachedGeometry().GetLocalSize().Y);
            Scroll->SetScrollOffset(FMath::Clamp(Scroll->GetScrollOffset()+(K==EKeys::PageDown?Delta:-Delta),
                0.f,Scroll->GetScrollOffsetOfEnd()));
            return FReply::Handled();
        }
        return FReply::Unhandled();
    }
};
}

TSharedRef<SWidget> BuildLumeBodies(TSharedRef<FLifeExplorer> Model)
{
    return SNew(LumeBodies::SBodySheet,Model);
}
