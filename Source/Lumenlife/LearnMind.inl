// Both pictures use the post-learning weights and inputs of a single
// decision. A first decision has no earlier memory to remove.
if(Topic==ELearnTopic::Network||Topic==ELearnTopic::Memory){
    const bool bExample=!Mind||(Topic==ELearnTopic::Memory&&Body->Decisions<2);
    LLMind Example{};
    if(bExample){
        // A sparse worked example with one food input, bias and self-feedback.
        Example.inputs[0]=1.f;
        Example.inputs[2]=.75f;
        const float Old[]={.65f,-.3f,.6f,.4f,-.6f,.3f,-.4f,-.7f,.2f,.55f};
        for(int32 J=0;J<10;J++){
            Example.previous[J]=Old[J];
            Example.hidden[J][0]=J%2?.25f:-.25f;
            Example.hidden[J][2]=.8f-.15f*J;
            Example.hidden[J][32+J]=.5f;
        }
    }
    const LLMind& D=bExample?Example:*Mind;
    const FString Origin=bExample?FString(TEXT("Worked example")):FString::Printf(TEXT("%s   /   Tick %d"),*Name,D.tick);
    const auto Product=[&](int32 J,int32 I){
        return D.hidden[J][I]*(I<32?D.inputs[I]:D.previous[I-32]);
    };
    const auto Sum=[&](int32 J,int32 Count,int32 Omit=-1){
        float Total=0.f;
        for(int32 I=0;I<Count;I++)if(I!=Omit)Total+=Product(J,I);
        return Total;
    };
    if(Topic==ELearnTopic::Network){
        // Pick a conspicuous named signal, even when the Lume is alone.
        struct FSignal {int32 Index;const TCHAR* Label;};
        const FSignal Signals[]={
            {1,TEXT("Energy")},{2,TEXT("Food nearby")},{5,TEXT("Pearl nearby")},
            {8,TEXT("Lume nearby")},{11,TEXT("Crowding")},{19,TEXT("Alarm")},
            {21,TEXT("Dry ground")},{24,TEXT("Last turn")},{25,TEXT("Last thrust")}
        };
        FSignal Signal{0,TEXT("Constant")};
        int32 Cell=0;
        float Largest=0.f;
        for(const FSignal& Candidate:Signals)for(int32 J=0;J<10;J++){
            const float Magnitude=FMath::Abs(Product(J,Candidate.Index));
            if(Magnitude>Largest){Largest=Magnitude;Signal=Candidate;Cell=J;}
        }
        if(Largest<.01f){
            Signal={0,TEXT("Constant")};
            for(int32 J=0;J<10;J++)if(FMath::Abs(Product(J,0))>FMath::Abs(Product(Cell,0)))Cell=J;
        }
        const int32 Input=Signal.Index;
        const float Part=Product(Cell,Input);
        const float Full=Sum(Cell,42),Rest=Sum(Cell,42,Input);
        Card(TEXT("What does a neural connection do?"),
            TEXT("Each connection multiplies a signal by a number called a weight."),
            Origin,bTry?TEXT("Restore weight"):TEXT("Set weight to zero"),
            bTry?(Part<0?TEXT("The sum rises because the link was subtracting from it."):
                         TEXT("The sum falls because the link was adding to it.")):
                TEXT("This memory cell adds up 32 weighted inputs and 10 weighted memory values."),
            bTry?TEXT("Only this diagram changed. The other 41 contributions stayed the same."):
                TEXT("If you set this weight to zero, will the sum rise or fall?"));

        const auto Number=[](float V){
            return FMath::Abs(V)<.0005f?FString(TEXT("0.000")):FString::Printf(TEXT("%+.3f"),V);
        };
        const auto Node=[&](float X,float Y,float V,FLinearColor Hue){
            Dot(X,Y,48,Alpha(Hue,.08f));
            Ring(X,Y,48,Hue);
            Text(Number(V),X,Y-14,24,84,White);
        };
        Text(Signal.Label,84,9,21,157,Mint);
        Text(TEXT("Weight"),262,9,21,146,Gold);
        Text(TEXT("Contribution"),440,9,21,169,White);
        Node(84,96,D.inputs[Input],Mint);
        Text(TEXT("×"),173,74,34,45,Gray);
        Node(262,96,bTry?0.f:D.hidden[Cell][Input],bTry?Gray:Gold);
        Text(TEXT("="),351,74,34,45,Gray);
        Node(440,96,bTry?0.f:Part,bTry?Gray:Gold);

        // One dot per remaining connection. Brighter for larger contributions.
        int32 N=0;
        for(int32 I=0;I<42;I++)if(I!=Input){
            const float Strength=FMath::Min(1.f,3.f*FMath::Abs(Product(Cell,I)));
            Dot(50+20*(N%14),184+22*(N/14),4+3*Strength,Alpha(Sky,.33f+.67f*Strength));
            ++N;
        }
        Text(TEXT("Other 41 connections"),180,253,21,315,Sky);
        Arrow(337,216,385,216,Sky);
        Node(440,216,Rest,Sky);
        if(!bTry)Arrow(494,96,591,142,Gold,3);
        else{
            Line(494,96,531,114,Gray);
            Line(554,125,591,142,Gray);
            Line(543,109,534,126,Gray);
            Line(551,113,542,130,Gray);
        }
        Arrow(494,216,591,170,Sky,3);
        Ring(618,156,24,Gray);
        Text(TEXT("+"),618,136,31,38,White);
        Arrow(650,156,739,156,White,3);
        const FLinearColor Hue=bTry?Gold:Mint;
        Text(FString::Printf(TEXT("Memory cell %d"),Cell+1),830,27,23,245,White);
        Ring(830,156,81,Alpha(Hue,.22f));
        Ring(830,156,73,Hue,3);
        Dot(830,156,71,Alpha(Hue,.1f));
        Text(TEXT("Sum"),830,119,20,119,Hue);
        Text(Number(bTry?Rest:Full),830,148,32,130,White);
        Text(bTry?TEXT("Original sum   ")+Number(Full):FString(TEXT("42 connections")),830,253,20,282,Gray);
    }
    if(Topic==ELearnTopic::Memory){
        // As in brain.h::respond, start from the previous state. Zeroing it
        // removes both its weighted inputs and its direct carry-over.
        float Updated[10],Empty[10];
        int32 Most=0;
        const auto Blend=[](float Prior,float Z,int32 Index){
            const float Fresh=Z/FMath::Sqrt(1.f+Z*Z);
            return Prior+(.18f+.055f*Index)*(Fresh-Prior);
        };
        for(int32 J=0;J<10;J++){
            Updated[J]=bExample?Blend(D.previous[J],Sum(J,42),J):Body->Memory[J];
            Empty[J]=Blend(0.f,Sum(J,32),J);
            if(FMath::Abs(Updated[J]-Empty[J])>FMath::Abs(Updated[Most]-Empty[Most]))Most=J;
        }
        Card(TEXT("How does a network remember?"),
            TEXT("A recurrent network feeds its memory back into the next decision."),
            Origin,bTry?TEXT("Restore memory"):TEXT("Try empty memory"),
            bTry?FString::Printf(TEXT("With the same inputs and weights, cell %d changes from %+.3f to %+.3f."),
                Most+1,Updated[Most],Empty[Most]):
                FString(TEXT("Each of ten cells blends part of its old value with a fresh signal.")),
            bTry?TEXT("Hollow circles mark the original values. Only the diagram changed."):
                TEXT("What if all ten cells had started this decision at zero?"));

        const auto Cells=[&](float X,const FString& Heading,const float* Original,const float* Trial,FLinearColor Hue){
            Text(Heading,X,11,22,307,Hue);
            const float Axis=Trial?980.f:20.f;
            Text(TEXT("+1"),Axis,45,16,28,Gray);
            Text(TEXT("0"),Axis,123,16,28,Gray);
            Text(TEXT("-1"),Axis,201,16,28,Gray);
            for(int32 J=0;J<10;J++){
                const float U=X+(J-4.5f)*29.f;
                const float V=bTry?(Trial?Trial[J]:0.f):Original[J];
                const bool bMark=bTry&&J==Most&&Trial;
                Rect(U-7,55,14,156,Faint);
                Rect(U-7,133-78*FMath::Max(V,0.f),14,78*FMath::Abs(V),bMark?Gold:Hue);
                Line(U-10,133,U+10,133,Gray,1);
                Dot(U,133-78*V,4,bMark?Gold:Hue);
                if(bTry)Ring(U,133-78*Original[J],6,White);
                Text(FString::FromInt(J+1),U,217,18,27,bMark?Gold:Gray);
            }
        };
        Cells(176,bTry?TEXT("Empty memory"):TEXT("Previous memory"),D.previous,nullptr,Sky);
        Cells(824,TEXT("Updated memory"),Updated,Empty,Mint);
        Text(TEXT("32 inputs"),500,11,21,180,White);
        for(int32 I=0;I<32;I++)
            Dot(395+14*(I%16),52+14*(I/16),3.f,Alpha(Mint,.25f+.75f*FMath::Min(1.f,FMath::Abs(D.inputs[I]))));
        Arrow(500,76,500,102,Mint);
        Arrow(337,133,435,151,bTry?Gray:Sky,3);
        Dot(500,157,49,Alpha(Mint,.1f));
        Ring(500,157,49,Mint);
        Text(TEXT("Mix"),500,141,25,88,White);
        Arrow(564,151,663,133,Mint,3);
        Line(824,248,824,274,Mint);
        Line(824,274,592,274,Mint);
        Text(TEXT("Next decision"),500,261,21,170,White);
        Line(408,274,176,274,Sky);
        Arrow(176,274,176,248,Sky);
    }
}
