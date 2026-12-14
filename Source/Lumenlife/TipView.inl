// Full-screen study. The host retains its live camera and routes both the
// keyboard and the hit list to the same commands, even during verification.
if(A->Tips){
    using FTipKey=LumeTips::EKey;
    using FTipEdit=LumeTips::EEdit;
    using FTipPoint=LumeTips::FPoint;
    using FTipInk=LumeBlueprint::EInk;
    const auto& View=*A->Tips;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Returning())return;
    Box(0,0,W/K,H/K,Alpha(Panel,1));
    const float Wide=std::min(1680.f,W/K-76),X0=(W/K-Wide)*.5f,Y0=(H/K-810)*.5f;
    const float Size=View.Scale(),Small=17*Size,Large=29*Size;
    const auto Rect=[&](float X,float Y,float Span,float High,FLinearColor Ink){
        Box((X0+X)*K,(Y0+Y)*K,Span,High,Ink);
    };
    const auto Write=[&](const FString& S,float X,float Y,float Px,float Span,FLinearColor Ink,float Align=0.f){
        Fit(S,(X0+X)*K,(Y0+Y)*K,Px,Span,Ink,Align);
    };
    const auto Hit=[&](float X,float Y,float Span,float High,FKey Code){
        return Target((X0+X)*K,(Y0+Y)*K,Span,High,Code);
    };
    const auto Stroke=[&](FTipPoint P,FTipPoint Q,FTipInk Style,float Weight){
        const auto Ink=Style==FTipInk::Guide?Petrol:Style==FTipInk::Body?White:
            Style==FTipInk::Hand?Mint:Style==FTipInk::Reed?Gold:Style==FTipInk::Contact?White:
            Style==FTipInk::Edge?Navy:Gray;
        DrawLine((X0+P.X)*K,(Y0+P.Y)*K,(X0+Q.X)*K,(Y0+Q.Y)*K,Ink,std::max(1.f,Weight*K));
    };
    const auto Circle=[&](FTipPoint P,float R,FTipInk Style,float Weight){
        LumeBlueprint::Circle(P,R,Style,Weight,false,Stroke);
    };
    const auto Diamond=[&](FTipPoint P,float R,FTipInk Style){
        const FTipPoint L{P.X-R,P.Y},U{P.X,P.Y-R},Right{P.X+R,P.Y},D{P.X,P.Y+R};
        Stroke(L,U,Style,3);Stroke(U,Right,Style,3);Stroke(Right,D,Style,3);Stroke(D,L,Style,3);
    };
    const auto Control=[&](float X,float Span,FTipKey Key,FKey Code,const TCHAR* Caption){
        const bool On=View.Enabled(Key),Hot=On&&Hit(X,724,Span,62,Code);
        Rect(X,724,Span,62,Hot?Petrol:Navy);
        if(Hot)Rect(X,783,Span,3,Mint);
        Write(Caption,X+Span*.5f,755-.62f*Small,Small,Span-16,Hot?Mint:On?White:Gray,.5f);
    };
    const auto Head=[&](const FString& Title,const FString& Date,const FString& Scope){
        Write(Title,0,21,Large,Wide*.55f,White);
        Write(Date,Wide,21+Large*.3f,Small,Wide*.44f,Mint,1);
        Write(Scope,0,94,Small,Wide,Gold);
        Rect(0,149,Wide,2,Petrol);
    };
    if(!View.Active()||!View.Count()){
        const bool Loading=!View.Active();
        Write(TEXT("Happy Accidents"),Wide*.5f,265,Large,Wide,White,.5f);
        Write(Loading?TEXT("Checking the recorded family and turns…"):
            View.Interrupted()?TEXT("Recording interrupted. No verified comparison is available."):
            TEXT("No matching birth or turn in this recording."),Wide*.5f,364,Small,Wide,Gold,.5f);
        Control(Wide*.5f-158,316,FTipKey::Escape,EKeys::Escape,Loading?TEXT("Esc   Cancel"):TEXT("Esc   Return"));
        return;
    }
    Rect(0,702,Wide,2,Petrol);
    if(const auto* Birth=View.Birth()){
        const auto& Source=Birth->Parent;
        const auto& Child=Birth->Child;
        const auto Title=Birth->Edit==FTipEdit::Split?TEXT("A tip splits"):
            Birth->Edit==FTipEdit::Loss?TEXT("A tip is lost"):
            Birth->Edit==FTipEdit::Spread?TEXT("The spacing changes"):
            Birth->Edit==FTipEdit::Copy?TEXT("The tips stay the same"):TEXT("An edit is refused");
        Head(Title,FString::Printf(TEXT("Birth %d of %d    ·    Sea %u    ·    Era %d"),
            View.Index()+1,View.Count(),Birth->Sea.Seed,Birth->Sea.Era),
            FString::Printf(TEXT("Recorded family through tick %d    ·    Projected tips on a common body outline"),Birth->Through));
        const float Span=(Wide-24)*.5f;
        for(int Side=0;Side<2;++Side){
            const auto& M=Side?Child:Source;
            const float X=(Span+24)*Side,Mid=X+Span*.5f;
            const bool Pair=M.Key[1]!=0;
            Rect(X,171,Span,389,Side?Alpha(Petrol,.48f):Navy);
            Rect(X,171,Span,3,Side?Mint:Gray);
            Write(FString::Printf(TEXT("%s    ·    %s #%d"),Side?TEXT("Child"):TEXT("Parent"),
                *LumeName(M.Id,Birth->Sea.Seed),M.Id),X+20,184,Small*1.1f,Span*.62f-22,Side?Mint:White);
            const auto Date=M.Death?FString::Printf(TEXT("Died %d"),M.Death):
                M.Birth<0?FString(TEXT("Founder")):FString::Printf(TEXT("Born %d"),M.Birth);
            Write(Date,X+Span-20,188,Small,Span*.38f-24,M.Death?Gold:Gray,1);

            // A unit-radius schematic, oriented to the right. Only the
            // transverse offsets are measured here. The bar shows area.
            const float Y=353,R=100,BodyX=X+Span*.207f,End=BodyX+1.54f*R;
            const FTipPoint Root{BodyX+.52f*R,Y};
            Circle({BodyX,Y},R,FTipInk::Body,2.5f);
            Circle(Root,5,FTipInk::Body,2.5f);
            if(!View.Reduced){
                Stroke({BodyX-R+10,Y},{Root.X-9,Y},FTipInk::Guide,2);
                for(int I=-4;I<=4;I++)Stroke({End-5,Y+I*R/8},{End+5,Y+I*R/8},FTipInk::Prior,1);
            }
            for(int J=0;J<(Pair?2:1);++J){
                const float Offset=(J?1.f:-1.f)*M.Spread*R/8;
                const float Row=Y+(Pair?(J?44.f:-44.f)*(M.Spread<0?-1:1):0.f);
                const bool Partner=M.Key[J]!=Source.Key[0];
                const auto Mark=Partner?FTipInk::Reed:FTipInk::Hand;
                const FTipPoint Site{End,Y+Offset};
                Stroke(Root,Site,Mark,3);
                if(Partner)Diamond(Site,Pair&&!M.Spread?13.f:8.f,Mark);
                else Circle(Site,6,Mark,3);
                Stroke({Site.X+16,Site.Y},{End+48,Row},Mark,1.5f);
                Write(FString::Printf(TEXT("Tip %d    ·    %d%%"),M.Key[J],Pair?50:100),End+61,
                    Row-Small*.62f,Small,X+Span-End-75,Partner?Gold:Mint);
            }
            Rect(X+24,471,Span-48,7,M.Key[0]==Source.Key[0]?Mint:Gold);
            if(Pair){
                Rect(Mid-2,471,4,7,Navy);
                Rect(Mid+2,471,Span*.5f-26,7,Gold);
            }
            const auto Area=!Pair?FString(TEXT("One tip    ·    Full contact area")):!M.Spread?
                FString(TEXT("Two tips    ·    One shared site")):
                FString::Printf(TEXT("Half-spread    %+d/8 of a body radius"),M.Spread);
            Write(Area,Mid,496,Small,Span-42,White,.5f);
        }
        FString Change;
        if(Birth->Added())Change=FString::Printf(TEXT("Tip %d was copied as tip %d. %s"),Source.Key[0],Birth->Added(),
            Child.Spread?TEXT("Each gets half the area."):TEXT("Both still touch at one site."));
        else if(Birth->Lost())Change=FString::Printf(TEXT("Tip %d was lost. Tip %d now has the whole contact area."),Birth->Lost(),Child.Key[0]);
        else if(Birth->Edit==FTipEdit::Spread)Change=FString::Printf(
            TEXT("Tip %d moved up and tip %d moved down by 1/8 of a body radius."),
            Child.Key[Child.Spread<Source.Spread?1:0],Child.Key[Child.Spread<Source.Spread?0:1]);
        else if(Birth->Edit==FTipEdit::RefusedSplit)Change=Child.Spread==Source.Spread?
            TEXT("Split refused. This hand already has two tips."):
            TEXT("Split refused at two tips. The spacing still changed.");
        else if(Birth->Edit==FTipEdit::RefusedLoss)Change=TEXT("Loss refused. This hand needs at least one tip.");
        else Change=Child.Key[1]?FString(TEXT("Both tips kept their spacing and their shares of the area.")):
            FString::Printf(TEXT("Tip %d kept the whole contact area."),Child.Key[0]);
        Write(Change,0,584,Small*1.15f,Wide,White);
        const auto Note=View.Interrupted()?TEXT("The recording has a gap. Missing births are unknown."):
            Child.Death?TEXT("This child died. The diagram shows its projected birth form."):
            !View.Enabled(FTipKey::C)?TEXT("Family record only. No matched turn was verified."):
            TEXT("The family lived with one tip. Compare opens a separate test on copies.");
        Write(Note,0,646,Small,Wide,Gray);
        const float Unit=(Wide-32)/5;
        Control(0,Unit,FTipKey::Left,EKeys::Left,TEXT("←   Birth"));
        Control(Unit+8,Unit,FTipKey::Right,EKeys::Right,TEXT("→   Birth"));
        Control(2*(Unit+8),Unit,FTipKey::Tab,EKeys::Tab,View.NextEdit()<0?TEXT("Tab   Next birth"):TEXT("Tab   Next edit"));
        Control(3*(Unit+8),Unit,FTipKey::C,EKeys::C,TEXT("C   Compare"));
        Control(4*(Unit+8),Unit,FTipKey::Escape,EKeys::Escape,TEXT("Esc   Return"));
        return;
    }
#include "TipViewTurn.inl"
    return;
}
