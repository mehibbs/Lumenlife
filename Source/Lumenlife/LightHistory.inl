// A self-contained archive within Learn. It never looks up the live focus.
if(A->LightSample!=INDEX_NONE){
    using namespace LumeLightHistory;
    const FSample& Sample=Samples[A->LightSample];
    const bool Compare=A->bCompareLight;
    const FString Sender=LumeName(Sample.Sender,Sea);
    const FString Reader=LumeName(Receiver,Sea);
    Button(TEXT("7    Back to lessons"),XAt(24),YAt(15),198,EKeys::Seven);
    Fit(FString::Printf(TEXT("LIGHT HISTORY    /    Ordinary sea %d    /    Archive"),Sea),XAt(540),YAt(22),20,600,Mint,.5f);
    Button(TEXT("Esc    Close"),XAt(919),YAt(15),136,EKeys::Escape);
    for(int32 I=0;I<3;I++){
        const float U=24+344*I;
        const bool Selected=I==A->LightSample;
        const bool Hot=Target(XAt(U),YAt(66),344,44,A->LearnKey(I));
        Box(XAt(U),YAt(66),344,44,Selected||Hot?Petrol:Ink);
        if(Selected)Box(XAt(U+10),YAt(108),324,2,Mint);
        const FString Caption=FString::Printf(TEXT("%d     Tick %d    /    %s"),I+1,Samples[I].Tick,*LumeName(Samples[I].Sender,Sea));
        Fit(Caption,XAt(U+172),YAt(76),21,316,Selected||Hot?Mint:White,.5f);
    }
    Fit(FString::Printf(TEXT("Did %s’s light change %s’s turn?"),*Sender,*Reader),XAt(38),YAt(121),38,1004,White);
    Fit(FString::Printf(TEXT("%s #%d was the nearest visible neighbour. The pulse was %.3f on a scale up to 1."),
        *Sender,Sample.Sender,Sample.Emission),XAt(40),YAt(171),22,1000,Gray);

    // One dot per second on the recorded path. The gold dashes connect the
    // corresponding ticks on the copy. Both start at the instant of sensing.
    const FMap Map(Sample);
    const FPoint Origin=Map.Project({0,0}),Emitter=Map.Project(Sample.Source);
    Line(630,16,630,284,Faint);
    Text(FString::Printf(TEXT("%s #%d    /    Next 6 seconds"),*Reader,Receiver),16,10,19,350,White,0);
    const FLinearColor Grid(.013f,.046f,.067f);
    for(int32 I=0;I<13;I++)for(int32 J=0;J<5;J++)Dot(23.f+48*I,53.f+46*J,1.5f,Faint);
    const auto Trace=[&](const FPoint* Path,bool Dashed,FLinearColor Hue){
        FPoint Prev=Origin;
        for(int32 I=0;I<96;I++){
            const FPoint Next=Map.Project(Path[I]);
            if(!Dashed||I%5<3)Line(Prev.X,Prev.Y,Next.X,Next.Y,Hue,Dashed?3.f:3.5f);
            if(!Dashed&&I%16==15){
                Dot(Next.X,Next.Y,5,Ink);
                Ring(Next.X,Next.Y,4,Hue);
            }
            Prev=Next;
        }
        if(Dashed)Ring(Prev.X,Prev.Y,6,Hue,2.5f);
        else Dot(Prev.X,Prev.Y,6,Hue);
    };
    Trace(Sample.Recorded,false,Mint);
    if(Compare)Trace(Sample.Replay,true,Gold);
    Line(Emitter.X,Emitter.Y,Origin.X,Origin.Y,Alpha(Sky,.58f),1.5f);
    Dot(Emitter.X,Emitter.Y,21,Alpha(Sky,.12f));
    Ring(Emitter.X,Emitter.Y,17,Sky,1.5f);
    Ring(Emitter.X,Emitter.Y,9,Sky);
    Dot(Emitter.X,Emitter.Y,5,White);
    Dot(Origin.X,Origin.Y,11,Ink);
    Ring(Origin.X,Origin.Y,11,Mint,2.5f);
    Dot(Origin.X,Origin.Y,5,Mint);
    const bool OnRight=Emitter.X>Origin.X;
    Text(Sender,Emitter.X+(OnRight?24:-24),Emitter.Y-12,19,64,Sky,OnRight?0.f:1.f);
    Text(Reader,Origin.X,Origin.Y+(Origin.Y>156?13:-37),19,82,Mint);
    Line(17,278,48,278,Mint,3);
    Text(TEXT("Recorded"),58,266,19,112,Mint,0);
    if(Compare){
        for(int32 I=0;I<3;I++)Line(185+14*I,278,193+14*I,278,Gold,3);
        Text(TEXT("Masked replay"),234,266,19,170,Gold,0);
    }
    Line(490,277,490+50*Map.Scale,277,Gray,1.5f);
    for(float U:{490.f,490+50*Map.Scale})Line(U,273,U,281,Gray,1.5f);
    Text(TEXT("50 units"),490+25*Map.Scale,249,16,100,Gray);

    // Display exact signs in addition to colour. The plot is a zoom on the
    // commands in these three samples, centred on zero for both paths.
    const auto Reading=[&](float Y,const TCHAR* Title,float Band,float Turn,FLinearColor Hue){
        Text(Title,657,Y,20,292,Hue,0);
        Text(FString::Printf(TEXT("Positive band  %.3f"),Band),657,Y+30,19,158,Gray,0);
        Text(FString::Printf(TEXT("Turn   %+.4f"),Turn),985,Y+30,20,160,White,1);
        const float Mark=821+Turn*640;
        Line(661,Y+84,981,Y+84,Faint,5);
        Line(821,Y+84,Mark,Y+84,Hue,5);
        Line(821,Y+72,821,Y+96,White,1.5f);
        Dot(Mark,Y+84,6,Hue);
        Text(TEXT("−0.25"),661,Y+98,17,67,Gray,0);
        Text(TEXT("0"),821,Y+98,17,40,Gray);
        Text(TEXT("+0.25"),981,Y+98,17,67,Gray,1);
    };
    Reading(10,TEXT("RECORDED"),Sample.Band,Sample.Turn,Mint);
    Line(657,146,985,146,Grid);
    if(Compare)Reading(159,TEXT("MASKED REPLAY"),Sample.MaskedBand,Sample.MaskedTurn,Gold);
    else{
        Text(TEXT("Try a replay"),657,173,24,322,White,0);
        Text(FString::Printf(TEXT("Hide only %s’s direct light"),*Sender),657,213,20,322,Gray,0);
        Text(TEXT("for this one decision."),657,241,20,322,Gray,0);
    }

    const bool Flipped=(Sample.Turn>0)!=(Sample.MaskedTurn>0);
    Box(XAt(40),YAt(557),3,55,Compare?Gold:Mint);
    const FString Finding=Compare?
        (Flipped?TEXT("The first turn changed direction in the replay."):TEXT("The turn changed slightly but kept its direction.")):
        TEXT("Would the turn keep its direction if this one pulse were hidden?");
    FString Detail=TEXT("The neighbour stays visible. The pulse still costs energy and leaves a trail.");
    if(Compare)Detail=Sample.MaskedBand>0?
        FString::Printf(TEXT("We hid one pulse from both inputs. Other light still reached %s."),*Reader):
        FString(TEXT("We hid one pulse from the band and bearing inputs. Later choices can differ too."));
    Fit(Finding,XAt(61),YAt(549),23,977,Compare?Gold:White);
    Fit(Detail,XAt(61),YAt(583),22,977,Compare?White:Mint);
    Box(XAt(24),YAt(634),1032,1,Faint);
    Button(TEXT("Left    Previous"),XAt(36),YAt(660),178,EKeys::Left);
    Button(TEXT("Right    Next"),XAt(866),YAt(660),178,EKeys::Right);
    const bool Hot=Target(XAt(339),YAt(651),402,55,EKeys::SpaceBar);
    Box(XAt(339),YAt(651),402,55,Hot?White:Mint);
    Fit(Compare?TEXT("Space     Hide replay"):TEXT("Space     Compare turns"),XAt(540),YAt(664),23,380,Ink,.5f);
    return;
}
