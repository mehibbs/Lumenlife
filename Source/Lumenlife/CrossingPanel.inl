// Use the host's projected copy throughout. The paused sea behind the
// viewer can have different terrain, life records and even different rules.
if(A->Passage){
    using FPassageKey=LumeCrossing::EKey;
    using FTrip=LumeCrossing::FPath;
    using FResult=LumeCrossing::EOutcome;
    const auto& View=*A->Passage;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Returning())return;
    const float Size=View.Scale(),Small=17*Size,Large=22*Size;
    const float Width=W/K,Height=H/K,Margin=26.f;
    if(!View.Active()){
        const float X=W*.5f-350*K,Y=H*.5f-95*K;
        Box(X,Y,700,190,Panel);
        Fit(TEXT("Checking the route…"),W*.5f,Y+24*K,Large,650,White,.5f);
        const bool Hot=Target(W*.5f-150*K,Y+100*K,300,68,EKeys::Escape);
        Box(W*.5f-150*K,Y+100*K,300,68,Hot?Petrol:Navy);
        Fit(TEXT("Esc    Cancel"),W*.5f,Y+(134-.6f*Small)*K,Small,278,Mint,.5f);
        return;
    }
    const auto& Clip=View.Location();
    const auto& Sample=View.Frame();
    const auto& Trip=Sample.Selected();
    const bool Copy=View.FreeView();
    const FLinearColor Ink=Copy?Gold:Mint;
    struct FPassageButton
    {
        FPassageKey Command;
        FKey Code;
        const TCHAR* LabelText;
        bool On=false;
        float X=0,Y=0,Span=0;
    };
    FPassageButton Buttons[]={
        {FPassageKey::Left,EKeys::Left,TEXT("← Step")},
        {FPassageKey::Right,EKeys::Right,TEXT("→ Step")},
        {FPassageKey::Space,EKeys::SpaceBar,View.AtEnd()?TEXT("Space Replay"):View.Running()?TEXT("Space Pause"):TEXT("Space Play"),View.Running()},
        {FPassageKey::One,EKeys::One,TEXT("1   ¼×"),View.QuarterSpeed()},
        {FPassageKey::Two,EKeys::Two,TEXT("2   1×"),!View.QuarterSpeed()},
        {FPassageKey::V,EKeys::V,View.Overhead()?TEXT("V   Side"):TEXT("V   Above"),View.Overhead()},
        {FPassageKey::C,EKeys::C,Copy?TEXT("C   Recorded"):TEXT("C   Compare"),Copy},
        {FPassageKey::Tab,EKeys::Tab,TEXT("Tab   Next")},
        {FPassageKey::Escape,EKeys::Escape,TEXT("Esc   Return")}
    };
    const float Tall=std::max(42.f,1.6f*Small),Gap=6*Size;
    float RowX=0,RowY=0;
    for(auto& Item:Buttons){
        if((Item.Command==FPassageKey::Tab&&!View.CanSwitch)||(Item.Command==FPassageKey::C&&!Clip.Matched))continue;
        const TCHAR* Longest=Item.Command==FPassageKey::Space?TEXT("Space Replay"):
            Item.Command==FPassageKey::V?TEXT("V   Above"):Item.Command==FPassageKey::C?TEXT("C   Recorded"):Item.LabelText;
        Item.Span=std::max(TextWidth(Item.LabelText,Small),TextWidth(Longest,Small))+1.1f*Small;
        if(RowX+Item.Span>Width-2*Margin){RowX=0;RowY+=Tall+Gap;}
        Item.X=RowX;Item.Y=RowY;RowX+=Item.Span+Gap;
    }
    const float Dock=Height-RowY-Tall-14;
    const float Info=Dock-(Clip.Matched?2:1)*Small*1.44f-10;
    const float Strip=Info-1.52f*Small-9;
    const float Top=14,Second=Top+Small*1.37f,Third=Second+Large*1.25f;
    const float SafeTop=Third+Small*1.42f,SafeBottom=Strip-8;
    EdgeWash(false,SafeTop+40*Size);
    EdgeWash(true,Height-Strip+40*Size);
    for(const auto& Item:Buttons){
        if(!Item.Span)continue;
        float Extent=0;
        for(const auto& T:Buttons)if(T.Y==Item.Y&&T.Span)Extent=std::max(Extent,T.X+T.Span);
        const float X=(Item.X+.5f*(Width-Extent))*K,Y=(Dock+Item.Y)*K;
        const bool Enabled=View.Enabled(Item.Command);
        const bool Hot=Enabled&&Target(X,Y,Item.Span,Tall,Item.Code);
        Box(X,Y,Item.Span,Tall,Hot||Item.On?Petrol:Alpha(Navy,.8f));
        if(Item.On||Hot)Box(X,Y+(Tall-2)*K,Item.Span,2,Ink);
        Fit(Item.LabelText,X+Item.Span*K*.5f,Y+(Tall-1.22f*Small)*K*.5f,
            Small,Item.Span-8,Hot||Item.On?Ink:Enabled?White:Gray,.5f);
    }

    Fit(FString::Printf(TEXT("THE SHORT CROSSING    /    SEA %u"),Clip.Sea.Seed),
        Margin*K,Top*K,Small,Width*.52f-Margin,Ink);
    Fit(FString::Printf(TEXT("Tick %d    ·    %s    ·    %s"),View.Tick(),View.Running()?TEXT("Playing"):TEXT("Paused"),
        View.QuarterSpeed()?TEXT("¼×"):TEXT("1×")),W-Margin*K,Top*K,Small,Width*.48f-Margin,White,1);
    const FString Load=Trip.Holding>0?FString::Printf(TEXT("    ·    Carrying reed #%d"),Trip.Holding):
        FString(!Trip.Holding?TEXT("    ·    Free"):TEXT(""));
    Fit(FString::Printf(TEXT("%s #%d%s"),*LumeName(Clip.Traveller.Id,Clip.Sea.Seed),Clip.Traveller.Id,*Load),
        Margin*K,Second*K,Large,Width*.44f-2*Margin,White);
    Fit(Copy?TEXT("MATCHED COPY    /    Traveller’s relief and wear share omitted"):TEXT("RECORDED SEA"),
        W-Margin*K,Second*K,Small,Width*.56f-Margin,Ink,1);
    if(!View.HasFrame()){
        Fit(TEXT("No verified route sample at this tick."),W*.5f,Info*K,Small,Width-2*Margin,White,.5f);
        return;
    }
    const auto Percent=[](float Value){
        return Value<0?FString(TEXT("—")):FString::Printf(TEXT("%.1f%%"),100.*Value);
    };
    int32 Feet=0;
    for(const auto& Contact:Sample.Contacts)Feet+=Contact.Verified;
    const FString Contacts=Feet?FString::Printf(TEXT("%d pre-move %s"),Feet,Feet==1?TEXT("contact"):TEXT("contacts")):
        FString(TEXT("No verified foot contact"));
    Fit(FString::Printf(TEXT("%s    ·    Relief %s    ·    Slip %s"),*Contacts,*Percent(Trip.Relief),*Percent(Trip.Slip)),
        Margin*K,Third*K,Small,Width*.69f-2*Margin,White);
    if(Sample.HasGap||Sample.Disconnected){
        const FString Break=Sample.HasGap?FString::Printf(TEXT("%sGap %.2f units"),
            Sample.Disconnected?TEXT("Disconnected    ·    "):TEXT(""),Sample.Opening):FString(TEXT("Disconnected"));
        Fit(Break,W-Margin*K,Third*K,Small,Width*.31f-Margin,Gold,1);
    }

    const auto Project=[&](LumeCrossing::FPoint P,FVector2D& Screen){
        if(!PC->ProjectWorldLocationToScreen(FVector(10.*P.X,10.*P.Y,10.*P.Z),Screen))return false;
        Screen=Screen*(1./K);
        return Screen.X>=0&&Screen.X<=Width&&Screen.Y>=SafeTop&&Screen.Y<SafeBottom;
    };
    const auto Stroke=[&](FVector2D U,FVector2D V,FLinearColor Colour,float Weight){
        DrawLine(float(U.X)*K,float(U.Y)*K,float(V.X)*K,float(V.Y)*K,Colour,std::max(1.f,Weight*K));
    };
    // A route is a sequence of observed steps, not a straight line between
    // banks. Break it at every missing tick, even on the comparison copy.
    const auto Route=[&](const FTrip& Path,bool Other){
        if(!Path.Verified)return;
        const FLinearColor Colour=Other?(Copy?Mint:Gold):Ink;
        for(int32 I=1;I<Path.TrailCount;I++){
            const auto& From=Path.Trail[I-1];
            const auto& To=Path.Trail[I];
            if(To.Tick-From.Tick!=1)continue;
            FVector2D U,V;
            if(!Project(From.Position,U)||!Project(To.Position,V))continue;
            if(!Other&&To.Shaded&&!View.Reduced)Stroke(U,V,Alpha(Petrol,.8f),9);
            if(Other){
                if((To.Tick/3)%2==0)Stroke(U,V,Colour,1.7f);
            }else Stroke(U,V,Colour,To.Supported?3.6f:1.8f);
        }
        FVector2D At;
        if(!Path.Alive()||!Project(Path.Position,At))return;
        if(Other){
            const FVector2D DX(7,0),DY(0,7);
            for(const auto& U:{At-DX,At+DX})for(const auto& V:{At-DY,At+DY})Stroke(U,V,Colour,1.6f);
        }else if(View.Overhead()){
            for(double Sign:{-1.,1.}){
                Stroke(At+FVector2D(Sign*11,0),At+FVector2D(Sign*18,0),Colour,2.5f);
                Stroke(At+FVector2D(0,Sign*11),At+FVector2D(0,Sign*18),Colour,2.5f);
            }
        }
    };
    if(Clip.Matched&&View.Overhead())Route(Sample.Other(),true);
    Route(Trip,false);
    if(Sample.HasGap){
        FVector2D U,V;
        if(Project(Sample.EdgeA,U)&&Project(Sample.EdgeB,V)){
            const FVector2D D=V-U;
            if(D.Size()>.01){
                const FVector2D Across=FVector2D(-D.Y,D.X)*(8./D.Size());
                Stroke(U-Across,U+Across,Gold,2.5f);Stroke(V-Across,V+Across,Gold,2.5f);
            }
        }
    }
    // Mark soles at the pre-move sample, never at a predicted next foot.
    // One wear label per verified piece irrespective of how many feet use it.
    // In the gap view label the stationary pieces even after footing ends.
    int32 Used[2]={};
    const float TagHeight=1.53f*Small,TagWidth=std::min(Width*.24f,Small*10.3f);
    for(const auto& Piece:Sample.Pieces)if(Piece.Verified){
        FVector2D Anchor(0.,0.);
        bool Found=false;
        for(const auto& Contact:Sample.Contacts)if(Contact.Verified&&Contact.Slot==Piece.Slot){
            FVector2D Here;
            if(!Project(Contact.Point,Here))continue;
            const FVector2D X(5,0),Y(0,5);
            const FLinearColor Sole=Trip.Relief>0?Mint:White;
            Stroke(Here-X-Y,Here+X-Y,Sole,2);Stroke(Here-X+Y,Here+X+Y,Sole,2);
            Stroke(Here-X-Y,Here-X+Y,Sole,2);Stroke(Here+X-Y,Here+X+Y,Sole,2);
            if(!Found){Found=true;Anchor=Here;}
        }
        if(!Found&&View.Overhead()&&(Sample.HasGap||Sample.Disconnected)){
            const auto Range=[&](LumeCrossing::FPoint P){
                return std::hypot(P.X-Clip.Centre.X,P.Y-Clip.Centre.Y);
            };
            Found=Project(Range(Piece.A)>Range(Piece.B)?Piece.A:Piece.B,Anchor);
        }
        if(!Found)continue;
        int32 Side=Anchor.X>=Width*.5f?1:0;
        if(Used[Side]>=4)Side=1-Side;
        const float Y=SafeTop+5+Used[Side]++*(TagHeight+5);
        const float X=Side?Width-Margin-TagWidth:Margin;
        const FString Tag=Piece.Wear<0?FString::Printf(TEXT("Reed #%d"),Piece.Slot):
            FString::Printf(TEXT("#%d    %.1f%% worn"),Piece.Slot,Piece.Wear*100.);
        Stroke(Anchor,FVector2D(Side?X:X+TagWidth,Y+TagHeight*.5f),Gray,1);
        Box(X*K,Y*K,TagWidth,TagHeight,Navy);
        Fit(Tag,(X+TagWidth*.5f)*K,(Y+.13f*Small)*K,Small,TagWidth-12,White,.5f);
    }

    // Each strip has the same horizontal time axis. Positive samples only.
    // Shading and footing can overlap and neither stands in for the other.
    using FStep=LumeCrossing::FTrailPoint;
    struct FInterval {const TCHAR* Title;bool FStep::*Flag;FLinearColor Colour;};
    const FInterval Intervals[]={
        {TEXT("Shade"),&FStep::Shaded,White},{TEXT("Footing"),&FStep::Supported,Mint},
        {TEXT("Windward"),&FStep::Windward,Gold},{TEXT("Uncovered"),&FStep::Uncovered,Gray}
    };
    if(Trip.TrailCount){
        const int32 First=Trip.Trail[0].Tick;
        const float Span=(Width-2*Margin-3*14)/4.f;
        const float Unit=Span/(View.Tick()-First+1.f);
        for(int32 I=0;I<4;I++){
            const auto& Band=Intervals[I];
            const float X=Margin+(Span+14)*I;
            int32 Count=0;
            for(int32 J=0;J<Trip.TrailCount;){
                if(!(Trip.Trail[J].*Band.Flag)){++J;continue;}
                const int32 Begin=J++;
                while(J<Trip.TrailCount&&(Trip.Trail[J].*Band.Flag)&&Trip.Trail[J].Tick-Trip.Trail[J-1].Tick==1)++J;
                Count+=J-Begin;
                Box((X+Unit*(Trip.Trail[Begin].Tick-First))*K,(Strip+1.18f*Small)*K,Unit*(J-Begin),4,Band.Colour);
            }
            if(Count)Fit(FString::Printf(TEXT("%s   %d %s"),Band.Title,Count,Count==1?TEXT("tick"):TEXT("ticks")),
                X*K,Strip*K,Small*.91f,Span,Band.Colour);
        }
    }
    const auto Report=[&](const FTrip& Path,bool Other,float Y){
        const bool Matched=Other!=Copy;
        const auto Colour=Matched?Gold:Mint;
        const TCHAR* Status=View.AtEnd()?TEXT("Route unresolved"):TEXT("In view");
        if(!Path.Verified)Status=TEXT("No verified comparison");
        else switch(Path.Outcome){
        case FResult::AlongBank:Status=TEXT("Along the bank");break;
        case FResult::TurnedBack:Status=TEXT("Returned to the same bank");break;
        case FResult::Crossed:Status=Path.SupportedPassage()?TEXT("Crossed with continuous footing"):TEXT("Reached the other bank");break;
        case FResult::Interrupted:Status=TEXT("Record interrupted");break;
        case FResult::Dead:Status=TEXT("Traveller died");break;
        default:break;
        }
        const FString Caption=Path.OutcomeTick?FString::Printf(TEXT("%s   ·   %d"),Status,Path.OutcomeTick):FString(Status);
        Fit(FString::Printf(TEXT("%s    /    %s"),Matched?TEXT("Copy"):TEXT("Recorded"),*Caption),
            Margin*K,Y*K,Small,Width*.49f-Margin,Colour);
        const auto Amount=[](float Value){return Value>=0?FString::Printf(TEXT("%.4f"),Value):FString(TEXT("—"));};
        if(Path.Verified)Fit(FString::Printf(TEXT("Spent %s    ·    Shade saved %s"),*Amount(Path.Energy),*Amount(Path.Shade)),
            W-Margin*K,Y*K,Small,Width*.49f-Margin,Colour,1);
    };
    Report(Trip,false,Info);
    if(Clip.Matched)Report(Sample.Other(),true,Info+Small*1.44f);
    return;
}
