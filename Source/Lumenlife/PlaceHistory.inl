// The journey follows a structure. This panel keeps the selected frond's
// location fixed even when the original structure disappears.
if(Shelter){
    const auto& History=A->Places->History;
    Button(History.Open?TEXT("R    Back to route"):TEXT("R    Place history"),
        XAt(700),YAt(77),193,EKeys::R,History.Open);
    if(History.Open){
        if(!History.Complete){
            Text(TEXT("This history is too large to display in full."),820,350,25,900,White,.5f);
            Text(TEXT("Press R to return to the route."),820,395,20,850,Gray,.5f);
            return;
        }
        using EPlaceEntry=LumePlaces::EEntry;
        const auto Person=[&](int32 Id){
            return FString::Printf(TEXT("%s #%d"),*LumeName(Id,Book.Seed),Id);
        };
        Text(TEXT("Place history"),350,128,31,260,White);
        Text(FString::Printf(TEXT("Within 96 units of frond #%d at tick %d    /    %.1f, %.1f"),
            Use.Piece,Use.Tick,History.Centre.X,History.Centre.Y),1289,139,19,665,Sky,1);
        Rect(350,175,939,405,Sea);
        const int32 FirstRow=History.Offset();
        for(int32 I=0;FirstRow+I<History.End();I++){
            const auto& Event=History.Entries[FirstRow+I];
            const float Y=176+I*57.5f;
            FString Action,Title,Detail,Aside;
            FLinearColor Colour=Sky;
            switch(Event.Kind){
            case EPlaceEntry::Change:
                Action=TEXT("Change");Colour=Gold;
                Title=TEXT("The selected shelter changed");
                Detail=TEXT("The original grouping ends here. The location stays fixed.");
                break;
            case EPlaceEntry::Placement:
            case EPlaceEntry::Repair:
                if(Event.Kind==EPlaceEntry::Repair){
                    Action=TEXT("Join");Colour=Mint;
                    Title=FString::Printf(TEXT("%s joined #%d to #%d"),*Person(Event.Id),Event.Piece,Event.Other);
                    Aside=TEXT("After a broken link");
                }else{
                    Action=TEXT("Placement");
                    Title=FString::Printf(TEXT("%s placed frond #%d"),*Person(Event.Id),Event.Piece);
                }
                Detail=Event.Born<Book.Start?
                    FString::Printf(TEXT("Frond #%d predates this window    /    revision %d"),Event.Piece,Event.Revision):
                    FString::Printf(TEXT("Frond #%d appeared at %d    /    revision %d"),Event.Piece,Event.Born,Event.Revision);
                if(Event.bCauseKnown){
                    FString Causes;
                    const auto AddCause=[&](unsigned Flag,const TCHAR* TextValue){
                        if(Event.Causes&Flag){
                            if(!Causes.IsEmpty())Causes+=TEXT(" + ");
                            Causes+=TextValue;
                        }
                    };
                    AddCause(LL_RELEASE_MOTOR,TEXT("grip opened"));
                    AddCause(LL_RELEASE_STRAIN,TEXT("strain limit"));
                    AddCause(LL_RELEASE_STARVED,TEXT("energy depleted"));
                    AddCause(LL_RELEASE_AGE,TEXT("age limit"));
                    AddCause(LL_RELEASE_CONTROLS,TEXT("grip disabled"));
                    if(!Causes.IsEmpty())Detail=FString::Printf(TEXT("Revision %d    /    Release    %s"),Event.Revision,*Causes);
                }else Detail+=TEXT("    /    Release unrecorded");
                break;
            case EPlaceEntry::Visit:{
                Action=Event.LeftShelter?TEXT("Return"):TEXT("Shade");Colour=Event.Selected?Gold:Mint;
                Title=FString::Printf(TEXT("%s benefited from frond #%d"),*Person(Event.Id),Event.Piece);
                const auto& Visitor=Book.Tracks.find(Event.Id)->second;
                const FString Context=Event.LeftShelter?FString::Printf(TEXT("Left this shelter at %d"),Event.LeftShelter):
                    FString::Printf(TEXT("Visitor generation %d"),Visitor.Generation);
                Detail=FString::Printf(TEXT("%s    /    placed by %s    /    revision %d"),
                    *Context,*Person(Event.Other),Event.Revision);
                if(Event.Released)Detail+=FString::Printf(TEXT("    /    released %d"),Event.Released);
                if(Event.MoverDied&&Event.MoverDied<Event.Tick)
                    Detail+=FString::Printf(TEXT("    /    placer died %d"),Event.MoverDied);
                Aside=Event.Selected?TEXT("Selected visit"):Event.Same?TEXT("Same shelter"):
                    Event.Shared==Event.Total&&Event.Total==int32(Site->Pieces.size())?TEXT("Same pieces, other episode"):
                    Event.Shared?FString::Printf(TEXT("%d of %d pieces in common"),Event.Shared,Event.Total):
                    FString(TEXT("No pieces in common"));
                break;
            }
            case EPlaceEntry::Death:
                Action=TEXT("Death");Colour=Gray;
                Title=FString::Printf(TEXT("%s died"),*Person(Event.Id));
                Detail=Event.InsideAtDeath?TEXT("Inside this area"):TEXT("Outside this area");
                Aside=Event.Other==History.Guest?TEXT("Guest"):Event.Other==History.Mover?TEXT("Mover"):TEXT("Guest and mover");
                break;
            case EPlaceEntry::Empty:
                Action=TEXT("Empty");Colour=Gold;
                Title=FString::Printf(TEXT("No Lume inside for %.2f seconds"),(Event.Other+1-Event.Tick)/16.);
                Detail=FString::Printf(TEXT("Ticks %d – %d    /    all living positions checked"),Event.Tick,Event.Other);
                Aside=Event.Other==Book.Through?TEXT("Through this tick"):
                    FString::Printf(TEXT("Occupied at %d"),Event.Other+1);
                break;
            }
            if(Event.Selected)Rect(350,Y,939,56,Petrol);
            if(I)Rect(350,Y,939,1,Dim);
            Text(FString::FromInt(Event.Tick),447,Y+16,19,90,Event.Selected?Gold:Gray,1);
            Rect(460,Y+10,3,36,Colour);
            Text(Action,476,Y+16,18,108,Colour);
            Text(Title,594,Y+3,21,466,White);
            Text(Detail,594,Y+30,17,677,Gray);
            Text(Aside,1274,Y+5,18,204,Colour,1);
        }
        if(History.Pages()>1){
            Button(TEXT("Left    Previous"),XAt(350),YAt(592),156,EKeys::Left);
            Button(TEXT("Right    Next"),XAt(514),YAt(592),156,EKeys::Right);
        }
        Text(FString::Printf(TEXT("%d of %d"),History.Page+1,History.Pages()),685,601,18,118,Gray);
        Text(History.bCauseGap?TEXT("Some release causes could not be checked."):
            TEXT("Pieces are compared with the selected shelter."),1289,601,18,478,Gray,1);
        Text(TEXT("Mint marks any Lume inside    /    gaps over 6 seconds listed"),350,650,18,605,White);
        Text(FString::Printf(TEXT("Longest gap %.2f s   /   %s now"),History.Longest/16.,
            History.Presence.back()?TEXT("Occupied"):TEXT("Empty")),1289,650,18,316,Gold,1);
        const int32 Length=int32(History.Presence.size());
        Rect(350,688,939,14,Dim);
        for(int32 I=0;I<Length;){
            const int32 Begin=I;
            const bool Occupied=History.Presence[I]!=0;
            while(I<Length&&bool(History.Presence[I])==Occupied)++I;
            if(Occupied)Rect(350+939.f*Begin/Length,688,939.f*(I-Begin)/Length,14,Mint);
        }
        const float Marker=936.f*(Use.Tick-Book.Start)/FMath::Max(1,Length-1);
        Rect(350+Marker,683,3,24,Gold);
        return;
    }
}
