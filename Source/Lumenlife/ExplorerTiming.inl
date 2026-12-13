#if UE_BUILD_SHIPPING
// Slate captures __FILE__ in each widget. Keep only the source name.
#line 4 "ExplorerTiming.inl"
#endif
// Optional offscreen proof only. Measure CPU time through Slate's first
// paint of the actual controls. This excludes presentation and GPU time.
class SLifeSample final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SLifeSample) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FLifeExplorer> Model)
    {
        ChildSlot[MakeLifeWindow(Model,false,0)];
    }
    mutable double Painted=0;
    int32 OnPaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Clip,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const override
    {
        const int32 Last=SCompoundWidget::OnPaint(Args,Geometry,Clip,Out,Layer,Style,Enabled);
        if(!Painted)Painted=FPlatformTime::Seconds();
        return Last;
    }
};

struct FExplorerSample
{
    // Fifty parallel lines at generation 3000. No generated row ever enters
    // the simulation, observer ledger, world browser or save path.
    static constexpr int32 Count=150000, End=Count*64;
    TArray<FLifeRow> History;
    TSharedPtr<SLifeSample> Frame;
    TSharedPtr<FLifeExplorer> Data;
    int32 Run=0;
    double Start=0;
    FString Report=TEXT("run,view,lives,row_bytes,first_paint_ms\n");

    FExplorerSample()
    {
        History.Reserve(Count);
        for(int32 Id=1;Id<=Count;Id++){
            auto& Row=History.AddDefaulted_GetRef();
            Row.Id=Id;Row.Parent=FMath::Max(0,Id-50);Row.Root=1+(Id-1)%50;
            Row.Gen=1+(Id-1)/50;Row.Era=1;Row.Clan=Id%5;Row.Pairs=3;
            Row.Birth=Row.Entered=Id<=50?0:Id*64;
            if(Id+50<=Count)Row.Death=(Id+50)*64;
            for(int I=0;I<5;I++)Row.Gene[I]=Row.Wild[I]=float((Id*17+I*41)%101)/100.f;
        }
    }

    // Return true when the final paint has been recorded.
    bool Advance(UGameViewportClient& Viewport)
    {
        static const TCHAR* Names[]={TEXT("first"),TEXT("open"),TEXT("filter"),TEXT("page"),TEXT("population")};
        if(Frame){
            if(!Frame->Painted)return false;
            const int Kind=Run?1+(Run-1)%4:0;
            Report+=FString::Printf(TEXT("%d,%s,%d,%d,%.3f\n"),Run,Names[Kind],Count,int32(sizeof(FLifeRow)),
                1000.*(Frame->Painted-Start));
            Viewport.RemoveViewportWidgetContent(Frame.ToSharedRef());
            Frame.Reset();
            if(++Run>80)return true;
        }
        const int Kind=Run?1+(Run-1)%4:0;
        if(Kind<2)Data.Reset();
        Start=FPlatformTime::Seconds();
        if(!Data){
            Data=MakeShared<FLifeExplorer>();
            Data->Rows=History;
            Data->Seed=709;Data->bWild=Data->bComplete=true;
            Data->Entry=Data->State.Tick=End;Data->Oldest=End-4800;
            Data->State.Selected=Count-60;
        }
        Data->PreferredFocus.Reset();Data->SearchBox.Reset();Data->HandleKey=nullptr;
        if(Kind==2){
            Data->State.Filter.Status=2;
            Data->State.Filter.Min[1]=50+Run%17;
            Data->State.Filter.Max[2]=85;
        }
        if(Kind==3)Data->State.Page=Run*3;
        Data->State.bPopulation=Kind==4;
        Frame=SNew(SLifeSample,Data.ToSharedRef());
        Viewport.AddViewportWidgetContent(Frame.ToSharedRef(),100);
        return false;
    }
};
