// The same lens sees the two copies. Every world marker is projected from
// the selected frame, never from the live sea behind this panel.
if(A->Flow){
    using FFlowKey=LumeFlow::EKey;
    using FFlowState=LumeFlow::EState;
    const auto& View=*A->Flow;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Returning())return;
    const float Scale=View.Scale(),Small=17*Scale,Large=22*Scale;
    const float Width=W/K,Height=H/K;
    if(!View.Active()){
        const float X=W*.5f-360*K,Y=H*.5f-99*K;
        Box(X,Y,720,198,Panel);
        Fit(TEXT("Checking the recorded drift…"),W*.5f,Y+23*K,Large,654,White,.5f);
        const bool Hot=Target(W*.5f-152*K,Y+102*K,304,70,EKeys::Escape);
        Box(W*.5f-152*K,Y+102*K,304,70,Hot?Petrol:Navy);
        Fit(TEXT("Esc    Cancel"),W*.5f,Y+(137-.6f*Small)*K,Small,282,Mint,.5f);
        return;
    }
    const auto& Clip=View.Location();
    const auto& Sample=View.Frame();
    const bool Copy=View.FreeView();
    const FLinearColor Selected=Copy?Gold:Mint;
    const float Margin=26;
    struct FControl
    {
        FFlowKey Command;
        FKey KeyCode;
        const TCHAR* Caption;
        bool On=false;
        float X=0,Y=0,Span=0;
    };
    FControl Keys[]={
        {FFlowKey::Left,EKeys::Left,TEXT("← Step")},
        {FFlowKey::Right,EKeys::Right,TEXT("→ Step")},
        {FFlowKey::Space,EKeys::SpaceBar,View.AtEnd()?TEXT("Space Replay"):View.Running()?TEXT("Space Pause"):TEXT("Space Play"),View.Running()},
        {FFlowKey::One,EKeys::One,TEXT("1   ¼×"),View.QuarterSpeed()},
        {FFlowKey::Two,EKeys::Two,TEXT("2   1×"),!View.QuarterSpeed()},
        {FFlowKey::V,EKeys::V,View.Overhead()?TEXT("V   Bank"):TEXT("V   Above"),View.Overhead()},
        {FFlowKey::C,EKeys::C,Copy?TEXT("C   Recorded"):TEXT("C   Compare"),Copy},
        {FFlowKey::Tab,EKeys::Tab,TEXT("Tab   Next")},
        {FFlowKey::Escape,EKeys::Escape,TEXT("Esc   Return")}
    };
    // Measure with the active font. Reserve both states' widths so the
    // pointer still meets Play after a pause or a change of copy.
    const float Gap=6*Scale,Tall=FMath::Max(42.f,Small*1.6f);
    float RowWidth=0,RowY=0;
    for(auto& Item:Keys){
        if((Item.Command==FFlowKey::Tab&&!View.CanSwitch)||(Item.Command==FFlowKey::C&&!Clip.Matched))continue;
        const TCHAR* Longest=Item.Command==FFlowKey::Space?TEXT("Space Replay"):
            Item.Command==FFlowKey::V?TEXT("V   Above"):Item.Command==FFlowKey::C?TEXT("C   Recorded"):Item.Caption;
        Item.Span=FMath::Max(TextWidth(Longest,Small),TextWidth(Item.Caption,Small))+Small*1.12f;
        if(RowWidth+Item.Span>Width-2*Margin){RowWidth=0;RowY+=Tall+Gap;}
        Item.X=RowWidth;Item.Y=RowY;RowWidth+=Item.Span+Gap;
    }
    const float Dock=Height-RowY-Tall-14;
    const float Info=Dock-(Clip.Matched?2.f:1.f)*Small*1.46f-12;
    EdgeWash(true,Height-Info+46*Scale);
    EdgeWash(false,110*Scale);
    for(const auto& Item:Keys){
        if(!Item.Span)continue;
        float End=0;
        for(const auto& T:Keys)if(T.Y==Item.Y&&T.Span)End=FMath::Max(End,T.X+T.Span);
        const float X=(Item.X+.5f*(Width-End))*K,Y=(Dock+Item.Y)*K;
        const bool Enabled=View.Enabled(Item.Command);
        const bool Hot=Enabled&&Target(X,Y,Item.Span,Tall,Item.KeyCode);
        Box(X,Y,Item.Span,Tall,Hot||Item.On?Petrol:Alpha(Navy,.78f));
        if(Hot||Item.On)Box(X,Y+(Tall-2)*K,Item.Span,2,Selected);
        Fit(Item.Caption,X+Item.Span*K*.5f,Y+(Tall-1.22f*Small)*.5f*K,Small,Item.Span-8,
            Hot||Item.On?Selected:Enabled?White:Gray,.5f);
    }

    const auto Name=[&](int32 Id){return FString::Printf(TEXT("%s #%d"),*LumeName(Id,Clip.Sea.Seed),Id);};
    const float Top=14.f,Second=Top+1.4f*Small,Third=Second+1.27f*Large;
    Fit(FString::Printf(TEXT("WHERE FOOD GATHERS    /    SEA %u    /    LIGHT #%d"),Clip.Sea.Seed,Clip.Light.Slot),
        Margin*K,Top*K,Small,.57f*Width-2*Margin,Selected);
    Fit(FString::Printf(TEXT("Tick %d    ·    %s    ·    %s"),View.Tick(),
        View.Running()?TEXT("Playing"):TEXT("Paused"),View.QuarterSpeed()?TEXT("¼×"):TEXT("1×")),
        W-Margin*K,Top*K,Small,.43f*Width-Margin,White,1);
    const FString Branch=Copy?FString(TEXT("MATCHED COPY    /    Only this reed’s effect on this light is omitted")):
        FString(TEXT("RECORDED SEA"));
    Fit(Branch,Margin*K,Second*K,Large,.73f*Width-2*Margin,Selected);
    if(Sample.HasGap)Fit(FString::Printf(TEXT("Opening   %.2f units"),Sample.Opening),
        W-Margin*K,Second*K,Small,.27f*Width-Margin,White,1);
    const int32 Ago=View.HasMover()?View.Tick()-Clip.Released:0;
    const FString History=View.HasMover()?FString::Printf(TEXT("%s    ·    Released %d %s ago"),
        *Name(Clip.Mover),Ago,Ago==1?TEXT("tick"):TEXT("ticks")):FString(TEXT("Last holder unavailable"));
    Fit(History,Margin*K,Third*K,Small,.63f*Width-2*Margin,Gray);
    if(Sample.ContactPiece)Fit(FString::Printf(TEXT("Wet contact    ·    Reed #%d"),Sample.ContactPiece),
        W-Margin*K,Third*K,Small,.37f*Width-Margin,Gold,1);

    // Screen space below uses design pixels. The arrow indicates direction
    // only. Its legible length is independent of the distance drifted.
    const auto Project=[&](LumeFlow::FPoint P,FVector2D& Out){
        if(!PC->ProjectWorldLocationToScreen(FVector(P.X*10.,P.Y*10.,P.Z*10.),Out))return false;
        Out=Out*(1./K);
        return Out.X>=0&&Out.Y>=0&&Out.X<=Width&&Out.Y<=Height;
    };
    const auto Stroke=[&](FVector2D U,FVector2D V,FLinearColor Ink,float Weight){
        if(!View.Reduced)DrawLine(float(U.X)*K,float(U.Y)*K,float(V.X)*K,float(V.Y)*K,Navy,(Weight+1.6f)*K);
        DrawLine(float(U.X)*K,float(U.Y)*K,float(V.X)*K,float(V.Y)*K,Ink,FMath::Max(1.f,Weight*K));
    };
    const auto Trail=[&](const LumeFlow::FPath& Path,FLinearColor Ink,bool Dashed){
        if(!Path.PresentAt(View.Tick()))return;
        FVector2D Tip;
        if(!Project(Path.Position,Tip))return;
        FVector2D End=Tip;
        const int32 First=View.Reduced?std::max(0,Path.TrailCount-5):0;
        for(int32 I=Path.TrailCount-1;I>=First;--I){
            FVector2D Start;
            if(!Project(Path.Trail[I],Start))break;
            const FVector2D Segment=Start-End;
            if(Segment.Size()>.001)Stroke(End,Dashed?End+Segment*.56:Start,Ink,Dashed?1.4f:1.8f);
            End=Start;
        }
        const int32 N=Dashed?4:View.Reduced?8:20;
        const double Radius=Dashed?8.:14.;
        const auto Rim=[&](int32 I){
            const double Angle=UE_TWO_PI*I/N;
            return Tip+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
        };
        for(int32 I=0;I<N;I++)Stroke(Rim(I),Rim(I+1),Ink,Dashed?1.5f:2.f);
    };
    if(Sample.HasFlow){
        const auto& P=Sample.FlowAt;
        const double Length=std::hypot(double(Sample.DX),double(Sample.DY));
        FVector2D Base,To;
        if(Project(P,Base)&&Project({float(P.X+Sample.DX/Length),float(P.Y+Sample.DY/Length),P.Z},To)){
            const FVector2D Along=To-Base;
            if(Along.Size()>.001){
                const FVector2D Axis=Along*(1./Along.Size()),Across(-Axis.Y,Axis.X);
                const FVector2D Tip=Base+Axis*51.;
                Stroke(Base+Axis*18.,Tip,White,1.7f);
                Stroke(Tip,Tip-Axis*10.+Across*5.,White,2);
                Stroke(Tip,Tip-Axis*10.-Across*5.,White,2);
            }
        }
    }
    if(Sample.HasGap){
        FVector2D U,V;
        if(Project(Sample.EdgeA,U)&&Project(Sample.EdgeB,V)){
            const auto Axis=V-U;
            if(Axis.Size()>.01){
                const FVector2D Cap=FVector2D(-Axis.Y,Axis.X)*(5./Axis.Size());
                Stroke(U-Cap,U+Cap,White,1.5f);Stroke(V-Cap,V+Cap,White,1.5f);
                Stroke(U,U+Axis*.32,White,1);Stroke(V,V-Axis*.32,White,1);
            }
        }
    }
    // Label the outer ends in left-to-right screen order. Never connect
    // reeds with a drawn structure or assume a missing wear value is zero.
    FVector2D Tip[2];
    bool Seen[2]={};
    const auto Range=[&](LumeFlow::FPoint P){
        return std::hypot(P.X-Clip.Centre.X,P.Y-Clip.Centre.Y);
    };
    for(int32 I=0;I<2;I++){
        const auto& Reed=Sample.Pieces[I];
        if(Reed.Verified)Seen[I]=Project(Range(Reed.A)>Range(Reed.B)?Reed.A:Reed.B,Tip[I]);
    }
    for(int32 I=0;I<2;I++)if(Seen[I]){
        const auto& Reed=Sample.Pieces[I];
        const bool Right=Seen[1-I]?Tip[1].X>=Tip[0].X?I==1:I==0:Tip[I].X>Width*.5f;
        const FString Tag=Reed.Wear>=0?FString::Printf(TEXT("#%d    %.0f%% worn"),Reed.Slot,Reed.Wear*100.):
            FString::Printf(TEXT("Reed #%d"),Reed.Slot);
        const float Span=std::min(.29f*Width,TextWidth(Tag,Small)+22);
        const float TallTag=1.6f*Small;
        const float X=Right?Width-Margin-Span:Margin;
        const float Y=std::clamp(float(Tip[I].Y)-TallTag*.5f,Third+1.6f*Small,Info-TallTag-10);
        const FLinearColor Ink=Reed.Slot==Sample.ContactPiece?Gold:White;
        Stroke(Tip[I],FVector2D(Right?X:X+Span,Y+TallTag*.5f),Ink,1.f);
        Box(X*K,Y*K,Span,TallTag,Navy);
        Fit(Tag,(X+Span*.5f)*K,(Y+.18f*Small)*K,Small,Span-12,Ink,.5f);
    }
    if(Clip.Matched)Trail(Sample.Other(),Copy?Mint:Gold,true);
    Trail(Sample.Selected(),Selected,false);
    if(Sample.ContactPiece){
        FVector2D P;
        if(Project(Sample.Contact,P)){
            for(double Sign:{-1.,1.}){
                const FVector2D Delta(6.,6.*Sign);
                Stroke(P-Delta,P+Delta,Gold,2.2f);
            }
        }
    }
    const auto Outcome=[&](const LumeFlow::FPath& Path,bool Other,float Y){
        const bool IsCopy=Other!=Copy;
        const FLinearColor Ink=IsCopy?Gold:Mint;
        FString Value=TEXT("No verified observation at this tick.");
        switch(Path.State){
        case FFlowState::Moving:Value=Path.Interrupted?TEXT("Light present    ·    Effect uncertain"):TEXT("Light present");break;
        case FFlowState::Eaten:
            Value=FString::Printf(TEXT("%s%s ate it at tick %d    ·    %.2f energy absorbed"),
                Path.Guest?TEXT("Guest "):TEXT(""),*Name(Path.Eater),Path.EndTick,Path.Absorbed);break;
        case FFlowState::Expired:Value=FString::Printf(TEXT("Expired at tick %d"),Path.EndTick);break;
        case FFlowState::Interrupted:Value=FString::Printf(TEXT("Trace interrupted at tick %d"),Path.EndTick);break;
        case FFlowState::Uneaten:Value=FString::Printf(TEXT("Uneaten through tick %d"),Path.EndTick);break;
        default:break;
        }
        if(Other){
            Stroke({Margin,Y+.58*Small},{Margin+11,Y+.58*Small},Ink,2);
            Stroke({Margin+19,Y+.58*Small},{Margin+30,Y+.58*Small},Ink,2);
        }else Stroke({Margin,Y+.58*Small},{Margin+30,Y+.58*Small},Ink,2);
        Fit(FString::Printf(TEXT("%s    /    %s"),IsCopy?TEXT("Matched copy"):TEXT("Recorded sea"),*Value),
            (Margin+44)*K,Y*K,Small,Width-2*Margin-44,Ink);
    };
    Outcome(Sample.Selected(),false,Info);
    if(Clip.Matched)Outcome(Sample.Other(),true,Info+1.46f*Small);
    return;
}
