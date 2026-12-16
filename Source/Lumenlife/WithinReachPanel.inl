// Draw only the isolated preview. The live HUD's frame and ledger can
// belong to an entirely different sea, even when the seed is the same.
if(A->Reach){
    using FReachKey=LumeReach::EKey;
    using FReachPage=LumeReach::EPage;
    const auto& Reach=*A->Reach;
    const auto& View=Reach.View;
    Target(0,0,W/K,H/K,EKeys::AnyKey);
    if(View.Current()==FReachPage::Returning)return;
    const float Size=Reach.Scale();
    if(!View.Active()){
        const float Left=W*.5f-330*K,Top=H*.5f-89*K;
        DrawRect(Alpha(Navy,.72f),0,0,W,H);
        Box(Left,Top,660,178,Panel);Box(Left,Top,660,2,Mint);
        Fit(TEXT("Finding the recorded pass…"),W*.5f,Top+30*K,26*Size,600,White,.5f);
        Button(TEXT("Esc   Cancel"),W*.5f-100*K,Top+108*K,200,EKeys::Escape);
        return;
    }
    const auto Facts=View.Facts();
    const bool Study=View.IsAttempt();
    const auto& Trial=Reach.Attempt;
    const auto Progress=Reach.Progress();
    const auto& Who=Study?Trial.Subject:Facts.Subject;
    const auto Name=[&](int32 Id){
        return FString::Printf(TEXT("%s #%d"),*LumeName(Id,View.Sea().Seed),Id);
    };
    const bool AtPass=Facts.HasOutline()&&Facts.Tick==View.Tick();
    const bool Inspect=View.Current()==FReachPage::Reed;
    const bool Trace=AtPass&&View.Outline()&&Reach.HasScene()&&Reach.CanTrace();
    const float Small=17*Size,Large=23*Size;
    const bool Clean=View.CleanView();
    const auto DrawEvidence=[&](){
    EdgeWash(false,(Study?178:144)*Size);
    Fit(FString::Printf(TEXT("%s    /    %s    /    WORLD %u"),
        Study?(Reach.Archived?TEXT("STUDY"):TEXT("ATTEMPTS")):
        Reach.Archived?TEXT("ARCHIVE"):TEXT("RECORDED"),
        View.Sea().Rules==LL_RULE_WORKING_SHORE_V2?TEXT("BODY STUDY"):TEXT("WORKING SHORE"),View.Sea().Seed),
        30*K,18*K,Small,W*.56f/K-40,Mint);
    Fit(FString::Printf(TEXT("Tick %d    ·    %s    ·    %s"),View.Tick(),
        View.Running()?TEXT("Playing"):TEXT("Paused"),View.QuarterSpeed()?TEXT("¼×"):TEXT("1×")),
        W-30*K,18*K,Small,W*.44f/K-40,White,1);
    const FString Title=Facts.HasOutline()?FString::Printf(TEXT("%s    ·    Reed #%d    ·    Pair %d    ·    Light #%d"),
        *Name(Who.Holder.Id),Who.Piece,Who.Pair,Who.Light):FString(TEXT("Within Reach"));
    const TCHAR* Fixed=nullptr;
    switch(Facts.Reach){
    case LumeReach::EReach::Gained:Fixed=TEXT("Fixed reach    Out → In");break;
    case LumeReach::EReach::Lost:Fixed=TEXT("Fixed reach    In → Out");break;
    case LumeReach::EReach::Both:Fixed=TEXT("Fixed reach    In both positions");break;
    case LumeReach::EReach::Neither:Fixed=TEXT("Fixed reach    Outside both");break;
    default:break;
    }
    const float RowY=(22+Small*1.3f)*K;
    if(Study){
        using EGripState=LumeReach::EPossession;
        const auto Possession=[&](EGripState State){
            switch(State){
            case EGripState::Unavailable:return FString(TEXT("No reed in reach"));
            case EGripState::Held:return FString::Printf(TEXT("Holding reed #%d"),Who.Piece);
            case EGripState::Loose:return FString::Printf(TEXT("Reed #%d loose"),Who.Piece);
            case EGripState::Other:return FString(TEXT("Held by another Lume"));
            default:return FString(TEXT("Grip unrecorded"));
            }
        };
        const float Side=144*Size,Middle=139*Size,Tall=FMath::Max(40.f,31*Size);
        const float Left=W-(30+Side*2+Middle)*K;
        const auto Change=[&](bool Next){
            const bool Enabled=Reach.Enabled(Next?FReachKey::PageDown:FReachKey::PageUp);
            const float X=Left+(Next?(Side+Middle)*K:0);
            const bool Hot=Enabled&&Target(X,RowY,Side,Tall,Next?EKeys::PageDown:EKeys::PageUp);
            Box(X,RowY,Side,Tall,Hot?Petrol:Navy);
            Fit(Next?TEXT("Next"):TEXT("Previous"),X+Side*K*.5f,RowY+(Tall-Small*1.22f)*K*.5f,
                Small,Side-10,Enabled?Mint:Gray,.5f);
        };
        Change(false);Change(true);
        Fit(FString::Printf(TEXT("Attempt %d / %d"),Trial.Index+1,Trial.Count),Left+(Side+Middle*.5f)*K,
            RowY+(Tall-Small*1.22f)*K*.5f,Small,Middle-8,White,.5f);
        Fit(FString::Printf(TEXT("%s    ·    Light #%d"),*Name(Who.Holder.Id),Who.Light),
            30*K,RowY,Large,Left/K-50,White);
        const TCHAR* Medium=TEXT("Habitat unrecorded");
        switch(Trial.Medium){
        case LumeReach::EMedium::Deep:Medium=TEXT("Deep water");break;
        case LumeReach::EMedium::Shallows:Medium=TEXT("Shallows");break;
        case LumeReach::EMedium::Coast:Medium=TEXT("Green coast");break;
        case LumeReach::EMedium::Upland:Medium=TEXT("Dry uplands");break;
        default:break;
        }
        const FString Gap=!Trial.HasGap?FString(TEXT("Gap unrecorded")):Trial.Gap==0?
            FString(TEXT("At the feeding boundary")):FString::Printf(TEXT("%.2f units %s reach"),
                std::abs(Trial.Gap),Trial.Gap<0?TEXT("inside"):TEXT("outside"));
        Fit(FString::Printf(TEXT("Start    %s    ·    %s    ·    %s"),*Gap,Medium,*Possession(Trial.Start)),
            30*K,RowY+(Tall+4)*K,Small,W/K-60,Gold);
    }else Fit(Title,30*K,RowY,Large,Fixed?W*.65f/K-40:W/K-60,White);
    if(Fixed)Fit(Fixed,W-30*K,RowY+4*K,Small,W*.35f/K-40,Gold,1);

    // Both strokes are projected by the actual camera. Never substitute the
    // previous frame for the beginning of the haul, or draw a consumed light.
    if(Inspect&&Reach.HasScene()){
        const auto& Scene=Reach.Scene;
        const auto Project=[&](LumeReach::FPoint P,float Z,FVector2D& Out){
            return PC->ProjectWorldLocationToScreen(FVector(10.*P.X,10.*P.Y,10.*Z),Out);
        };
        const auto Line=[&](FVector2D U,FVector2D V,FLinearColor Ink,float Width){
            DrawLine(float(U.X),float(U.Y),float(V.X),float(V.Y),Ink,FMath::Max(1.f,Width*K));
        };
        const auto Outline=[&](const LumeReach::FPose& Pose,const LumeReach::FHeights& Z,bool Earlier){
            FVector2D Light;
            if(!Project(Pose.Light,Z.Light,Light))return;
            const FLinearColor Ink=Earlier?Gold:Mint;
            const double Radius=(Earlier?18.:12.)*K;
            const auto Rim=[&](int32 I){
                const double Angle=UE_TWO_PI*I/24.;
                return Light+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
            };
            for(int32 I=0;I<24;I+=Earlier?2:1){
                Line(Rim(I),Rim(I+1),Navy,4);Line(Rim(I),Rim(I+1),Ink,2);
            }
            if(Study&&!Who.Piece)return;
            FVector2D Start,Finish;
            if(!Project(Pose.A,Z.A,Start)||!Project(Pose.B,Z.B,Finish))return;
            const FVector2D Delta=Finish-Start;
            const double Length=Delta.Size();
            if(Length<1.)return;
            const FVector2D Cross=FVector2D(-Delta.Y,Delta.X)*(6.*K/Length);
            for(const auto& Tip:{Start,Finish})Line(Tip-Cross,Tip+Cross,Ink,2);
            if(Trace){
                const int32 Parts=Earlier?FMath::Clamp(FMath::CeilToInt(Length/(16.*K)),4,80):1;
                for(int32 I=0;I<Parts;I++){
                    const auto U=Start+Delta*(double(I)/Parts),V=Start+Delta*((I+(Earlier?.55:1.))/Parts);
                    Line(U,V,Navy,4);Line(U,V,Ink,1.8f);
                }
            }
            if(Earlier)return;
            FVector2D Grip;
            if(!Scene.LeadIn&&Project(Pose.Grip,Z.Grip,Grip)){
                const FVector2D DX(8*K,0),DY(0,8*K);
                for(const auto& U:{Grip-DX,Grip+DX})for(const auto& V:{Grip-DY,Grip+DY}){
                    Line(U,V,Navy,4);Line(U,V,White,2);
                }
            }
            if(!AtPass||!Reach.CanTrace())return;
            // Pick a narrow strip along the actual reed, even on a diagonal.
            const int32 Steps=FMath::Clamp(FMath::CeilToInt(Length/(14.*K)),1,100);
            for(int32 I=0;I<=Steps;I++){
                const auto At=Start+Delta*(double(I)/Steps);
                Target(float(At.X)-15*K,float(At.Y)-15*K,30,30,EKeys::B);
            }
        };
        if(Trace)Outline(Facts.Before,Reach.BeforeZ,true);
        Outline(Scene.Current.Pose,Scene.Z,false);
    }

    if(!Inspect){
        const bool Family=View.Current()==FReachPage::Family;
        const float Span=385+135*(Size-1),Tall=163*Size;
        const float Left=W-(Span+28)*K,Top=(72+56*Size)*K;
        Box(Left,Top,Span,Tall,Panel);Box(Left,Top,Span,2,Mint);
        const auto Row=[&](int32 I,const FString& Text,FLinearColor Ink){
            Fit(Text,Left+20*K,Top+(12+I*35)*K*Size,Small,Span-40,Ink);
        };
        if(Family){
            Row(0,Study?TEXT("FAMILY    /    SELECTED LUME"):TEXT("FAMILY    /    HOLDER"),Mint);
            Row(1,Name(Who.Holder.Id),White);
            Row(2,Reach.Generation>0?FString::Printf(TEXT("Generation %d"),Reach.Generation):
                FString(TEXT("Generation unavailable")),Gray);
            Row(3,Reach.Parent>0?FString::Printf(TEXT("Parent    %s"),*Name(Reach.Parent)):
                FString(TEXT("No recorded parent")),White);
        }else if(Study){
            Row(0,TEXT("PLACES    /    START"),Mint);
            Row(1,FString::Printf(TEXT("Light #%d    ·    Tick %d"),Who.Light,Trial.First-1),White);
            Row(2,TEXT("Starting position of the light"),Gray);
            Row(3,Trial.HasStartLight?FString::Printf(TEXT("X   %.2f      Y   %.2f"),Trial.StartLight.X,Trial.StartLight.Y):
                FString(TEXT("Position unavailable")),White);
        }else{
            const bool Marked=Reach.HasContact&&Reach.Contact.Finite()&&Facts.Pass==LumeReach::EPass::Displaced;
            const auto Spot=Marked?Reach.Contact:Facts.Before.Light;
            Row(0,TEXT("PLACES    /    THIS PASS"),Mint);
            Row(1,FString::Printf(TEXT("Reed #%d    ·    Tick %d"),Who.Piece,Facts.Tick),White);
            Row(2,Marked?TEXT("Contact point on the reed"):TEXT("Light before the pass"),Gray);
            Row(3,FString::Printf(TEXT("X   %.2f      Y   %.2f"),Spot.X,Spot.Y),White);
        }
    }

    };
    if(!Clean)DrawEvidence();
    LumeReach::FControls Controls;
    Controls.PanelKeys(Reach.CanSwitch,Clean);
    if(!Controls.Layout(W/K,H/K,Small,[&](const wchar_t* S,double Px){return TextWidth(FString(S),float(Px));})){
        Button(TEXT("Esc   Back"),W-214*K,H-64*K,184,EKeys::Escape);
        return;
    }
    const auto DrawCaption=[&](){
    const float Dock=float(Controls.Buttons[0].Y);
    EdgeWash(true,H/K-Dock+140*Size);
    FString Main=TEXT("Watch the reed and the light.");
    FString Detail=TEXT("Step one tick or press Space to play.");
    if(Study){
        if(View.Tick()<Trial.First){
            Main=TEXT("Watch what happens to this light.");
            Detail=TEXT("Step one tick or press Space to play.");
        }else{
            using EGripState=LumeReach::EPossession;
            switch(Progress.Possession){
            case EGripState::Held:Main=Who.Piece?FString::Printf(TEXT("%s holds reed #%d."),*Name(Who.Holder.Id),Who.Piece):
                FString(TEXT("The Lume is carrying a reed."));break;
            case EGripState::Loose:Main=Who.Piece?FString::Printf(TEXT("Reed #%d is loose."),Who.Piece):
                FString(TEXT("A free reed is in reach."));break;
            case EGripState::Other:Main=TEXT("Possession has changed.");break;
            case EGripState::Unavailable:Main=FString::Printf(TEXT("%s has no reed in reach."),*Name(Who.Holder.Id));break;
            default:Main=TEXT("The grip was not recorded.");break;
            }
            if(Trace)Main=TEXT("Dashed marks show the start of this pass.");
            if(View.AtEnd())Main=TEXT("The recording ends here. The outcome is unknown.");
            switch(Facts.End){
            case LumeReach::EEnd::Eaten:
                Main=FString::Printf(TEXT("%s%s ate the light at tick %d and absorbed %.2f energy."),
                    Facts.HolderAte()&&Progress.ReleaseTick&&Progress.ReleaseTick<Facts.EndTick?TEXT("After release, "):TEXT(""),
                    *Name(Facts.Eater.Id),Facts.EndTick,Facts.Absorbed);break;
            case LumeReach::EEnd::Expired:Main=TEXT("The light expired before anyone ate it.");break;
            case LumeReach::EEnd::Uneaten:Main=TEXT("No one ate this light in six seconds.");break;
            case LumeReach::EEnd::Ambiguous:Main=TEXT("The trace was interrupted. The outcome is uncertain.");break;
            default:break;
            }
            const FString Motion=!Progress.HasMotion?FString(TEXT("Motion unrecorded")):
                !Progress.Pushes?FString(TEXT("No push")):FString::Printf(TEXT("%d %s   ·   %.2f units total"),
                    Progress.Pushes,Progress.Pushes==1?TEXT("push"):TEXT("pushes"),Progress.Moved);
            const FString Effort=Progress.HasEffort?
                FString::Printf(TEXT("Grip %.4f   ·   Carry %.4f energy through %d"),Progress.Grip,Progress.Carry,Progress.Through):
                FString(TEXT("Effort unrecorded"));
            Detail=FString::Printf(TEXT("%s      /      %s"),*Motion,*Effort);
        }
    }else if(Facts.HasOutline()){
        const double DX=Facts.After.Light.X-double(Facts.Before.Light.X);
        const double DY=Facts.After.Light.Y-double(Facts.Before.Light.Y);
        if(Facts.Pass==LumeReach::EPass::NearMiss)Main=TEXT("The reed passed close. The light stayed in place.");
        else Main=FString::Printf(TEXT("The reed moved the light %.2f units."),FMath::Sqrt(DX*DX+DY*DY));
        Detail=Trace?TEXT("Dashed marks show the earlier positions. Solid marks show the new ones."):
            AtPass?TEXT("Click the reed or press B to trace the pass."):TEXT("B returns to the pass.");
        switch(Facts.End){
        case LumeReach::EEnd::Eaten:
            Main=FString::Printf(TEXT("%s ate the light at tick %d and absorbed %.2f energy."),
                *Name(Facts.Eater.Id),Facts.EndTick,Facts.Absorbed);break;
        case LumeReach::EEnd::Expired:Main=TEXT("The light expired before anyone ate it.");break;
        case LumeReach::EEnd::Uneaten:Main=TEXT("No one ate this light in the next six seconds.");break;
        case LumeReach::EEnd::Ambiguous:Main=TEXT("Another movement interrupted the trace.");break;
        default:break;
        }
        if(Facts.Reach==LumeReach::EReach::Gained)Detail=TEXT("Next feed, same mouth position    ·    Only the moved light was in reach.");
        if(Facts.Reach==LumeReach::EReach::Lost)Detail=TEXT("Next feed, same mouth position    ·    Only the original position was in reach.");
        if(Reach.ShowOffMeal())Detail=FString::Printf(TEXT("Without this push, %s ate the light at tick %d."),
            *Name(Reach.OffEater),Reach.OffMealTick);
        if(Reach.ShowOffUneaten())Detail=TEXT("Without this push, no one ate the light in six seconds.");
    }
    Fit(Main,W*.5f,(Dock-10-51*Size)*K,Large,W/K-66,White,.5f);
    Fit(Detail,W*.5f,(Dock-10-22*Size)*K,Small,W/K-66,Mint,.5f);
    };
    if(!Clean)DrawCaption();
    else if(!View.Running()){
        Fit(FString::Printf(TEXT("%s    /    WORLD %u"),Reach.Archived?TEXT("ARCHIVE"):TEXT("RECORDED"),
            View.Sea().Seed),30*K,18*K,Small,W/K-60,Mint);
    }

    const auto Bind=[](FReachKey Key){
        switch(Key){
        case FReachKey::Left:return EKeys::Left;
        case FReachKey::Right:return EKeys::Right;
        case FReachKey::Space:return EKeys::SpaceBar;
        case FReachKey::One:return EKeys::One;
        case FReachKey::Two:return EKeys::Two;
        case FReachKey::B:return EKeys::B;
        case FReachKey::V:return EKeys::V;
        case FReachKey::Tab:return EKeys::Tab;
        case FReachKey::F5:return EKeys::F5;
        case FReachKey::F7:return EKeys::F7;
        case FReachKey::Escape:return EKeys::Escape;
#if defined(WITH_ENGINE) && WITH_ENGINE
        case FReachKey::Evidence:return EKeys::H;
#endif
        default:return EKeys::Invalid;
        }
    };
    // The preview supplies a key followed by the action. Keep its measured
    // hit rectangles while displaying only the action in the study.
    const auto ActionText=[](const TCHAR* KeyAndAction){
        const TCHAR* Word=KeyAndAction;
        while(*Word&&*Word!=' ')++Word;
        while(*Word==' ')++Word;
        return *Word?Word:KeyAndAction;
    };
    for(const auto& Cell:Controls.Buttons){
        if(!Cell.Label)continue;
        const auto Key=Cell.Key;
        const bool Enabled=Reach.Enabled(Key);
        const bool On=(Key==FReachKey::Space&&View.Running())||(Key==FReachKey::B&&Trace)||
            (Key==FReachKey::V&&View.Overhead())||(Key==FReachKey::One&&View.QuarterSpeed())||
            (Key==FReachKey::Two&&!View.QuarterSpeed())||(Key==FReachKey::F5&&View.Current()==FReachPage::Family)||
            (Key==FReachKey::F7&&View.Current()==FReachPage::Places);
        const float X=float(Cell.X)*K,Y=float(Cell.Y)*K,Span=float(Cell.Width),Tall=float(Controls.Height);
        const auto Bound=Bind(Key);
        const bool Hot=Enabled&&Bound!=EKeys::Invalid&&Target(X,Y,Span,Tall,Bound);
        Box(X,Y,Span,Tall,Hot||On?Petrol:Alpha(Navy,.85f));
        if(On||Hot)Box(X,Y+(Tall-2)*K,Span,2,Mint);
        if(Key==FReachKey::Evidence){
            const float Hint=Small*1.22f;
            const float Top=Y+(Tall-Hint)*K*.5f;
            const float Right=X+(Span-Hint-6)*K;
            Box(Right,Top,Hint,Hint,Petrol);
            Fit(TEXT("H"),Right+Hint*K*.5f,Top,Small,Hint,Mint,.5f);
            Fit(Clean?TEXT("Show evidence"):TEXT("Hide evidence"),X+7*K,Top,Small,Span-Hint-18,White);
            continue;
        }
        const TCHAR* Caption=Study&&View.AtEnd()&&Key==FReachKey::Space?TEXT("Replay"):
            Key==FReachKey::Left?TEXT("−1 tick"):Key==FReachKey::Right?TEXT("+1 tick"):
            ActionText(On&&Cell.Alternate?Cell.Alternate:Cell.Label);
        Fit(Caption,X+Span*K*.5f,Y+(Tall-Small*1.22f)*K*.5f,
            Small,Span-8,Hot||On?Mint:Enabled?White:Gray,.5f);
    }
    return;
}
