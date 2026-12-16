if(Topic==ELearnTopic::Imitation){
    // The verified branches share the pupil's inputs, memory and exploration.
    // Away from a lesson, show the turn in Notes/Data/6.0/Decision.csv (noop vs one).
    const FString Tutor=Clip?LumeName(Clip->Key().teacher,Clip->Key().seed):FString(TEXT("Hal"));
    const FString Learner=Clip?LumeName(Clip->Key().pupil,Clip->Key().seed):FString(TEXT("Zora"));
    const LL6Decision* Kept=Clip?&Clip->Branches[0].Trial.decision:nullptr;
    const LL6Decision* Omitted=Clip?&Clip->Branches[1].Trial.decision:nullptr;
    const float Shown=Kept?Kept->example.shown[0]:-.700169683f;
    const float Without=Omitted?Omitted->preference[0]:-.308035702f;
    const float With=Kept?Kept->preference[0]:-.325868577f;
    const float Turn=bTry?(Kept?Kept->actual[0]:.324505627f):(Omitted?Omitted->actual[0]:.340810418f);
    Card(TEXT("Does copying mean turning the same way?"),
         TEXT("A young Lume can adjust its weights to imitate a turn an adult made while gaining energy."),
         Clip?FString::Printf(TEXT("Lesson replay   /   Tick %d"),Clip->Key().tick):FString(TEXT("Archived replay   /   Tick 6070")),
         bTry?TEXT("Omit this lesson"):TEXT("Apply this lesson"),
         bTry?(FMath::Abs(With-Without)<.000005f?FString(TEXT("The turn preference shows little or no change.")):
               FString::Printf(TEXT("The lesson changed the pupil’s preferred turn by %+.5f."),With-Without)):
             FString(TEXT("Predict how copying will change the pupil’s preferred turn.")),
         bTry?(Shown*Turn<0.f?TEXT("They turned opposite ways. Random exploration can outweigh imitation."):
                               TEXT("Random exploration and handling fronds can also affect the final turn.")):
              TEXT("Both replays start with the same senses, memory and random draw."));

    const auto LumeIcon=[&](float Y,float Radius,FLinearColor Hue){
        Dot(57,Y,Radius,Alpha(Hue,.12f));
        Ring(57,Y,Radius,Hue);
        Ring(57,Y,.56f*Radius,Alpha(Hue,.55f));
        for(int32 J=0;J<6;++J){
            const float U=Radius*FMath::Cos(UE_TWO_PI*J/6.f),V=Radius*FMath::Sin(UE_TWO_PI*J/6.f);
            Line(57+.28f*U,Y+.28f*V,57+U,Y+V,Alpha(Hue,.56f));
            Dot(57+U,Y+V,2.5f,Hue);
        }
        Dot(57,Y,4,Gold);
    };
    const FLinearColor PupilHue=bTry?Mint:Gray;
    LumeIcon(74,29,Sky);
    LumeIcon(204,21,PupilHue);
    if(bTry)Arrow(57,116,57,171,Mint,3);
    else for(int32 J=0;J<5;++J)Dot(57,119.f+J*12.f,2,Gray);
    Text(Tutor,105,47,25,142,Sky,0);
    Text(TEXT("Teacher"),105,79,18,142,Gray,0);
    Text(Learner,105,176,25,142,PupilHue,0);
    Text(bTry?TEXT("With lesson"):TEXT("Without lesson"),105,208,18,142,PupilHue,0);
    Line(256,26,256,274,Faint);
    // All three plots share the full control range, including small shifts.
    Text(TEXT("-1"),472,15,18,45,Gray);
    Text(TEXT("0"),653,15,18,45,Gray);
    Text(TEXT("+1"),834,15,18,45,Gray);
    Line(653,44,653,273,Faint);
    const auto TurnPlot=[&](float Y,const TCHAR* RowTitle,float Value,FLinearColor Hue){
        const float Mark=653+181*Value;
        Text(RowTitle,285,Y-13,21,169,White,0);
        Line(472,Y,834,Y,Faint,4);
        Line(653,Y,Mark,Y,Alpha(Hue,.66f),6);
        Ring(Mark,Y,11,Hue);
        Dot(Mark,Y,6,Hue);
        Text(FString::Printf(TEXT("%+.5f"),Value),974,Y-14,23,119,Hue,1);
    };
    TurnPlot(74,TEXT("Turn shown"),Shown,Sky);
    if(bTry)Line(653+181*Shown,88,653+181*Shown,174,Alpha(Sky,.5f));
    TurnPlot(160,TEXT("Preference"),bTry?With:Without,PupilHue);
    TurnPlot(247,TEXT("Final turn"),Turn,Gold);
}

if(Topic==ELearnTopic::Experiment){
    // Pooled natural scenes from Notes/Data/7.1/Survey/Forks.csv.
    // 'any' counts scenes with a successful pursuit, regardless of target.
    constexpr int32 CurrentOnly=397,BirthOnly=394,Both=197;
    Card(TEXT("Can similar totals hide different outcomes?"),
         TEXT("We replayed each scene twice, keeping the adult’s memory and changing only its weights."),
         TEXT("Archived pursuits   /   48 worlds   /   6 s"),
         bTry?TEXT("Show totals"):TEXT("Match the scenes"),
         bTry?TEXT("In 791 scenes just one copy succeeded. Current weights led by three."):
              TEXT("Count scenes where the adult gained energy in a pursuit within six seconds."),
         bTry?TEXT("These short replays give little evidence of a general advantage."):
              TEXT("The totals are close. Did the two copies succeed in the same scenes?"));

    Text(TEXT("50,342"),112,111,36,190,White);
    Text(TEXT("scenes"),112,158,21,190,Gray);
    Line(214,94,214,204,Gray);
    Arrow(214,94,261,94,Mint);
    Arrow(214,204,261,204,Gold);
    constexpr float Unit=.97f,Shared=Both*Unit,Joint=282+Shared*.5f;
    const auto Outcomes=[&](float Y,const TCHAR* RowTitle,int32 Alone,FLinearColor Hue){
        const float BarWidth=(Both+Alone)*Unit;
        Text(RowTitle,282,Y<150?31.f:245.f,22,320,White,0);
        Rect(282,Y-26,BarWidth,52,Alpha(Hue,.18f));
        Rect(282,Y-26,BarWidth,3,Hue);
        Text(FString::FromInt(Both+Alone),967,Y-20,30,85,Hue,1);
        if(bTry){
            Rect(282,Y-26,Shared,52,Alpha(Sky,.22f));
            Text(FString::Printf(TEXT("%d only"),Alone),282+Shared+Alone*Unit*.5f,Y-14,22,264,Hue);
        }
    };
    Outcomes(94,TEXT("Current weights"),CurrentOnly,Mint);
    Outcomes(204,TEXT("Birth weights"),BirthOnly,Gold);
    if(bTry){
        Line(Joint,78,Joint,220,Sky,2);
        Dot(Joint,94,6,Sky);
        Dot(Joint,204,6,Sky);
        Rect(282,127,Shared,43,Ink);
        Text(FString::Printf(TEXT("%d both"),Both),Joint,134,22,Shared,Sky);
    }
    Text(bTry?TEXT("Neither succeeded in 49,354 scenes."):TEXT("Weights stayed fixed during each replay."),
         bTry?724.f:608.f,137,19,430,Gray);
}
