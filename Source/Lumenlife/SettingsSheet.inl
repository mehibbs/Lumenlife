// This sheet consumes the whole HUD. Keep the page controls separate from
// the resolution row so additional preferences can share the same shell.
if(A->SettingsMenu){
    const auto& Menu=*A->SettingsMenu;
    const auto& R=Menu.Resolution;
    const auto X=[&](float D){return W*.5f+(D-334)*K;};
    const auto Y=[&](float D){return H*.5f+(D-180)*K;};
    DrawRect(Alpha(Navy,.59f),0,0,W,H);
    Box(X(0),Y(0),668,360,Panel);
    Box(X(0),Y(0),668,2,Mint);
    Label(TEXT("PAUSED"),X(34),Y(25),17,Mint);
    Fit(A->WorldLabel,X(634),Y(25),18,390,Gray,1);
    Box(X(34),Y(273),600,1,Alpha(Gray,.26f));

    if(A->ExitWindow>0.f){
        Label(A->DeskVisit?TEXT("Return to Simulate?"):TEXT("Quit Lumenlife?"),X(34),Y(65),37,White);
        Label(A->DeskVisit?TEXT("Your world will stay paused in Simulate."):
            TEXT("Return to the menu to save your sea before leaving."),X(34),Y(146),21,Gray);
        Button(TEXT("Esc    Back"),X(34),Y(296),160,EKeys::Escape,true);
        Button(A->DeskVisit?TEXT("Q    Return"):TEXT("Q    Confirm quit"),X(444),Y(296),190,EKeys::Q);
        return;
    }

    const FIntPoint Size=R.Selected();
    const FString Pixels=FString::Printf(TEXT("%d × %d"),Size.X,Size.Y);
    if(R.Previewing()){
        const double Remaining=FMath::Max(0.,R.Deadline-FPlatformTime::Seconds());
        const int32 Seconds=FMath::CeilToInt32(Remaining);
        Label(TEXT("Keep this resolution?"),X(34),Y(55),36,White);
        Label(Pixels,X(34),Y(127),34,Mint);
        Label(FString::Printf(TEXT("Restoring %d × %d in %d s"),R.Original.X,R.Original.Y,Seconds),
            X(34),Y(192),21,Gold);
        Box(X(34),Y(239),600*float(Remaining/R.PreviewSeconds),3,Gold);
        Button(TEXT("Esc    Revert"),X(34),Y(296),168,EKeys::Escape);
        if(R.Ready)Button(TEXT("Enter    Keep"),X(444),Y(296),190,EKeys::Enter,true);
        else Label(TEXT("Resizing…"),X(634),Y(302),20,Gray,1);
        return;
    }

    Label(TEXT("Settings"),X(34),Y(52),37,White);
    Label(A->DeskVisit ? TEXT("This visit") : TEXT("All seas on this device"),X(634),Y(67),18,Gray,1);
    Box(X(34),Y(123),600,67,Alpha(Petrol,.67f));
    Label(TEXT("Resolution"),X(51),Y(142),23,White);
    Button(TEXT("←"),X(266),Y(137),46,EKeys::Left);
    Label(Pixels,X(442),Y(141),24,Mint,.5f);
    Button(TEXT("→"),X(572),Y(137),46,EKeys::Right);
    const TCHAR* Mode=Size==R.Desktop?TEXT("Desktop · borderless"):TEXT("Windowed");
    const FString Hint=FString::Printf(TEXT("%s    /    Left and right to choose"),Mode);
    Fit(Menu.Notice.IsEmpty()?Hint:Menu.Notice,X(34),Y(217),18,394,Menu.Notice.IsEmpty()?Gray:Gold);
    Button(TEXT("Enter    Preview"),X(444),Y(208),190,EKeys::Enter,true);

    Button(TEXT("Esc    Back"),X(34),Y(296),160,EKeys::Escape);
    Button(A->DeskVisit?TEXT("Ctrl+S    Save sea"):TEXT("S    Save sea"),X(203),Y(296),165,EKeys::S);
    Button(A->DeskVisit?TEXT("F11    Simulate"):TEXT("Q    Quit…"),X(482),Y(296),152,A->DeskVisit?EKeys::F11:EKeys::Q);
    return;
}
