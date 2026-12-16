// Own this frame's hit list. No live or interpolated positions enter a route.
if(A->Mapping()&&!A->Renewal&&!A->District){
    const auto& Reader=*A->Places->Reader;
    const auto& Book=Reader.Book;
    const auto& Choice=A->Places->Selection;
    const FLinearColor Ink(.003f,.012f,.026f),Dim(.023f,.068f,.091f),Sea(.007f,.035f,.056f),Sky(.47f,.77f,1.f);
    const float BaseX=W*.5f-660*K,BaseY=H*.5f-372*K;
    const auto XAt=[&](float X){return BaseX+K*X;};
    const auto YAt=[&](float Y){return BaseY+K*Y;};
    const auto Text=[&](const FString& S,float X,float Y,float Size,float Span,FLinearColor C,float Align=0.f){
        Fit(S,XAt(X),YAt(Y),Size,Span,C,Align);
    };
    const auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor C){
        Box(XAt(X),YAt(Y),Width,Height,C);
    };
    DrawRect(FLinearColor(.001f,.005f,.013f,.7f),0,0,W,H);
    Rect(0,0,1320,744,FLinearColor(.005f,.021f,.038f,.99f));
    Rect(0,0,1320,2,Mint);
    Text(TEXT("Places"),30,12,41,164,White);
    Text(FString::Printf(TEXT("World %u    /    %s    /    Era %d"),Book.Seed,
        Reader.Social?TEXT("Second Nature"):TEXT("Wild"),Book.Epoch),205,29,21,368,Mint);
    Button(TEXT("L   What survives"),XAt(582),YAt(18),178,EKeys::L);
    Button(TEXT("J   Journeys"),XAt(770),YAt(18),139,EKeys::J);
    Text(FString::Printf(TEXT("Paused at tick %d"),Book.Through),1127,29,19,208,Gray,1);
    Button(TEXT("Esc   Close"),XAt(1152),YAt(18),138,EKeys::Escape);

    if(Reader.Failed||!Book.Ready){
        Text(Reader.Failed?TEXT("This history could not be verified."):TEXT("Tracing recent journeys…"),
            660,314,33,1050,White,.5f);
        if(!Reader.Failed){
            const float Progress=float(Book.SeenThrough+1-Book.From)/(Book.Through+1-Book.From);
            Rect(410,385,500,4,Dim);
            if(Progress>0)Rect(410,385,500*Progress,4,Mint);
        }
        Text(TEXT("The world stays paused until you close Places."),660,416,21,820,Gray,.5f);
        return;
    }
    const FKey Tabs[]={EKeys::Q,EKeys::W,EKeys::E};
    const TCHAR* Names[]={TEXT("Q    Shelters"),TEXT("W    Feeding places"),TEXT("E    Crossings")};
    for(int32 I=0;I<3;I++)
        Button(FString::Printf(TEXT("%s   ·   %d"),Names[I],int32(Book.Pages[I].size())),XAt(30+I*222),YAt(77),214,Tabs[I],Choice.Tab==I);
    Text(FString::Printf(TEXT("Ticks %d – %d    /    16 per second"),Book.Start,Book.Through),
        1290,85,19,385,Gray,1);
    const auto& Indices=Book.Pages[Choice.Tab];
    const int32 Count=int32(Indices.size());
    const auto* Site=Choice.Current(Book);
    if(!Site){
        const TCHAR* Missing[]={TEXT("No guest has qualified at an unchanged shelter in this window."),
            TEXT("No food gain was observed in this window."),TEXT("No swimmer started walking in this window.")};
        Text(Missing[Choice.Tab],660,308,29,1190,White,.5f);
        Text(Book.Start==Book.Through?TEXT("Only one tick is available here. A visit needs an earlier observation."):
            TEXT("Choose another tab or let the world run a little longer."),660,375,23,1050,Gray,.5f);
        return;
    }

    const auto& Use=Site->Uses[Choice.Visit];
    const bool Shelter=Choice.Tab==0;
    Text(TEXT("PLACES   /   RETURNS FIRST"),31,141,17,287,Mint);
    for(int32 I=0;I<Choice.Rows&&Choice.Offset()+I<Count;I++){
        const int32 Index=Choice.Offset()+I;
        const auto& Spot=Book.Sites[Indices[Index]];
        const bool Chosen=Index==Choice.Index;
        // Rank by the best journey, but keep the selected frond and tick
        // aligned with the visit being inspected, including on later pages.
        const bool ShowVisit=Chosen&&Shelter&&(A->Places->History.Open||Choice.Visit!=Spot.Best);
        const auto& Highlight=ShowVisit?Use:Spot.Uses[Spot.Best];
        const float Y=175+I*73.f;
        const bool Hot=Target(XAt(30),YAt(Y),297,69,FWildlife::RowKey(I));
        Rect(30,Y,297,69,Chosen?Petrol:Hot?Dim:Ink);
        if(Chosen)Rect(30,Y,3,69,Mint);
        Text(FString::FromInt(I+1),47,Y+20,19,26,Chosen?Mint:Gray);
        const FString Title=Shelter?FString::Printf(TEXT("Frond #%d    ·    %d linked"),Highlight.Piece,int32(Spot.Pieces.size())):
            FString::Printf(TEXT("Near %.0f, %.0f"),Spot.Pin.X,Spot.Pin.Y);
        Text(Title,78,Y+7,20,234,White);
        if(ShowVisit)
            Text(FString::Printf(TEXT("Visit %d of %d    ·    tick %d"),Choice.Visit+1,int32(Spot.Uses.size()),Use.Tick),
                78,Y+37,17,234,Mint);
        else
            Text(FString::Printf(TEXT("%s    ·    tick %d"),Highlight.Returned?TEXT("Return"):TEXT("Visit"),
                Highlight.Returned?Spot.Uses[Highlight.Next].Tick:Highlight.Tick),
                78,Y+37,17,234,Highlight.Returned?Mint:Gray);
    }
    if(Count>Choice.Rows){
        Button(TEXT("PgUp    Back"),XAt(30),YAt(620),145,EKeys::PageUp);
        Button(TEXT("PgDn    More"),XAt(182),YAt(620),145,EKeys::PageDown);
    }
    Text(FString::Printf(TEXT("%d of %d    /    Up and down to browse"),Choice.Index+1,Count),31,684,18,296,Gray);
