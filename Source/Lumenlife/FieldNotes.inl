// DrawHUD's sheet and hit rectangles use the same scale as the inspector.
// All counts and both versions of the grip response come from this tick.
if(A->bWorks){
    Sheet(617,EKeys::B,TEXT("Field notes"));
    const float LX=PX+21*K,RX=PX+352*K;
    const auto At=[&](float Y){return PY+Y*K;};
    const LLPicture& Picture=Sim.Sample();
    const LLActor* Lume=nullptr;
    int32 Carried=0;
    for(int32 I=0;I<Picture.count;++I){
        const LLActor& Body=Picture.actors[I];
        if(Body.holding)++Carried;
        if(Body.id==F.Focus)Lume=&Body;
    }

    if(Reeds.count){
        const int32 Counts[]={Carried,Reeds.links,Reeds.repairs};
        const TCHAR* Columns[]={TEXT("Held now"),TEXT("Bonds now"),TEXT("Rejoined")};
        for(int32 I=0;I<3;++I){
            const float X=LX+I*114*K;
            Fit(FString::FromInt(Counts[I]),X,At(59),27,101,I==2?Gold:Mint);
            Label(Columns[I],X,At(92),16,Gray);
        }
        Rule(124);
        Field(138,TEXT("Useful moves"),FString::Printf(TEXT("%d of %d"),Reeds.useful,Reeds.placements),White);
        Field(166,TEXT("Shelter visits"),FString::Printf(TEXT("%d   /   %d by others"),Reeds.uses,Reeds.shared),White);
        Field(194,TEXT("Energy saved"),FString::Printf(TEXT("%.2f"),Reeds.saved),Mint);
        Fit(TEXT("A move counts when the new shade saves energy."),LX,At(221),16,331,Gray);
    }else{
        Label(TEXT("The first fronds"),LX,At(72),22,Gold);
        Label(TEXT("After landfall, watch the shoreline."),LX,At(111),18,White);
        Label(TEXT("Lumes can pull fronds into new places."),LX,At(137),18,White);
        Label(TEXT("Wet fronds can stick together."),LX,At(163),18,White);
        Label(TEXT("Will another Lume find shade there?"),LX,At(206),17,Mint);
    }
    Rule(253);
    if(Reeds.firstSite){
        Label(TEXT("First shared shelter"),LX,At(265),20,Gold);
        Label(Clock(Reeds.firstSite/16),RX,At(267),17,Gray,1);
        Fit(FString::Printf(TEXT("%s found shade by a frond %s moved."),
            *LumeName(Reeds.siteUser,F.Seed),*LumeName(Reeds.siteMaker,F.Seed)),LX,At(295),18,331,White);
        Fit(FString::Printf(TEXT("%d fronds     /     %d movers     /     %d visitors"),
            Reeds.siteCount,Reeds.siteMakers,Reeds.siteUsers),LX,At(321),16,331,Gray);
    }else{
        Label(TEXT("Signs of a shared shelter"),LX,At(265),20,Gold);
        const int32 Times[]={Reeds.firstMove,Reeds.firstBuild,Reeds.firstShared};
        const TCHAR* Steps[]={TEXT("First move"),TEXT("First bond"),TEXT("Others visit")};
        for(int32 I=0;I<3;++I){
            const float X=LX+114*I*K;
            Fit(Steps[I],X,At(296),16,102,Gray);
            Fit(Times[I]?Clock(Times[I]/16):FString(TEXT("Waiting")),X,At(320),17,102,Times[I]?Mint:Gray);
        }
    }
    Rule(355);
    if(Lume){
        Fit(A->Subject(),LX,At(368),22,170,White);
        const FString State=Lume->holding?FString::Printf(TEXT("Holding frond %d"),Lume->holding):
            (Lume->assist>0.f?FString(TEXT("Saving energy")):FString(TEXT("Hands free")));
        Fit(State,RX,At(372),17,152,Lume->holding||Lume->assist>0.f?Mint:Gray,1);
        const auto Trait=[&](float X,const TCHAR* Name,float V,float Parent){
            Label(Name,X,At(405),17,Gray);
            Label(FString::Printf(TEXT("%.0f%%"),V*100.f),X+154*K,At(405),17,White,1);
            Box(X,At(432),154,4,Alpha(Gray,.22f));
            Box(X,At(432),154*V,4,Mint);
            if(Lume->parent)Box(X+(154*Parent-1)*K,At(428),2,12,Gold);
        };
        Trait(LX,TEXT("Reach"),Lume->reach,Lume->originReach);
        Trait(LX+177*K,TEXT("Strength"),Lume->power,Lume->originPower);
        if(Lume->parent)Fit(FString::Printf(TEXT("Gold marks show the traits of parent %s."),
            *LumeName(Lume->parent,F.Seed)),LX,At(447),16,331,Gold);
        else Label(TEXT("Founder of this line"),LX,At(447),16,Gold);
        if(Lume->handDecisions){
            // The birth and current heads receive identical sensations and
            // memory. The actual pressure also includes exploration.
            Label(TEXT("Grip"),LX,At(478),17,White);
            const float Values[]={Lume->handBirth,Lume->handNow,Lume->grip};
            const TCHAR* Captions[]={TEXT("Inherited"),TEXT("Now"),TEXT("Actual")};
            for(int32 I=0;I<3;++I){
                const float X=RX-(2-I)*92*K;
                Label(Captions[I],X,At(478),16,Gray,1);
                Label(FString::Printf(TEXT("%+.2f"),Values[I]),X,At(502),18,I==1?Mint:White,1);
            }
            Fit(TEXT("Higher means tighter. Lumes also try new pressures."),LX,At(528),15,331,Gray);
        }else Fit(TEXT("Grip responses appear after the first fronds."),LX,At(493),17,331,Gray);
    }else Label(A->DeskVisit?TEXT("No Lume selected"):TEXT("Waiting for a new family"),LX,At(373),18,Gray);
    if(Sim.IsWorkingShore()&&Reeds.firstCarry){
        Button(TEXT("X   Carrier"),LX,At(561),98,EKeys::X);
        Button(TEXT("V   Reed history"),LX+103*K,At(561),136,EKeys::V);
        if(Reeds.firstSite)Button(TEXT("U   Film"),LX+244*K,At(561),87,EKeys::U);
    }else{
        if(Reeds.firstCarry)Button(TEXT("X   Follow carrier"),LX,At(561),164,EKeys::X);
        if(!A->DeskVisit&&Reeds.firstSite)Button(TEXT("U   Replay film"),LX+169*K,At(561),162,EKeys::U);
    }
}
