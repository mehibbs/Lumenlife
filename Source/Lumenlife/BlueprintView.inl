// This surface never consults the live actor or ledger. Hits use the
// same keys as the keyboard route, including cancellation during loading.
if(A->Blueprint){
    using FBlueKey=LumeBlueprint::EKey;
    using FBluePoint=LumeBlueprint::FPoint;
    using FBlueInk=LumeBlueprint::EInk;
    using FBlueResult=LumeBlueprint::EResult;
    const auto& View=*A->Blueprint;
    const float Width=W/K,Height=H/K,Pad=22,Size=View.Scale();
    const float Small=17*Size,Large=27*Size,Line=1.27f*Small;
    Target(0,0,Width,Height,EKeys::AnyKey);
    if(View.Returning())return;
    const auto Rect=[&](float X,float Y,float Span,float High,FLinearColor Ink){
        Box(K*X,K*Y,Span,High,Ink);
    };
    const auto Write=[&](const FString& S,float X,float Y,float Px,float Span,FLinearColor Ink,float Align=0.f){
        Fit(S,K*X,K*Y,Px,Span,Ink,Align);
    };
    const auto Stroke=[&](FBluePoint P,FBluePoint Q,FBlueInk Ink,float Thick){
        const auto Colour=Ink==FBlueInk::Guide?GripGuide:Ink==FBlueInk::Body?White:
            Ink==FBlueInk::Hand?Mint:Ink==FBlueInk::Reed?Gold:Ink==FBlueInk::Contact?White:
            Ink==FBlueInk::Edge?ReedBand:Gray;
        DrawLine(P.X*K,P.Y*K,Q.X*K,Q.Y*K,Colour,std::max(1.f,Thick*K));
    };
    if(!View.Active()){
        const float X=Width*.5f,Y=Height*.5f;
        Rect(0,0,Width,Height,Navy);
        Rect(X-390,Y-104,780,208,Panel);
        Write(TEXT("Reading the family…"),X,Y-82,Large,724,White,.5f);
        const bool Hot=Target((X-145)*K,(Y+12)*K,290,68,EKeys::Escape);
        Rect(X-145,Y+12,290,68,Hot?Petrol:Navy);
        Write(TEXT("Esc   Cancel"),X,Y+46-Line*.5f,Small,266,Mint,.5f);
        return;
    }
    const auto Family=View.Family();
    const auto Name=[&](int Id){return LumeName(Id,View.Sea().Seed);};
    const auto Identity=[&](int Id){return FString::Printf(TEXT("%s #%d"),*Name(Id),Id);};
    const auto Date=FString::Printf(TEXT("Sea %u    ·    Era %d    ·    Tick %d"),View.Sea().Seed,View.Sea().Era,View.Tick());
    const auto Event=View.Grip(),Free=View.Attempt(),Test=View.Measurement();
    const bool Bodies=View.Bodies(),Copy=View.Comparing(),Growth=View.Growing();
    const bool Forms=View.Endless(),Neutral=Forms&&View.Instruction(0).units!=0;
    const auto GrowthTitle=View.Sea().Rules==LL_RULE_TASTE?
        TEXT("Two lights   /   Experiment"):TEXT("Endless Forms   /   Experiment");
    const auto GrowthKey=Growth?TEXT("G  Original"):Neutral?TEXT("G  Neutral"):TEXT("G  Growth");
    struct FBlueButton {FBlueKey Key;FKey Code;FString Caption;float Span=0;bool On=false;};
    FBlueButton Keys[12]{};
    int Count=0;
    const auto Add=[&](FBlueKey Key,FKey Code,const FString& Caption,bool On=false){
        Keys[Count++]={Key,Code,Caption,std::max(85.f,TextWidth(Caption,Small)+Small*1.3f),On};
    };
    if(Family.Count){
        if(Bodies){
            const FKey Pick[]={EKeys::One,EKeys::Two,EKeys::Three};
            for(int I=0;I<Family.Count;I++){
                Add(FBlueKey(int(FBlueKey::One)+I),Pick[I],
                    FString::Printf(TEXT("%d  %s"),I+1,*Name(Family.Members[I].Id)));
            }
            Add(FBlueKey::M,EKeys::M,View.Matched()?TEXT("M  Actual ages"):TEXT("M  Match stage"),View.Matched());
            if(Forms)Add(FBlueKey::G,EKeys::G,GrowthKey,Growth);
        }else{
            Add(FBlueKey::Left,EKeys::Left,TEXT("←  Tick"));
            Add(FBlueKey::Right,EKeys::Right,TEXT("→  Tick"));
            Add(FBlueKey::Space,EKeys::SpaceBar,View.Running()?TEXT("Space  Pause"):TEXT("Space  Play"),View.Running());
        }
        if(!View.RecordOnly()){
            Add(FBlueKey::J,EKeys::J,TEXT("J  Young"));
            Add(FBlueKey::A,EKeys::A,TEXT("A  Adult"));
            if(!Bodies){
                Add(FBlueKey::R,EKeys::R,TEXT("R  Release"));
                Add(FBlueKey::C,EKeys::C,Copy&&!Growth?TEXT("C  Original"):TEXT("C  Reach"),Copy&&!Growth);
                Add(FBlueKey::G,EKeys::G,GrowthKey,Growth);
                Add(FBlueKey::V,EKeys::V,View.Overhead()?TEXT("V  Close"):TEXT("V  Above"),View.Overhead());
            }
            Add(FBlueKey::B,EKeys::B,Bodies?TEXT("B  Replay"):TEXT("B  Bodies"));
        }
        if(View.Enabled(FBlueKey::Tab))Add(FBlueKey::Tab,EKeys::Tab,TEXT("Tab  Family"));
    }
    if(View.Enabled(FBlueKey::I))Add(FBlueKey::I,EKeys::I,TEXT("I  Inheritance"));
    Add(FBlueKey::Escape,EKeys::Escape,TEXT("Esc  Return"));
    const float Gap=5,High=std::max(45.f,1.64f*Small);
    float Total=0;
    for(int I=0;I<Count;I++)Total+=Keys[I].Span+Gap;
    const bool Wrap=Total-Gap>Width-2*Pad;
    const int Break=Wrap?(Count+1)/2:Count;
    const float Dock=Height-14-High-(Wrap?High+Gap:0);
    Rect(0,Dock-10,Width,Height-Dock+10,Panel);
    for(int Row=0;Row<=int(Wrap);Row++){
        const int Begin=Row?Break:0,End=Row?Count:Break;
        float Length=0;
        for(int I=Begin;I<End;I++)Length+=Keys[I].Span;
        const float Spaces=Gap*(End-Begin-1);
        const float Factor=std::min(1.f,(Width-2*Pad-Spaces)/Length);
        float X=(Width-Factor*Length-Spaces)*.5f;
        const float Y=Dock+Row*(High+Gap);
        for(int I=Begin;I<End;I++){
            const auto& D=Keys[I];
            const float Span=D.Span*Factor;
            const bool Enabled=View.Enabled(D.Key);
            const bool Hot=Enabled&&Target(X*K,Y*K,Span,High,D.Code);
            Rect(X,Y,Span,High,Hot||D.On?Petrol:Navy);
            if(Hot||D.On)Rect(X,Y+High-2,Span,2,Mint);
            Write(D.Caption,X+Span*.5f,Y+(High-Line)*.5f,Small,Span-8,Hot||D.On?Mint:Enabled?White:Gray,.5f);
            X+=Span+Gap;
        }
    }

    if(Bodies){
        Rect(0,0,Width,Dock-10,Panel);
        Write(Forms?GrowthTitle:TEXT("The Living Blueprint"),
            Pad,14,Forms?.83f*Large:Large,Width*.52f,White);
        Write(Date,Width-Pad,17,Small,Width*.45f,Mint,1);
        if(!Family.Count){
            Write(TEXT("No verified life at this date"),Width*.5f,Dock*.44f,Large,Width-2*Pad,White,.5f);
            Write(TEXT("Return to Family to choose another Lume."),Width*.5f,Dock*.44f+Large*1.3f,Small,Width-2*Pad,Gray,.5f);
            return;
        }
        const bool Match=View.Matched();
        const float Sub=16+1.2f*Large,Top=Sub+Line+15,Base=Dock-30-Line;
        const float Span=std::min(610.f,(Width-2*Pad-28)/3);
        const float Left=(Width-Span*Family.Count-14*(Family.Count-1))*.5f;
        const auto Heading=Forms&&Growth?
            FString::Printf(TEXT("%s   ·   %s   ·   %s"),Match?TEXT("Matched stage"):TEXT("Actual ages"),
                *Name(View.Id()),Neutral?TEXT("Neutral copy, 0/32"):TEXT("Constructed copy, +4/32")):Match?
            FString::Printf(TEXT("Modelled at %s’s growth stage    ·    Ages stay as recorded"),*Name(View.Id())):
            Forms?FString(TEXT("Actual ages   ·   The line shows extension. The ring at its tip marks pickup width.")):
                FString(TEXT("Actual ages    ·    Outlines show body radius and free reach"));
        Write(Heading,Pad,Sub,Small,Width-2*Pad,Match||Growth?Gold:Mint);
        for(int I=0;I<Family.Count;I++){
            const auto& M=Family.Members[I];
            const float X=Left+I*(Span+14),Mid=X+Span*.5f,Room=Span-30;
            const FKey Pick[]={EKeys::One,EKeys::Two,EKeys::Three};
            const bool Hot=Target(X*K,Top*K,Span,Base-Top-10,Pick[I]);
            Rect(X,Top,Span,Base-Top-10,Hot?Petrol:Alpha(Petrol,I?.28f:.55f));
            Rect(X,Top,Span,3,I?Gray:Mint);
            const auto Role=I==0?TEXT("Selected"):I==1?TEXT("Parent"):TEXT("Grandparent");
            const auto Birth=View.Instruction(I);
            const float First=Top+17+(Forms?Line:Line+Large*1.07f),Last=Base-19-Line*4;
            if(Forms){
                Write(FString::Printf(TEXT("%s    ·    %s"),*Identity(M.Id),Role),
                    Mid,Top+10,Small*1.1f,Room,I?White:Mint,.5f);
                const bool Swapped=I==0&&Growth;
                const auto Original=View.Shape(I,Swapped&&Match);
                const auto Shown=View.Shape(I,Match,Swapped?FBlueKey::G:FBlueKey::None);
                const auto Source=Birth.operation==LL_BLUEPRINT_FOUNDER?FString(TEXT("Founder   ·   0/32")):
                    Birth.operation==LL_BLUEPRINT_CHANGE?
                        FString::Printf(TEXT("From #%d   %+d/32 to %+d/32"),Birth.parent,Birth.inherited,Birth.units):
                        FString::Printf(TEXT("Copied %+d/32 from #%d"),Birth.units,Birth.parent);
                Write(Source,Mid,First,Small,Room,Birth.operation==LL_BLUEPRINT_CHANGE?Gold:Mint,.5f);
                LumeBlueprint::HandDiagram(Original,Shown,Swapped||Match,{Mid,(First+Last)*.5f},
                    Room,Last-First-2*Line,Stroke);
                Write(FString::Printf(TEXT("Length %.3f   ·   Width %.3f"),Shown.Extension,Shown.Width()),
                    Mid,Last-Line,Small,Room,Swapped||Match?Gold:White,.5f);
            }else{
                Write(FString::Printf(TEXT("%s    ·    %d pairs"),Role,M.Pairs),Mid,Top+11,Small,Room,Gray,.5f);
                Write(Identity(M.Id),Mid,Top+12+Line,Large*.89f,Room,I?White:Mint,.5f);
                const float Extent=std::min((Last-First)*.5f-5,Span*.23f);
                LumeBlueprint::GrowthDiagram(Family,I,Match,{Mid-Extent*.16f,(First+Last)*.5f},Extent,Stroke);
            }
            const auto Age=FString::Printf(TEXT("%s %.2f s  ·  %.1f%% grown"),M.Death?TEXT("Final"):TEXT("Age"),
                M.AgeTicks/16.,100.*Family.Stage(I,Match));
            Write(Age,Mid,Last,Small,Room,Match?Gold:White,.5f);
            const auto Traits=M.HasBody?FString::Printf(TEXT("Reach %.4f   ·   Power %.4f"),M.Reach,M.Power):
                FString(TEXT("Traits unrecorded"));
            Write(Traits,Mid,Last+Line,Small,Room,White,.5f);
            const int Young=View.Observed(I,false),Adult=View.Observed(I,true);
            const auto GripDate=[](int Tick){return Tick?FString::Printf(TEXT("%d"),Tick):FString(TEXT("—"));};
            Write(FString::Printf(TEXT("Young %s    ·    Adult %s"),*GripDate(Young),*GripDate(Adult)),
                Mid,Last+Line*2,Small,Room,Mint,.5f);
            Write(Forms?FString::Printf(TEXT("Origin #%d   ·   %s %d"),Birth.origin,M.Death?TEXT("Died"):TEXT("Born"),M.Death?M.Death:M.Birth):
                M.Death?FString::Printf(TEXT("Died at tick %d"),M.Death):
                FString::Printf(TEXT("Born at tick %d"),M.Birth),Mid,Last+Line*3,Small,Room,M.Death?Gold:Gray,.5f);
        }
        FString Note;
        if(View.Missing()==FBlueKey::J)Note=TEXT("No young grip recorded for this Lume in the window.");
        else if(View.Missing()==FBlueKey::A)Note=TEXT("No adult grip recorded for this Lume in the window.");
        else if(View.LostAt())Note=FString::Printf(TEXT("This line ended at tick %d."),View.LostAt());
        else if(Family.MissingParent)Note=TEXT("The next ancestor has no verified record.");
        else if(View.Interrupted())Note=TEXT("The recording has a gap. A missing date is unknown.");
        else if(View.RecordOnly())Note=TEXT("Family record only. Replay is unavailable.");
        else if(!View.Observed(0,false)&&!View.Observed(0,true))
            Note=FString::Printf(TEXT("No matching grip for %s from tick %d through %d."),*Name(View.Id()),
                Forms?std::max(View.First(),Family.Members[0].Entered):View.First(),View.Tick());
        else Note=FString::Printf(TEXT("First recorded grips from tick %d    ·    A dash means no record by this date."),View.First());
        Write(Note,Width*.5f,Base,Small,Width-2*Pad,Gray,.5f);
        return;
    }

    const auto& Pose=View.Frame();
    const auto& M=Family.Members[0];
    const float Split=Width*View.Split(),Room=Split-2*Pad,Wide=Width-Split-2*Pad;
    Rect(0,0,Split,Dock-10,Panel);
    Rect(Split-2,0,2,Dock-10,Alpha(Mint,.35f));
    Rect(Split,0,Width-Split,2*Line+27,Panel);
    Write(Date,Split+Pad,12,Small,Wide,Mint);
    Write(Forms?GrowthTitle:
        View.Archived()?TEXT("Working Shore   /   Recording"):TEXT("Working Shore   /   Family replay"),
        Split+Pad,12+Line,Small,Wide,White);
    Write(Copy?Growth?Neutral?TEXT("NEUTRAL GROWTH COPY"):TEXT("CONSTRUCTED GROWTH COPY"):
        TEXT("PARENT REACH COPY"):TEXT("THE LIVING BLUEPRINT"),
        Pad,15,Small,Room,Copy?Gold:Mint);
    Write(Identity(View.Id()),Pad,16+Line,Large,Room*.72f,White);
    Write(M.AgeTicks>=M.Maturity()?TEXT("Adult"):TEXT("Young"),Split-Pad,16+Line,Large*.82f,Room*.26f,Mint,1);
    const float Status=18+Line+Large*1.16f,Top=Status+Line+10,Foot=Dock-30-4*Line;
    Write(FString::Printf(TEXT("Age %.2f s   ·   %.1f%% grown   ·   %d pairs"),M.AgeTicks/16.,100.*M.Stage(),M.Pairs),
        Pad,Status,Small,Room,Gray);
    Rect(Pad,Top,Room,1,Alpha(Mint,.32f));
    Rect(Pad,Foot-10,Room,1,Alpha(Mint,.32f));
    const auto& T=Growth||!Test.Test.Donor?Test.Growth:Test.Test;
    const bool FreeModel=Forms&&Copy&&T.Copy.Result==FBlueResult::Unknown;
    const float Sketch=Copy&&!FreeModel?Room*.47f:Room;
    const float Middle=.5f*(Top+Foot-10);
    const auto Actual=View.Shape(0,false);
    const auto Other=View.Shape(0,false,Growth?FBlueKey::G:FBlueKey::C);
    if(FreeModel)LumeBlueprint::HandDiagram(Actual,Other,true,{Pad+Sketch*.5f,Middle},Sketch,Foot-Top-22,Stroke);
    else LumeBlueprint::Diagram(View,{Pad+Sketch*.5f,Middle},Sketch,Foot-Top-22,Stroke);
    const auto Detail=[&](int Row,const FString& S,FLinearColor Colour){
        Write(S,Pad,Foot+Row*Line,Small,Room,Colour);
    };
    const bool Low=Test.Pressure>=-1&&Test.Pressure<=.15f;
    const auto SwapLabel=[&](){
        if(Forms&&Growth)return FString::Printf(TEXT("Growth   %+d/32 to %+d/32"),Actual.Units,Other.Units);
        if(FreeModel)return FString::Printf(TEXT("%s’s reach   %.4f to %.4f"),
            *Name(M.Parent),M.Reach,Family.Members[1].Reach);
        return Growth?FString::Printf(TEXT("Growth instruction   0 to %+.3f"),T.To):
            FString::Printf(TEXT("%s’s reach   %.4f to %.4f"),*Name(T.Donor),T.From,T.To);
    };
    if(FreeModel){
        Detail(0,SwapLabel(),Gold);
        Detail(1,FString::Printf(TEXT("Extension   %.3f to %.3f"),Actual.Extension,Other.Extension),White);
        Detail(2,FString::Printf(TEXT("Contact width   %.3f to %.3f"),Actual.Width(),Other.Width()),Mint);
        Detail(3,TEXT("Free hand only. No reed tested."),Gray);
    }else if(Copy){
        // The pickup boundaries can be a fraction of a pixel apart on
        // the diagram. Keep a common signed scale on the two gap bars.
        const float X=Pad+Sketch+14,Span=Split-Pad-X,Axis=X+Span*.5f;
        const float Limit=std::max(.001f,std::max(std::abs(T.Original.Gap),std::abs(T.Copy.Gap)));
        const float Pitch=std::min(.19f*(Foot-Top-24),1.45f*Line);
        const float Header=Middle-2.4f*Pitch;
        Write(FString::Printf(TEXT("Gap to reed %d"),Test.Piece),X,Header,Small,Span,White);
        const auto Measure=[&](float Y,const TCHAR* LabelText,float Value){
            const float Offset=Value*Span*.46f/Limit;
            const auto Ink=Value<0?Mint:Gold;
            Write(LabelText,X,Y,Small,Span*.47f,Gray);
            Write(FString::Printf(TEXT("%+.5f"),Value),X+Span,Y,Small,Span*.51f,Ink,1);
            const float BarY=Y+Pitch;
            Rect(X,BarY,Span,2,Alpha(Gray,.35f));
            if(Offset!=0)Rect(std::min(Axis,Axis+Offset),BarY-3,std::abs(Offset),8,Ink);
            Rect(Axis-1,BarY-8,2,18,White);
        };
        Measure(Header+1.12f*Pitch,TEXT("Original"),T.Original.Gap);
        Measure(Header+3.05f*Pitch,TEXT("Copy"),T.Copy.Gap);
        Detail(0,SwapLabel(),Gold);
        Detail(1,FString::Printf(TEXT("Pickup radius   %.3f to %.3f"),T.Original.Radius,T.Copy.Radius),White);
        const auto Outcome=T.Copy.Result==FBlueResult::Miss?TEXT("The copy misses this reed."):
            Low?TEXT("Grip pressure stays too low."):
            T.Copy.Result==FBlueResult::Blocked?TEXT("Pickup is blocked on the copy."):
            T.Copy.Result==FBlueResult::OtherReed?TEXT("Another reed wins on the copy."):
            T.Original.Result==FBlueResult::Miss?TEXT("Only the copy reaches the reed."):TEXT("Both reach the same reed.");
        Detail(2,Outcome,Mint);
        Detail(3,TEXT("Negative gap is inside the radius."),Gray);
    }else if(View.Missing()==FBlueKey::R){
        Detail(0,TEXT("No release recorded by this date."),Gold);
    }else if(Event.Released==View.Tick()&&Event.Released){
        Detail(0,FString::Printf(TEXT("Released reed %d after %d ticks"),Event.Piece,Event.Released-Event.Tick),Gold);
        Detail(1,Event.Cause==LL_SHORE_RELEASE_GRIP?TEXT("Grip pressure fell."):
            Event.Cause==LL_SHORE_RELEASE_STRAIN?TEXT("The load strained the grip."):
            Event.Cause==LL_SHORE_RELEASE_DEATH?TEXT("This Lume died."):TEXT("The hold ended."),White);
        Detail(2,FString::Printf(TEXT("Pickup at tick %d"),Event.Tick),Gray);
    }else if(!View.HasFrame()){
        Detail(0,TEXT("No verified pose at this date."),Gold);
    }else if(Free.Tick){
        Detail(0,Free.Pressure>=-1?FString::Printf(TEXT("Reed %d   ·   Grip pressure %+.3f"),Free.Piece,Free.Pressure):
            FString::Printf(TEXT("Free hand   ·   Reed %d"),Free.Piece),Gold);
        Detail(1,FString::Printf(TEXT("Before movement   ·   Gap %+.5f"),T.Original.Gap),White);
        Detail(2,Low?TEXT("In range, but pressure is too low."):
            T.Original.Result==FBlueResult::Miss?TEXT("Just outside the pickup radius."):
            T.Original.Result==FBlueResult::Blocked?TEXT("Pickup is blocked."):TEXT("No pickup at this tick."),Mint);
        Detail(3,Forms?FString::Printf(TEXT("Length %.3f   ·   Width %.3f"),Actual.Extension,Actual.Width()):
            View.Enabled(FBlueKey::C)?FString(TEXT("C   Try parent reach    ·    G   Try growth")):FString(TEXT("G   Try growth")),Gray);
    }else if(Pose.Piece){
        Detail(0,FString::Printf(TEXT("Reed %d   ·   Pair %d   ·   Tip 1"),Pose.Piece,Pose.Pair),Gold);
        Detail(1,FString::Printf(TEXT("Held since tick %d"),Pose.Since),White);
        if(Event.Tick&&Event.Grasp>=0&&Event.Carry>=0)
            Detail(2,FString::Printf(TEXT("Pickup cost   %.6f grip   +   %.6f carry"),Event.Grasp,Event.Carry),Mint);
        else Detail(2,TEXT("Pickup cost unrecorded"),Gray);
        Detail(3,Forms?FString::Printf(TEXT("Length %.3f   ·   Width %.3f"),Actual.Extension,Actual.Width()):
            FString(TEXT("Diamond on shaft   ·   Ring at free target")),Gray);
    }else if(Forms){
        const auto B=View.Instruction(0);
        Detail(0,FString::Printf(TEXT("Free hand   ·   %+d/32 from origin #%d"),B.units,B.origin),Gold);
        Detail(1,FString::Printf(TEXT("Extension %.3f   ·   Width %.3f"),Actual.Extension,Actual.Width()),White);
        Detail(2,FString::Printf(TEXT("Pickup radius %.3f"),Actual.PickupRadius),Mint);
        Detail(3,Neutral?TEXT("G   Try neutral growth"):TEXT("G   Try constructed growth"),Gray);
    }else{
        Detail(0,Pose.Bound?TEXT("Free hand"):TEXT("No hand target recorded"),White);
        Detail(1,TEXT("Step one tick or jump to a grip."),Gray);
    }
    const float Bottom=Dock-34-Line;
    Rect(Split,Bottom-10,Width-Split,Dock-10-(Bottom-10),Panel);
    Write(Copy?TEXT("Recorded scene   ·   Copy tests geometry only"):
        View.Running()?TEXT("Quarter speed   ·   Pauses at recorded grips"):
        Free.Tick?TEXT("Completed pose   ·   → steps one tick"):
        Event.Tick==View.Tick()&&Event.Tick?TEXT("←   Step back to inspect the approach"):TEXT("Paused   ·   B opens Family"),
        Split+Pad,Bottom,Small,Wide,Copy?Gold:Gray);
    return;
}
