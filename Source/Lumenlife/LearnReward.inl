// respond() compares the previous forecast with scaled reward plus the
// discounted value on arrival. The snapshot exposes only the final error.
if(Topic==ELearnTopic::Reward){
    Card(TEXT("Can a meal be a disappointment?"),
        TEXT("A Lume’s actor tries a move. Its critic predicts how much reward lies ahead."),
        TEXT("Worked example   /   One meal"),bTry?TEXT("Lower the forecast"):TEXT("Raise the forecast"),
        bTry?TEXT("The same meal now falls short. The prediction error has changed sign."):
             TEXT("The meal beats the forecast. What if the critic expected more?"),
        TEXT("In reinforcement learning, this error helps adjust weights behind earlier moves."));

    constexpr float Meal=.52f, Ahead=.96f*.50f, Estimate=Meal+Ahead;
    const float Forecast=bTry?1.4f:.6f;
    const float Error=Estimate-Forecast;
    const FLinearColor Accent=Error>0.f?Mint:Gold;
    constexpr float StartX=185.f, Unit=340.f;
    const float OldX=StartX+Unit*Forecast, NewX=StartX+Unit*Estimate;
    Text(TEXT("Earlier forecast"),24,54,21,151,White,0);
    Text(TEXT("After the meal"),24,183,21,151,White,0);
    Rect(StartX,40,Unit*Forecast,54,Alpha(Sky,.22f));
    Rect(StartX,40,Unit*Forecast,3,Sky);
    Text(FString::Printf(TEXT("%.2f"),Forecast),OldX-16,52,25,100,Sky,1);
    Line(OldX,94,OldX,131,Sky);
    Line(NewX,131,NewX,169,Accent);
    Arrow(OldX,131,NewX,131,Accent,3);
    Rect(StartX,169,Unit*Meal,54,Alpha(Gold,.18f));
    Rect(StartX,169,Unit*Meal,3,Gold);
    Rect(StartX+Unit*Meal,169,Unit*Ahead,54,Alpha(Mint,.18f));
    Rect(StartX+Unit*Meal,169,Unit*Ahead,3,Mint);
    Text(FString::Printf(TEXT("%.2f  scaled reward"),Meal),StartX+Unit*Meal*.5f,183,21,161,Gold);
    Text(FString::Printf(TEXT("%.2f  ahead"),Ahead),NewX-Unit*Ahead*.5f,183,21,147,Mint);
    Text(FString::Printf(TEXT("=  %.2f"),Estimate),NewX+14,181,25,120,White,0);
    Text(TEXT("Meal reward 5.72 ÷ 11, plus 96% of the new forecast of 0.50."),24,251,18,650,Gray,0);

    Line(689,22,689,278,Faint);
    Text(TEXT("Prediction error"),844,27,24,265,White);
    Text(FString::Printf(TEXT("%+.2f"),Error),844,63,48,260,Accent);
    // The game clips the error to the two endpoints of this scale.
    Line(724,147,964,147,Faint,5);
    Line(844,137,844,157,Gray);
    Line(844,147,844+80*Error,147,Accent,5);
    Dot(844+80*Error,147,8,Accent);
    Text(TEXT("-1.5"),724,164,17,50,Gray);
    Text(TEXT("0"),844,164,17,50,Gray);
    Text(TEXT("+1.5"),964,164,17,50,Gray);
    Line(720,204,968,204,Faint);
    if(Mind){
        Text(FString::Printf(TEXT("%s   /   Tick %d"),*Name,Mind->tick),844,220,18,264,Gray);
        Text(FString::Printf(TEXT("Actual error   %+.4f"),Mind->error),844,247,22,264,White);
    }else{
        Text(TEXT("Updated estimate"),844,220,19,264,White);
        Text(TEXT("minus earlier forecast"),844,247,19,264,Gray);
    }
}

// Follow one term of the actor's accumulating trace in isolation. The first
// opportunity for feedback comes before the next decision adds a new term.
if(Topic==ELearnTopic::Credit){
    Card(TEXT("Can a late meal reinforce a turn?"),
        TEXT("A turn leaves a fading mark on the weights that shaped it. This is an eligibility trace."),
        TEXT("Worked example   /   One turn"),bTry?TEXT("Undo the delay"):TEXT("Delay the meal"),
        TEXT("Each decision in between keeps 84% of the turn’s remaining mark."),
        bTry?TEXT("Less than a quarter survives, so the same error gives this turn less credit."):
             TEXT("The mark guides learning from later rewards. Will half survive eight decisions?"));

    const int32 Delay=bTry?8:2;
    Text(TEXT("One turn’s contribution to the actor’s trace"),24,12,21,635,White,0);
    for(int32 Row=0;Row<3;++Row){
        const float Y=65.f+Row*77.f;
        Text(FString::Printf(TEXT("%d%%"),100-50*Row),76,Y-11,18,66,Gray,1);
        Line(94,Y,650,Y,Faint);
    }
    constexpr float Retention=.84f;
    float Fraction=1.f;
    for(int32 Step=0;Step<=8;++Step){
        const float X=100.f+67.f*Step;
        const float Y=219.f-154.f*Fraction;
        const bool Active=Step<=Delay;
        const FLinearColor Hue=Active?Mint:Gray;
        if(Step<8)Line(X,Y,X+67,219.f-154.f*Fraction*Retention,Step<Delay?Mint:Faint,3);
        Rect(X-3,Y,6,219-Y,Alpha(Hue,Active?.26f:.10f));
        Dot(X,Y,5,Step==Delay?Gold:Hue);
        Text(FString::FromInt(Step),X,229,18,44,Step==Delay?Gold:Hue);
        if(Step==Delay){
            Ring(X,Y,11,Gold);
            Text(TEXT("Meal"),X,Y-37,19,85,Gold);
            Text(FString::Printf(TEXT("%.1f%%"),Fraction*100.f),844,99,52,264,Gold);
        }
        Fraction*=Retention;
    }
    Text(TEXT("Decisions between the turn and the meal"),368,261,19,607,Gray);
    Line(689,22,689,278,Faint);
    Text(FString::Printf(TEXT("After %d other decisions"),Delay),844,54,21,270,White);
    Text(TEXT("of this turn’s mark"),844,172,22,264,White);
    Text(TEXT("remains at the meal"),844,200,22,264,White);
}
