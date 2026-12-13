#include "LumeClock.h"

// Keep the short windows that the historical camera actually uses.
// ll_history_step never receives the live timeline as a destination here.
void FLumeClock::Pin(int32 Tick)
{
    int32 I=Rewind.Num()-1;
    while(I>0&&Rewind[I].Tick>Tick)--I;
    const FStamp& Src=Rewind[I];
    for(const FStamp& P:Reel)if(P.Tick==Src.Tick)return;
    FStamp& P=Reel.AddDefaulted_GetRef();
    P.Tick=Src.Tick;P.Data=Src.Data;P.Notes=MakeUnique<LLHistory>(*Src.Notes);
}

void FLumeClock::Preserve(int32 Tick)
{
    // At high playback rates the live clock can be a few ticks past the
    // event. Rebuild the exact moment before reading a frond's history.
    Pin(Tick);
    const FStamp& P=Reel[0];
    Preview=P.Data;*PastNotes=*P.Notes;
    ll_history_step(Preview.GetData(),PastNotes.Get(),Tick-P.Tick);
    const LLMaterials& M=*ll_materials(Preview.GetData());
    if(M.sitePiece<1||M.sitePiece>M.count){Reel.Reset();return;}
    const LLFrond& Joint=M.pieces[M.sitePiece-1];
    Site.Tick=Tick;Site.Piece=M.sitePiece;Site.Maker=M.siteMaker;Site.Guest=M.siteUser;
    Site.Members=M.siteCount;Site.Builders=M.siteMakers;Site.Visitors=M.siteUsers;
    Site.X=M.siteX*10.;Site.Y=M.siteY*10.;
    Site.HasLink=Joint.joined>0&&Joint.joined-96>=Tick-4800;
    Site.HasUse=M.siteLast>0&&M.siteLast-64>=Tick-4800;
    // Older sites can have joints that predate our entire recorded window.
    // In that case the camera studies the structure as it stood at discovery.
    Site.Use=Site.HasUse?M.siteLast:Tick;
    Site.Link=Site.HasLink?Joint.joined:Site.Use-64;
    Pin(Site.Link-96);
    Pin(Site.Use-64);
    Pin(Tick-32);
}
void FLumeClock::ShowReel(double Tick)
{
    check(!Reel.IsEmpty());
    const FStamp* Best=nullptr;
    for(const FStamp& P:Reel)if(P.Tick<=Tick&&(!Best||P.Tick>Best->Tick))Best=&P;
    if(!Best){
        Best=&Reel[0];
        for(const FStamp& P:Reel)if(P.Tick<Best->Tick)Best=&P;
    }
    At=FMath::Clamp(Tick,double(Best->Tick),double(Site.Tick));
    const int32 Wanted=FMath::FloorToInt(At);
    if(!bPreview||ll_tick(Preview.GetData())>Wanted||ll_tick(Preview.GetData())<Best->Tick){
        Preview=Best->Data;*PastNotes=*Best->Notes;
    }
    ll_history_step(Preview.GetData(),PastNotes.Get(),Wanted-ll_tick(Preview.GetData()));
    bPreview=true;
    Render();
}
