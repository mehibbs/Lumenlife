#include "Landfall.h"
#include "PlaceView.h"

TSharedPtr<FPlaceView> FLumeClock::ReadPlaces() const
{
    if(!Frame.bWild||Review||!Ledger.Complete()||Rewind.IsEmpty()||Frame.Tick<Oldest()||
       Frame.Tick!=Record().tick||Frame.Tick!=ll_tick(Source().GetData()))return nullptr;
    int32 FirstId=1;
    if(Record().epoch>1){
        // Placed material can survive its makers and even a reseeding.
        // Restrict guest credits to makers from this founding population.
        TArray<FLifeRow> Lives;
        Ledger.ReadAt(Frame.Tick,Lives);
        const FLifeRow* Founder=Lives.FindByPredicate([this](const FLifeRow& R){return R.Era==Record().epoch;});
        if(!Founder)return nullptr;
        FirstId=Founder->Id;
    }
    for(int32 I=Rewind.Num()-1;I>=0;--I){
        const FStamp& Stamp=Rewind[I];
        if(Stamp.Tick>Oldest())continue;
        auto View=MakeShared<FPlaceView>();
        View->Run=Ledger.RunId();
        View->Reader=MakeUnique<LumePlaces::FReader>(Stamp.Data.GetData(),Source().GetData(),
            Frame.Seed,Record().epoch,FirstId,Oldest());
        return View;
    }
    return nullptr;
}

void ALumeStage::DevelopPlaces()
{
    auto& Reader=*Places->Reader;
    const auto& Book=Reader.Book;
    if(Places->Run!=Simulation.Ledger.RunId()||Book.Seed!=Simulation.Frame.Seed||
       Reader.Social!=Simulation.HasSocialMemory()||Book.Epoch!=Simulation.Record().epoch||
       Book.Through!=Simulation.Frame.Tick||Book.From!=Simulation.Oldest()){
        Reader.Failed=true;
        return;
    }
    if(Reader.Failed||Book.Ready)return;
    // The native integrator has one active context. Stay on the game thread
    // and yield between short batches so a player can close mid-read.
    const double Deadline=FPlatformTime::Seconds()+.005;
    do{
        Reader.Step(8);
    }while(!Reader.Failed&&!Book.Ready&&FPlatformTime::Seconds()<Deadline);
    if(Book.Ready)Places->Selection.Open(Book);
}

void ALumeStage::PlaceInput(FKey Button)
{
    if(!Places){
        Places=Simulation.ReadPlaces();
        if(!Places){Note(TEXT("Places needs a verified replay window."));return;}
        Places->WasPaused=bFreeze;
        bFreeze=true;ExitWindow=0.f;Hits.Reset();
        Sound();
        return;
    }
    const auto Key=[&](FKey K){return Button.IsValid()?K==Button:Observer->WasInputKeyJustPressed(K);};
    if(Key(EKeys::Escape)||Key(EKeys::F7)){
        bFreeze=Places->WasPaused;
        Places.Reset();Hits.Reset();
        Sound();
        return;
    }
    const auto& R=*Places->Reader;
    const auto& B=R.Book;
    if(R.Failed||!B.Ready)return;
    auto& V=Places->Selection;
    const int32 Count=int32(B.Pages[V.Tab].size());
    const FKey Tabs[]={EKeys::Q,EKeys::W,EKeys::E};
    for(int32 I=0;I<3;I++)if(Key(Tabs[I])){V.Select(B,I,0);return;}
    if(Key(EKeys::Tab)){V.Select(B,(V.Tab+1)%3,0);return;}
    if(!Count)return;
    for(int32 I=0;I<V.Rows;I++)if(Key(FWildlife::RowKey(I))&&V.Offset()+I<Count){
        V.Select(B,V.Tab,V.Offset()+I);return;
    }
    if(Key(EKeys::PageUp))V.Select(B,V.Tab,V.Offset()>0?V.Offset()-V.Rows:(Count-1)/V.Rows*V.Rows);
    else if(Key(EKeys::PageDown))V.Select(B,V.Tab,V.Offset()+V.Rows<Count?V.Offset()+V.Rows:0);
    else if(Key(EKeys::Up))V.Select(B,V.Tab,(V.Index+Count-1)%Count);
    else if(Key(EKeys::Down))V.Select(B,V.Tab,(V.Index+1)%Count);
    else if(Key(EKeys::Left))V.NextVisit(B,-1);
    else if(Key(EKeys::Right))V.NextVisit(B,1);
    else return;
}
