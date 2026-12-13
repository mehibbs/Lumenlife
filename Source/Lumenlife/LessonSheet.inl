// Draw the lesson review above the live HUD. Both plots use one projection.
if(Sim.Review){
    const FLessonClip& Clip=*Sim.Review;
    const auto Lesson=Clip.Key();
    const int32 Tick=Clip.AtTick(),T0=Lesson.tick;
    const FString Pupil=LumeName(Lesson.pupil,F.Seed),Teacher=LumeName(Lesson.teacher,F.Seed);
    const float X=W*.5f-664*K,Y=H*.5f-373*K;
    auto TextAt=[&](const FString& Caption,float U,float V,float Size,float Span,FLinearColor Tint,float Align=0.f){
        Fit(Caption,X+K*U,Y+K*V,Size,Span,Tint,Align);
    };
    auto Action=[&](const FString& Caption,int32 U,int32 V,int32 Span,FKey Command,bool On=false){
        Button(Caption,X+U*K,Y+V*K,float(Span),Command,On);
    };
    const FLinearColor Sky(.40f,.64f,1.f),Ink(.004f,.018f,.037f),Faint(.03f,.083f,.105f);
    if(Clip.Showing>=0&&!Clip.Failed){
        const auto& M=Clip.Moment(Clip.Showing,Tick);
        Box(X,Y,1328,84,Panel);
        TextAt(Clip.Compare?TEXT("Simulation on a copy    /    One lesson omitted"):TEXT("Recorded path    /    Exact replay"),22,10,23,679,Clip.Compare?Gold:Mint);
        TextAt(FString::Printf(TEXT("Tick %d    /    %+.3f s    /    %s    /    Food  +%.2f"),Tick,(Tick-T0)/16.,*Pupil,M.food),22,46,18,646,White);
        Action(Clip.Compare?TEXT("X   Replay original"):TEXT("X   Try without this lesson"),710,21,260,EKeys::X);
        Action(TEXT("V   Compare paths"),983,21,203,EKeys::V);
        Action(TEXT("Esc   Close"),1196,21,112,EKeys::Escape);
        for(int32 Id:{Lesson.teacher,Lesson.pupil}){
            const FLumeBody* B=F.Get(Id);FVector2D Pt;
            if(B&&PC->ProjectWorldLocationToScreen(B->Position+FVector(0,0,2.3*B->Radius),Pt)&&Pt.Y>Y+126*K&&Pt.Y<Y+660*K){
                const float SX=float(Pt.X)+(Id==Lesson.pupil?41:-41)*K;
                Box(SX-37*K,Pt.Y-15*K,74,29,Navy);
                Fit(LumeName(Id,F.Seed),SX,Pt.Y-12*K,18,68,Id==Lesson.teacher?Sky:Mint,.5f);
            }
        }
        Action(TEXT("F12   Learn more…"),111,681,181,EKeys::F12);
        Action(Clip.Playing?TEXT("Space   Pause"):TEXT("Space   Play"),300,681,170,EKeys::SpaceBar,true);
        Action(TEXT("R   Watch again"),477,681,171,EKeys::R);
        Action(TEXT("1   Decision"),655,681,140,EKeys::One);
        Action(TEXT("2   +3 s"),802,681,117,EKeys::Two);
        Action(TEXT("3   +12 s"),926,681,117,EKeys::Three);
        return;
    }
    DrawRect(Alpha(Navy,.68f),0,0,W,H);
    Box(X,Y,1328,746,Panel);Box(X,Y,1328,2,Mint);
    TextAt(FString::Printf(TEXT("%s    /    LESSON  %02d  OF  %02d    /    TICK  %d"),*A->WorldLabel.ToUpper(),Clip.Index+1,Clip.Choices.Num(),T0),27,18,16,620,Mint);
    TextAt(FString::Printf(TEXT("What did %s keep?"),*Pupil),26,41,39,620,White);
    Action(TEXT("Esc   Close"),1179,22,123,EKeys::Escape);
    Action(TEXT("Tab   Next lesson"),980,22,191,EKeys::Tab);
    if(Clip.Failed||!Clip.Ready()){
        TextAt(Clip.Failed?TEXT("The replay could not be verified. The living world is unchanged."):
            TEXT("Checking the original path, one tick at a time…"),664,349,24,1080,White,.5f);
        if(!Clip.Failed)Box(X+364*K,Y+404*K,600*float(Clip.Branches[0].Path.Num())/(Clip.End-Clip.Start+1),3,Mint);
        return;
    }
    const LL6Decision& D=Clip.Branches[0].Trial.decision;
    const LL6Decision& O=Clip.Branches[1].Trial.decision;
    const LL6Gain& Gain=D.example;
    const bool Split=Clip.Compare,Before=Tick<T0,Pinned=Sim.IsPinned(Lesson.sequence);
    const LL6Moment& Real=Clip.Moment(0,Tick);
    const LL6Moment& Alt=Clip.Moment(1,Tick);
    Action(Pinned?TEXT("P   Unpin"):TEXT("P   Pin"),842,22,130,EKeys::P,Pinned);
    Action(TEXT("V   Watch in 3D"),841,77,191,EKeys::V);
    Action(Split?TEXT("X   Hide comparison"):TEXT("X   Try without this lesson"),570,22,264,EKeys::X,Split);
    FString Event;
    if(Gain.kind==LL6_DRAIN)Event=Teacher+TEXT(" took energy from ")+LumeName(Gain.partner,F.Seed);
    else if(Gain.kind==LL6_REMAINS)Event=Teacher+TEXT(" fed on remains");
    else if(Gain.kind==LL6_PAIR)Event=Teacher+TEXT(" ate with ")+LumeName(Gain.partner,F.Seed);
    else Event=Teacher+TEXT(" found food");
    TextAt(FString::Printf(TEXT("%s.  %d %s later, %s copied %s."),*Event,T0-Gain.tick,T0-Gain.tick==1?TEXT("tick"):TEXT("ticks"),*Pupil,*Teacher),28,96,21,796,White);
    TextAt(FString::Printf(TEXT("Tick %d     /     %+.3f s"),Tick,(Tick-T0)/16.),1299,96,19,319,Gray,1);
    // Same world scale, time and north-up projection. The camera widens
    // for separation and never multiplies the displacement.
    const float CentreX=Split?(Real.x+Alt.x)*.5f:Real.x,CentreY=Split?(Real.y+Alt.y)*.5f:Real.y;
    const float Scale=Split?FMath::Min(1.f,FMath::Min(508.f/(1+FMath::Abs(Real.x-Alt.x)),174.f/(1+FMath::Abs(Real.y-Alt.y)))):1.f;
    const float BaseY=Y+268*K;
    auto Plot=[&](int32 Side,const LL6Moment& M,FLinearColor Tint){
        const float Edge=(Side?674:26),BaseX=X+(Edge+314)*K;
        Box(X+Edge*K,Y+135*K,628,264,Ink);
        Box(X+Edge*K,Y+135*K,628,2,Tint);
        TextAt(Side?TEXT("Simulation on a copy    /    One lesson omitted"):TEXT("Recorded path    /    Exact replay"),Edge+16,145,18,442,Tint);
        TextAt(M.alive?FString::Printf(TEXT("%.2f energy"),M.energy):M.death?TEXT("Died"):TEXT("Not in view"),Edge+611,145,18,153,White,1);
        auto Map=[&](float U,float V){return FVector2D(BaseX+K*Scale*(U-CentreX),BaseY+K*Scale*(V-CentreY));};
        auto Inside=[&](FVector2D Point){return FMath::Abs(Point.X-BaseX)<K*299&&FMath::Abs(Point.Y-BaseY)<K*86;};
        auto Stroke=[&](FVector2D Left,FVector2D Right,FLinearColor TintLine,float Weight){
            DrawLine(Left.X,Left.Y,Right.X,Right.Y,TintLine,Weight*K);
        };
        // Elevation samples are from the same unmodified shore as the trial.
        for(int32 I=-15;I<=15;I++)for(int32 J=-4;J<=4;J++){
            const float U=(FMath::RoundToFloat(CentreX*Scale/20)+I)*20/Scale;
            const float V=(FMath::RoundToFloat(CentreY*Scale/20)+J)*20/Scale;
            const FVector2D Point=Map(U,V);
            if(!Inside(Point)||U<0||V<0||U>1800||V>1170)continue;
            const bool Dry=F.Elevation(U*10,V*10)>M.level;
            Box(Point.X,Point.Y,Dry?2.75f:1.4f,Dry?2.75f:1.4f,Dry?Alpha(Mint,.16f):Alpha(Sky,.26f));
        }
        for(int32 J=0;J<M.count;J++){
            const auto& N=M.nearby[J];
            const FVector2D Point=Map(N.x,N.y);
            if(!Inside(Point))continue;
            const auto Hue=N.kind==3?Gray:N.kind==4?FLinearColor(.13f,.35f,.29f):Gold;
            const int32 Size=N.kind==2?4:N.kind==3?3:2;
            Box(Point.X-Size*K,Point.Y-Size*K,Size*2,Size*2,Alpha(Hue,N.kind==3?.45f:.9f));
        }
        for(int32 J=FMath::Max(Clip.Start+1,Tick-180);J<=Tick;J++){
            const auto& Prev=Clip.Moment(Side,J-1);
            const auto& Step=Clip.Moment(Side,J);
            auto Join=[&](FVector2D From,FVector2D To,FLinearColor Hue,float Width){
                if(Inside(From)&&Inside(To))Stroke(From,To,Alpha(Hue,1.f-(Tick-J)/200.f),Width);
            };
            if(Prev.alive&&Step.alive)Join(Map(Prev.x,Prev.y),Map(Step.x,Step.y),Tint,2.1f);
            if(Prev.teacherAlive&&Step.teacherAlive)Join(Map(Prev.tx,Prev.ty),Map(Step.tx,Step.ty),Sky,1.2f);
            if(Step.food>Prev.food&&Inside(Map(Step.x,Step.y))){
                auto Spot=Map(Step.x,Step.y);Box(Spot.X-4*K,Spot.Y-4*K,8,8,Gold);
            }
        }
        auto Marker=[&](FVector2D Pt,float Angle,FLinearColor Hue,const FString& Name){
            if(!Inside(Pt))return;
            const FVector2D Dir(FMath::Cos(Angle),FMath::Sin(Angle)),Wing(-Dir.Y,Dir.X);
            for(int32 J=-6;J<=6;J++){
                const double Radius=FMath::Sqrt(40.-J*J)*K;
                Stroke(Pt+FVector2D(-Radius,J*K),Pt+FVector2D(Radius,J*K),Hue,1.5f);
            }
            Stroke(Pt+Dir*4*K,Pt+Dir*16*K,White,2.f);
            Stroke(Pt+Dir*16*K,Pt+(Dir*10+Wing*4)*K,White,1.5f);
            Stroke(Pt+Dir*16*K,Pt+(Dir*10-Wing*4)*K,White,1.5f);
            const float Lift=M.alive&&M.teacherAlive&&FMath::Abs(M.x-M.tx)*Scale<90&&FMath::Abs(M.y-M.ty)*Scale<64?
                ((Name==Teacher)==(M.ty<M.y)?-37.f:15.f):(Pt.Y>BaseY?-37.f:13.f);
            Fit(Name,FMath::Clamp(float(Pt.X),BaseX-256*K,BaseX+256*K),Pt.Y+Lift*K,16,103,Hue,.5f);
        };
        if(M.teacherAlive)Marker(Map(M.tx,M.ty),M.heading,Sky,Teacher);
        if(M.alive)Marker(Map(M.x,M.y),M.angle,Tint,Pupil);
        TextAt(FString::Printf(TEXT("Food  +%.1f      Distance  %.1f      Gifts  %d      Later lessons  %d"),M.food,M.travel,M.giftsOut,M.further),Edge+16,367,17,598,White);
    };
    Plot(0,Real,Mint);
    if(Split)Plot(1,Alt,Gold);
    else{
        Box(X+674*K,Y+135*K,628,264,Ink);
        TextAt(TEXT("Who was there?"),697,154,26,515,White);
        const FString Line=D.parent?FString::Printf(TEXT("Parent     %s   #%d"),*LumeName(D.parent,F.Seed),D.parent):FString(TEXT("Founder"));
        TextAt(Line,697,199,19,560,Gray);
        TextAt(FString::Printf(TEXT("Teacher     %s   #%d     /     %s"),*Teacher,Lesson.teacher,D.root==D.teacherRoot?TEXT("Same founding family"):TEXT("Different founding families")),697,231,19,560,Sky);
        TextAt(D.previous?FString::Printf(TEXT("Previous teacher     %s   #%d"),*LumeName(D.previous,F.Seed),D.previous):
            FString(TEXT("No earlier teacher recorded")),697,263,19,560,Gray);
        TextAt(FString::Printf(TEXT("At tick %d, %s gained %.2f energy."),Gain.tick,*Teacher,Gain.amount),697,309,19,573,White);
        TextAt(TEXT("Try the same decision with that one update left out."),697,347,19,573,Mint);
    }
    // Fixed columns refer to the selected decision, even as the paths advance.
    TextAt(FString::Printf(TEXT("Decision at %d"),T0),28,420,19,160,White);
    const TCHAR* Titles[]={TEXT("Birth"),TEXT("Preference"),TEXT("Noise"),TEXT("Action"),TEXT("Omitted")};
    const int32 Cols[]={234,359,450,550,650};
    for(int32 J=0;J<(Split?5:4);J++)TextAt(Titles[J],Cols[J],421,17,107,J==4?Gold:Gray,1);
    const TCHAR* Axes[]={TEXT("Turn"),TEXT("Pace"),TEXT("Contact"),TEXT("Light"),TEXT("Grip")};
    for(int32 J=0;J<(D.hand?5:4);J++){
        const float Row=452+26*J;
        TextAt(Axes[J],29,Row,17,135,Gray);
        const float Values[]={D.inherited[J],D.preference[J],D.exploration[J],D.actual[J],O.actual[J]};
        for(int32 L=0;L<(Split?5:4);L++){
            TextAt(Before?FString(TEXT("–")):FString::Printf(TEXT("%+.4f"),Values[L]),Cols[L],Row,17,92,L==4?Gold:L==3?Mint:White,1);
        }
    }
    TextAt(TEXT("Noise acts before saturation. Fronds can also change turn and pace."),28,590,15,621,Gray);
    TextAt(Before?TEXT("Before the lesson"):Split?TEXT("What changed on the copy?"):TEXT("Following the original"),690,418,23,590,White);
    FString Finding,Limit,Context;
    if(Before){
        Finding=Tick<Gain.tick?TEXT("Watch the teacher approach."):Event+TEXT(".");
        Context=TEXT("Playback pauses at the decision. Press Space to continue.");
    }else if(Split){
        float Diff=0;int32 Axis=0;
        for(int32 J=0;J<5;J++)if(FMath::Abs(D.actual[J]-O.actual[J])>Diff){
            Diff=FMath::Abs(D.actual[J]-O.actual[J]);Axis=J;
        }
        Finding=Diff>0?FString::Printf(TEXT("%s changed most at the decision, by %.6f."),Axes[Axis],Diff):
            FString(TEXT("The sampled controls did not change at this decision."));
        Context=FString::Printf(TEXT("Food with the lesson    %+.2f     /     Without    %+.2f"),Real.food,Alt.food);
        if(Clip.FirstSplit&&Tick>=Clip.FirstSplit)
            Limit=FString::Printf(TEXT("Draws diverged at tick %d. Later events have other causes too."),Clip.FirstSplit);
        else if(Real.further||Alt.further)Limit=TEXT("Further lessons complicate this comparison.");
        else if(!Clip.FirstMove||Tick<Clip.FirstMove)Limit=TEXT("No measurable position change yet.");
        else Limit=FString::Printf(TEXT("Positions first differed at tick %d. This is one replay."),Clip.FirstMove);
    }else{
        Finding=FString::Printf(TEXT("%s has taken in %.2f food energy since the lesson."),*Pupil,Real.food);
        Context=TEXT("The two paths begin with the same view, memory and noise.");
        Limit=TEXT("An imitation update alone cannot tell us if a skill lasted.");
    }
    TextAt(Finding,690,459,19,602,White);
    TextAt(Context,690,493,19,602,Mint);
    TextAt(Limit,690,527,17,602,Gray);
    FString EndNote;
    if(Real.teacherDeath)EndNote=FString::Printf(TEXT("%s died %.3f s after the lesson."),*Teacher,(Real.teacherDeath-T0)/16.);
    if(Real.further)EndNote+=TEXT("   Last teacher   ")+LumeName(Real.latestTeacher,F.Seed);
    if(!A->LessonNote.IsEmpty())EndNote=A->LessonNote;
    TextAt(EndNote,690,565,18,603,Gold);
    const float Progress=float(Tick-Clip.Start)/FMath::Max(1,Clip.End-Clip.Start);
    Box(X+26*K,Y+623*K,1276,2,Faint);Box(X+26*K,Y+623*K,1276*Progress,2,Mint);
    Box(X+(26+1276.f*(T0-Clip.Start)/FMath::Max(1,Clip.End-Clip.Start))*K,Y+616*K,2,16,Gold);
    Box(X+(23+1276*Progress)*K,Y+620*K,7,8,White);
    Action(Clip.Playing?TEXT("Space   Pause"):TEXT("Space   Play"),26,645,156,EKeys::SpaceBar,Clip.Playing);
    Action(TEXT("R   Watch again"),189,645,168,EKeys::R);
    Action(TEXT("1   Decision"),371,645,133,EKeys::One,Tick==T0);
    const FKey Stops[]={EKeys::Two,EKeys::Three,EKeys::Four};
    const int32 Seconds[]={3,12,60};
    for(int32 J=0;J<3;J++)if(T0+Seconds[J]*16<=Clip.End)
        Action(FString::Printf(TEXT("%d    +%d s"),2+J,Seconds[J]),511+109*J,645,102,Stops[J],Tick==T0+Seconds[J]*16);
    Action(TEXT("Q   Follow ")+Pupil,849,645,218,EKeys::Q);
    Action(TEXT("E   Follow ")+Teacher,1074,645,228,EKeys::E);
    TextAt(TEXT("Left / Right    Single tick       S    Save world and pins       End    Back to live"),28,701,16,535,Gray);
    Action(TEXT("F12   Learn more…"),579,692,181,EKeys::F12,true);
    TextAt(TEXT("Blue   Teacher      Gold dots   Food      Green marks   Fronds"),1301,701,16,531,Gray,1);
    return;
}
