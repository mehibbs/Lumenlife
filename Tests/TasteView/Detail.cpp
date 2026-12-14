#include "../ShoreReplay/Standalone.h"
#include "Contract.h"
#define UE_ARRAY_COUNT(A) std::size(A)
#include "LumeNames.h"
#include "BlueprintView.h"
#include "../BlueprintView/Canvas.h"
#ifdef TASTE_FRAME
#include "Live.h"
#endif

namespace
{
#ifdef TASTE_FRAME
using FBody=FLumeBody;
#else
struct FBody
{
    int Id=0,Parent=0,DietUnits=0,ParentDietUnits=0,Flecks=0,Grains=0;
    float FleckEnergy=0,GrainEnergy=0;
};
#endif

struct FDetailCanvas:BlueprintCanvas::FCanvas
{
    using FCanvas::FCanvas;
    using EKeys=BlueprintCanvas::EKeys;
    Bounds Card;
    int Shields=0,Segments=0;
    bool Target(float X,float Y,float Span,float High,BlueprintCanvas::EKey Key)
    {
        assert(Key==EKeys::AnyKey);
        Card={X,Y,Span*K,High*K};
        Inside(Card);
        assert(Card.GetRight()<W-402*K&&Card.Y>=105*K&&Card.GetBottom()<H-130*K);
        // The nearest visible edge of the selected swimmer in the 720p
        // inspection is around x=458. Keep a gap at either resolution.
        assert(Span<=480&&High<=540&&Card.GetRight()<=.345f*W);
        ++Shields;
        return false;
    }
    void DrawLine(float X,float Y,float U,float V,Ink Colour,float Weight)
    {
        assert(Card.Contains(X,Y)&&Card.Contains(U,V));
        ++Segments;
        FCanvas::DrawLine(X,Y,U,V,Colour,Weight);
    }
    void Render(const FBody* Hero,const FLumeFrame& F,float TasteScale)
    {
        Labels.clear();Captions.clear();
        Shields=Segments=0;
        Draw.Clear(Ink(12,39,52));
        const float TasteX=28*K,TasteY=113*K;
#define FLinearColor Gdiplus::Color
#include "TasteDetail.inl"
#undef FLinearColor
        for(const auto& Label:Labels)assert(Card.Contains(Label));
        if(Shields){
            assert(std::abs(Card.X-28*K)<.01f&&std::abs(Card.Y-113*K)<.01f);
            const bool Stacked=TasteScale>1;
            const int EnergyLabels=int(std::count(Captions.begin(),Captions.end(),FString("Energy kept")));
            assert(EnergyLabels==(Stacked?2:1));
            if(Stacked){
                assert(Has("Flecks (A)")&&Has("Grains (B)")&&Has("Light intake since entry"));
                assert(std::abs(Labels.front().Height-21*TasteScale*K)<.01f);
            }else{
                assert(Has("Since entry")&&Has("Contacts")&&Has("Flecks are rich in A."));
                assert(std::abs(Card.Width-420*K)<.01f&&std::abs(Card.Height-220*K)<.01f);
            }
        }
    }
};

void Detail(int Width,int Height,float Scale)
{
    FDetailCanvas Canvas(Width,Height);
    FLumeFrame F;
    F.Seed=71038;
    F.Tick=4894;
    FBody B;
    B.Id=50;B.Parent=41;
    B.DietUnits=-1;B.ParentDietUnits=0;
    // Constructed readings. Preserve a zero-gain contact as a contact.
    B.Flecks=1;B.Grains=12;
    B.FleckEnergy=0;B.GrainEnergy=147.625f;
    for(unsigned Rule:{3u,4u,100u,101u,110u}){
        F.Rules=Rule;
        Canvas.Render(&B,F,Scale);
        assert(!Canvas.Shields&&!Canvas.Segments&&Canvas.Captions.empty());
    }
    F.Rules=LL_RULE_TASTE;
    Canvas.Render(nullptr,F,Scale);
    assert(!Canvas.Shields&&Canvas.Captions.empty());
    Canvas.Render(&B,F,Scale);
    assert(Canvas.Shields==1&&Canvas.Segments==84&&Canvas.Has("Mel #50")&&Canvas.Has("Tick 4894"));
    assert(Canvas.Has("0.000")&&Canvas.Has("147.625")&&Canvas.Has("-1/8 toward B"));
    assert(Canvas.Has("Parent    +0/8")&&Canvas.Has("No signal for food type"));
    if(Scale>1)assert(Canvas.Has("1 contact")&&!Canvas.Has("1 contacts")&&Canvas.Has("12 contacts"));
    if(Width==1280&&Scale==1)Canvas.Save(L"FixtureDefault.png");
    if(Width==1280&&Scale==2)Canvas.Save(L"FixtureDetail.png");
    F.Tick=1900;
    B.Id=29;B.Parent=0;
    B.DietUnits=0;B.Grains=0;B.GrainEnergy=0;
    Canvas.Render(&B,F,Scale);
    assert(!Canvas.Has("4894")&&!Canvas.Has("147.625")&&Canvas.Has("Founder")&&Canvas.Has("balanced"));
    B.Id=59;B.Parent=35;B.DietUnits=8;B.ParentDietUnits=7;
    B.Flecks=5000;B.FleckEnergy=61432.125f;
    Canvas.Render(&B,F,Scale);
    assert(Canvas.Has("+8/8 toward A")&&Canvas.Has("61432.125")&&Canvas.Has("5000"));
    assert(Canvas.MinFit==1);
    std::printf("PASS selected diet %dx%d at %.0f%%, minimum fit %.1f%%\n",Width,Height,100.*Scale,100.*Canvas.MinFit);
}

#ifdef TASTE_FRAME
void Live()
{
    std::vector<uint8> World(ll_size());
    assert(ll_init_rules(World.data(),71038,LL_RULE_TASTE));
    ll_step(World.data(),1001);
    auto Before=ReadFrame(World);
    LLTasteTick Step{};
    assert(ll_taste_step(World.data(),&Step,nullptr)&&Step.scope.complete&&Step.meals>0);
    const auto& Credit=Step.meal[0];
    assert(Credit.id==32&&Credit.food.profile==LL_TASTE_GRAIN&&Credit.absorbed>Credit.ordinary);
    auto Now=ReadFrame(World);
    const auto* B=Now.Get(32);
    const auto* Old=Before.Get(32);
    assert(Old&&B&&B->DietUnits==-1&&B->ParentDietUnits==0&&B->Grains==Old->Grains+1);
    assert(B->GrainEnergy==Old->GrainEnergy+Credit.absorbed&&B->FleckEnergy==Old->FleckEnergy);
    FDetailCanvas Canvas(1280,720);
    Canvas.Render(B,Now,2);
    assert(Canvas.Has("Bram #32")&&Canvas.Has("Tick 1002")&&Canvas.Has("10.045")&&Canvas.Has("1 contact"));
    Canvas.Save(L"Live32.png");
    ll_step(World.data(),1193-Now.Tick);
    auto Both=ReadFrame(World);
    Canvas.Render(Both.Get(32),Both,2);
    assert(Canvas.Has("Tick 1193")&&Canvas.Has("1 contact")&&Canvas.Has("2 contacts"));
    assert(Canvas.Has("9.828")&&Canvas.Has("20.089"));
    Canvas.Save(L"Both.png");
    Canvas.Render(Old,Before,2);
    assert(Canvas.Has("Tick 1001")&&!Canvas.Has("10.045")&&!Canvas.Has("20.089")&&Canvas.MinFit==1);
    Canvas.Save(L"Bram.png");
    std::printf("PASS Bram #32 tick 1002 grain credit %.7f, earlier frame masks later intake\n",Credit.absorbed);
}
#endif
}

int main()
{
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token=0;
    assert(Gdiplus::GdiplusStartup(&Token,&Setup,nullptr)==Gdiplus::Ok);
    for(float Scale:{1.f,1.5f,2.f}){
        Detail(1280,720,Scale);
        Detail(1920,1080,Scale);
    }
#ifdef TASTE_FRAME
    Live();
#endif
    Gdiplus::GdiplusShutdown(Token);
}