#include "PlaceHistory.inl"
    const auto& Journey=Choice.Trip;
    const auto& Path=Book.Tracks.find(Use.Id)->second;
    const auto& Plot=Choice.Plot;
    Text(FString::Printf(TEXT("%s #%d"),*LumeName(Use.Id,Book.Seed),Use.Id),351,130,30,310,White);
    Text(FString::Printf(TEXT("Visit %d of %d"),Choice.Visit+1,int32(Site->Uses.size())),950,140,19,270,Gray,1);

    Rect(350,175,600,388,Sea);
    using FPlacePoint=LumePlaces::FPoint;
    const auto Stroke=[&](FPlacePoint P,FPlacePoint Q,FLinearColor C,float Width){
        DrawLine(XAt(350+P.X),YAt(175+P.Y),XAt(350+Q.X),YAt(175+Q.Y),C,FMath::Max(1.f,K*Width));
    };
    const auto Ring=[&](FPlacePoint P,float Radius,FLinearColor C){
        FPlacePoint Last{P.X+Radius,P.Y};
        for(int32 I=1;I<=20;I++){
            const float Angle=UE_TWO_PI*I/20;
            const FPlacePoint End{P.X+Radius*FMath::Cos(Angle),P.Y+Radius*FMath::Sin(Angle)};
            Stroke(Last,End,C,2);Last=End;
        }
    };

    // Draw the shoreline as it was on this visit, using the sea's height grid.
    const int32 Level=Book.Levels[Use.Tick-Book.Start];
    if(Level<256){
        const auto Depth=[&](float X,float Y){
            const auto P=Plot.World(X,Y);
            return F.Elevation(P.X*10.,P.Y*10.)-Level;
        };
        for(int32 I=0;I<40;I++)for(int32 J=0;J<24;J++){
            const float X=I*15.f,Y=J*(388.f/24),Bottom=(J+1)*(388.f/24);
            const FPlacePoint Corner[]={{X,Y},{X+15,Y},{X+15,Bottom},{X,Bottom}};
            const float Z[]={Depth(X,Y),Depth(X+15,Y),Depth(X+15,Bottom),Depth(X,Bottom)};
            FPlacePoint FirstPoint{};
            bool Pending=false;
            for(int32 Edge=0;Edge<4;Edge++){
                const int32 NextEdge=(Edge+1)%4;
                if((Z[Edge]>0)==(Z[NextEdge]>0))continue;
                const float T=Z[Edge]/(Z[Edge]-Z[NextEdge]);
                const FPlacePoint Cut{FMath::Lerp(Corner[Edge].X,Corner[NextEdge].X,T),FMath::Lerp(Corner[Edge].Y,Corner[NextEdge].Y,T)};
                if(Pending)Stroke(FirstPoint,Cut,FLinearColor(.045f,.16f,.19f),1.5f);
                else FirstPoint=Cut;
                Pending=!Pending;
            }
        }
    }
    // Show the outside of the union of the 72-unit circles, even for a
    // shelter with multiple axes. Centres come from the selected episode.
    const auto Boundary=[&](FPlacePoint P){
        for(int32 I=0;I<72;I++){
            const float Angle=UE_TWO_PI*I/72;
            const auto Rim=[&](float Offset){
                return FPlacePoint{P.X+72*FMath::Cos(Angle+Offset),P.Y+72*FMath::Sin(Angle+Offset)};
            };
            if(Site->Distance2(Rim(.023f))>=71.99f*71.99f)
                Stroke(Plot.Project(Rim(0)),Plot.Project(Rim(.046f)),Alpha(Gray,.52f),1.3f);
        }
    };
    if(!Shelter){Boundary(Site->Pin);Ring(Plot.Project(Site->Pin),11,Sky);}
    for(const auto& Piece:Site->Pieces){
        Boundary(Piece.Centre);
        const float DX=Piece.Half*FMath::Cos(Piece.Angle),DY=Piece.Half*FMath::Sin(Piece.Angle);
        const auto P=Plot.Project({Piece.Centre.X-DX,Piece.Centre.Y-DY}),Q=Plot.Project({Piece.Centre.X+DX,Piece.Centre.Y+DY});
        Stroke(P,Q,Ink,9);
        Stroke(P,Q,Piece.Number==Use.Piece?White:Sky,4);
    }
    const auto SpotAt=[&](int32 Tick){return Plot.Project(Path.At(Tick));};
    for(int32 I=1;I<int32(Plot.Ticks.size());I++){
        const int32 Tick=Plot.Ticks[I];
        Stroke(SpotAt(Plot.Ticks[I-1]),SpotAt(Tick),Tick<=Journey.PeakTick?Gold:Mint,3.f);
    }
    // Follow the measured tangent near the middle of each leg. Omit an
    // arrow if that segment is too short or folds back through itself.
    const auto Direction=[&](int32 First,int32 Last,FLinearColor C){
        if(Last-First<16)return;
        const int32 Middle=First+(Last-First)/2;
        const auto P=SpotAt(Middle-4),Q=SpotAt(Middle+4),Tip=SpotAt(Middle);
        const float Length=std::sqrt(P.Squared(Q));
        if(Length<4)return;
        const float DX=(Q.X-P.X)/Length,DY=(Q.Y-P.Y)/Length;
        for(float Side:{-1.f,1.f})
            Stroke(Tip,{Tip.X-10*DX+6*Side*DY,Tip.Y-10*DY-6*Side*DX},C,3.f);
    };
    Direction(Use.Tick,Journey.PeakTick,Gold);
    Direction(Journey.PeakTick,Journey.End,Mint);
    if(Journey.Left)Ring(SpotAt(Journey.Left),6,White);
    if(Journey.Out)Ring(SpotAt(Journey.Out),7,Sky);
    if(Journey.PeakTick!=Use.Tick)Ring(SpotAt(Journey.PeakTick),5,Gold);
    const auto Start=SpotAt(Use.Tick);
    Rect(345+Start.X,170+Start.Y,10,10,Gold);
    Ring(SpotAt(Journey.End),8,Mint);
    Text(TEXT("From visit"),352,576,18,108,Gold);
    Text(TEXT("After farthest point"),465,576,18,216,Mint);
    Text(TEXT("Dashed edge   ·   72 units"),949,576,18,230,Gray,1);

    const auto Detail=[&](float Y,const TCHAR* Name,const FString& Value,FLinearColor C){
        Text(Name,975,Y,18,134,Gray);
        Text(Value,1288,Y,20,170,C,1);
    };
    const auto TickText=[](int32 T){return T?FString::FromInt(T):FString(TEXT("—"));};
    Text(Use.Returned?TEXT("Returned"):Use.Next>=0?TEXT("Used again"):Journey.Died?TEXT("Visitor died"):
        Site->Last<Book.Through?TEXT("Shelter changed"):TEXT("No return seen"),974,130,28,315,Use.Returned?Mint:White);
    const FString Kind=Shelter?FString::Printf(TEXT("Shade from #%d   ·   placed by %s #%d"),Use.Piece,*LumeName(Use.Maker,Book.Seed),Use.Maker):
        Choice.Tab==1?TEXT("Gained food within 48 units of this pin"):TEXT("Began walking within 48 units of this pin");
    Text(Kind,975,178,18,313,Gray);
    Detail(218,TEXT("Visit"),TickText(Use.Tick),Gold);
    Detail(254,TEXT("Beyond 72"),TickText(Journey.Left),White);
    Detail(290,Shelter?TEXT("Beyond 150"):TEXT("Beyond 300"),TickText(Journey.Out),Sky);
    Detail(326,Use.Returned?TEXT("Return"):Use.Next>=0?TEXT("Next use"):TEXT("Path ends"),TickText(Journey.End),Mint);
    Rect(974,366,315,1,Dim);
    Detail(382,TEXT("Farthest"),FString::Printf(TEXT("%.1f units"),Journey.Peak),White);
    Detail(418,TEXT("Travelled"),FString::Printf(TEXT("%.1f units"),Journey.Distance),White);
    Detail(454,TEXT("Duration"),FString::Printf(TEXT("%.2f s"),(Journey.End-Use.Tick)/16.),White);
    if(Site->Uses.size()>1){
        Button(TEXT("Left   Prev visit"),XAt(975),YAt(520),150,EKeys::Left);
        Button(TEXT("Right   Next visit"),XAt(1133),YAt(520),156,EKeys::Right);
    }else Text(TEXT("Only one recorded visit here"),975,529,18,308,Gray);
    Text(FString::Printf(TEXT("Location    %.1f, %.1f"),Site->Pin.X,Site->Pin.Y),975,576,18,310,Gray);
    Text(TEXT("A return needs a trip beyond 72 units and visits over 6 seconds apart."),350,608,17,629,Gray);
    const int32 N=int32(Journey.Presence.size());
    // One final tick may be narrower than a pixel on the five-minute strip.
    Text(FString::Printf(TEXT("Tick %d   ·   %s"),Site->Last,Journey.Presence.back()?TEXT("Lume nearby"):TEXT("No Lume nearby")),
        1289,608,17,289,Journey.Presence.back()?Mint:Gray,1);
    Text(FString::Printf(TEXT("Mint marks any Lume within 72   ·   ticks %d – %d"),Use.Tick,Site->Last),350,652,18,461,White);
    if(Journey.EmptyTicks){
        Text(FString::Printf(TEXT("Longest gap   %.2f s    /    %d – %d"),Journey.EmptyTicks/16.,Journey.EmptyFirst,
            Journey.EmptyFirst+Journey.EmptyTicks-1),1289,652,18,494,Gold,1);
    }else Text(TEXT("At least one nearby throughout"),1289,652,18,480,Gray,1);
    Rect(350,690,939,15,Dim);
    for(int32 I=0;I<N;){
        const int32 Begin=I;
        const bool Present=Journey.Presence[I]!=0;
        while(I<N&&bool(Journey.Presence[I])==Present)++I;
        if(Present)Rect(350+939.f*Begin/N,690,939.f*(I-Begin)/N,15,Mint);
    }
    return;
}
