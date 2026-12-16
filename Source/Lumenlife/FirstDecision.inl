// The extra detail only appears on a deliberate pause. Read exactly the
// decision behind the light paths, without taking a step or drawing noise.
if(A->bFreeze){
    LLMind Decision{};
    if(T>=11.5f&&T<20.8f&&Hero&&Sim.Mind(Hero->Id,Decision)){
        const float Left=.5f*W-656*K,Top=H-232*K;
        DrawRect(FLinearColor(.002f,.009f,.022f,.95f),0,Top,W,H-Top);
        const FString Who=LumeName(Hero->Id,F.Seed);
        Label(FString::Printf(TEXT("%s     /     Decision %d     /     Tick %d"),*Who,Hero->Decisions,Decision.tick),
            Left,Top+17*K,23,White);
        Button(TEXT("F12   Learn more…"),Left+752*K,Top+10*K,185,EKeys::F12,true);
        Label(TEXT("SPACE    Resume        ENTER    Skip"),W-Left,Top+21*K,17,Gray,1.f);
        DrawRect(Alpha(Mint,.29f),Left,Top+58*K,1312*K,K);
        const auto Column=[&](int32 Index,const FString& Heading,const FString& Detail,const TCHAR* Line1,
                              const TCHAR* Line2,const TCHAR* Line3){
            const float X=Left+Index*450*K;
            Label(Heading,X,Top+76*K,23,Index==1?Gold:Mint);
            Label(Detail,X,Top+107*K,19,White);
            Label(Line1,X,Top+140*K,19,Gray);
            Label(Line2,X,Top+164*K,19,Gray);
            Label(Line3,X,Top+188*K,19,Gray);
        };
        Column(0,TEXT("Recurrent neural network"),TEXT("32 inputs     /     10 memory cells"),
            TEXT("Light, energy and touch feed into memory."),
            TEXT("Each cell keeps a different share of its"),
            TEXT("previous state between decisions."));
        Column(1,TEXT("Reinforcement learning"),
            FString::Printf(TEXT("Prediction error    %+.4f"),Decision.error),
            TEXT("The actor tries a move. The critic predicts"),
            TEXT("reward. The difference updates connections"),
            TEXT("that shaped earlier choices."));
        if(Sim.HasSocialMemory()){
            LLSocialView Recall{};
            Sim.Remember(Hero->Id,F.Tick,Recall);
            const FString Cue=Recall.neighbour?
                FString::Printf(TEXT("Nearest at this decision     %s #%d"),*LumeName(Recall.neighbour,F.Seed),Recall.neighbour):
                FString(TEXT("No neighbour in sight at this decision."));
            Column(2,TEXT("Social memory"),FString::Printf(TEXT("%d remembered     /     716 weights"),Recall.count),
                *Cue,
                TEXT("Four traces can shape the next move."),
                TEXT("Press F10 in the live world to see them."));
        }else Column(2,TEXT("Across generations"),TEXT("696 adjustable weights per Lume"),
            TEXT("Young Lumes can copy a successful adult."),
            TEXT("They inherit some learned weights, with"),
            TEXT("mutations, and start with fresh memory."));
    }else Label(TEXT("PAUSED        SPACE    Resume        ENTER    Skip"),W*.5f,24*K,16,White,.5f);
}else{
    const float Hint=Reveal(12.2f,13.f,19.52f,20.35f);
    if(Hint>.001f)Label(TEXT("SPACE    Inspect decision"),W-(A->DeskVisit?188:31)*K,H-42*K,16,Alpha(White,.84f*Hint),1.f);
}
