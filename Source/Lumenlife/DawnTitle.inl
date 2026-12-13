// Keep the companion and the bright rim of the planet clear. By the time
// the sun leaves the horizon the lens is already accelerating into the sea.
if(T<5.65f){
    const float Light=Reveal(0.f,.24f,4.78f,5.65f);
    const float Approach=FMath::SmoothStep(0.f,5.65f,T);
    const float Width=FMath::Min(W,1.94f*H)*(.602f+.069f*Approach);
    const float CY=H*(.72f-.039f*Approach);
    DrawLumeWordmark(Canvas,.5f*W,CY,Width,Light,T,.35f+.39f*Approach);
    const float Credit=Reveal(1.34f,2.19f,4.51f,5.24f);
    Label(TEXT("Created by Matt Hibbs"),.5f*W,CY+Width*.096f,25.f,Alpha(White,Credit),.5f);
}
