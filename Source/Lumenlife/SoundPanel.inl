if(A->bMixOpen){
    const float X=W*.5f-344*K,Y=H*.5f-255*K;
    Target(0,0,W/K,H/K,EKeys::Escape);
    DrawRect(Alpha(Navy,.48f),0,0,W,H);
    Target(X,Y,688,510,EKeys::AnyKey);
    Box(X,Y,688,510,Panel);
    Box(X,Y,688,2,Mint);
    Label(TEXT("Sound mix"),X+34*K,Y+23*K,34,White);
    Button(TEXT("F9    Close"),X+537*K,Y+22*K,119,EKeys::F9);
    Fit(A->NowPlaying(),X+35*K,Y+79*K,19,433,Gold);
    if(A->CanChangePiece())Button(TEXT("Enter   Next piece"),X+481*K,Y+70*K,175,EKeys::Enter);
    struct FMixControl {const TCHAR* Caption;int32 Amount;FKey Less,Track,More;};
    const FMixControl Controls[]={
        {TEXT("Music"),A->MusicLevel,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree},
        {TEXT("Creatures"),A->CreatureLevel,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix},
        {TEXT("Sea and rain"),A->SeaLevel,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine}
    };
    for(int32 I=0;I<3;++I){
        const auto& Row=Controls[I];
        const float Line=Y+(133+62*I)*K;
        const bool Active=I==A->MixRow;
        if(Active){
            Box(X+18*K,Line-7*K,652,52,Alpha(Petrol,.69f));
            Box(X+18*K,Line-7*K,3,52,Mint);
        }
        Label(Row.Caption,X+35*K,Line+6*K,21,Active?Mint:White);
        Button(TEXT("–"),X+207*K,Line,42,Row.Less);
        const float Left=X+260*K;
        const bool Hot=Target(Left,Line,258,38,Row.Track);
        const float Fill=Row.Amount*2.58f;
        Box(Left,Line+16*K,258,6,Alpha(Gray,.35f));
        Box(Left,Line+16*K,Fill,6,Active||Hot?Mint:Gray);
        Box(Left+(Fill-3)*K,Line+9*K,6,20,Hot?Gold:White);
        Button(TEXT("+"),X+529*K,Line,42,Row.More);
        Label(FString::Printf(TEXT("%d%%"),Row.Amount),X+652*K,Line+7*K,19,White,1.f);
    }
    Fit(TEXT("Music includes effects recorded with the three classic films."),X+35*K,Y+327*K,17,619,Gray);
    Button(A->bSilent?TEXT("M    Unmute all"):TEXT("M    Mute all"),X+35*K,Y+377*K,180,EKeys::M,A->bSilent);
    Button(TEXT("R    Reset"),X+226*K,Y+377*K,137,EKeys::R);
    Fit(TEXT("Saved on this device"),X+652*K,Y+386*K,17,263,Gray,1.f);
    Box(X+35*K,Y+441*K,617,1,Alpha(Gray,.27f));
    Fit(TEXT("Up / Down    Select       Left / Right    Adjust       Home / End    0 / 100%"),X+35*K,Y+461*K,17,620,Mint);
    return;
}
