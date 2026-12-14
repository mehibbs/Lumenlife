#include <cassert>
#include <cstdio>
#include "../../Source/Lumenlife/JourneyArchive.h"
#include "../../Source/Lumenlife/DistrictPanel.h"

int main()
{
    using namespace JourneyArchive;
    auto R=std::make_unique<FRecording>();
    assert(R->Begin()&&!R->Begin());
    std::vector<unsigned char> Copy(ll_size());
    assert(!R->Restore(Copy.data(),First));
    while(!R->Book.Ready){
        if(!R->Advance()){
            std::printf("Rejected tick %d after %zu receipts and %d hashes\n",
                ll_tick(R->State.data()),R->Evidence.Guests.size(),R->Checked);
            return 1;
        }
    }
    assert(!R->Advance()&&!R->Restore(Copy.data(),First-1)&&!R->Restore(Copy.data(),Through+1));
    for(const FStamp& Key:Checks){
        assert(R->Restore(Copy.data(),Key.Tick)&&ll_valid(Copy.data()));
        assert(ll_hash(Copy.data())==Key.World&&ll_tide_hash(Copy.data())==Key.Tide);
    }
    assert(Copy==R->State);
    assert(R->Evidence.Guests.size()==28);
    using namespace LumeDistrict;
    FClip C;
    C.Sea={{1,2,3,4},Seed,LL_RULE_WILD,Epoch};
    C.Archived=C.Verified=true;C.Book=&R->Book;C.Initial=6;
    assert(C.Map.Build(R->Book,&R->Evidence)&&C.Map.Complete&&C.Map.SiteCount==2);
    assert(C.Map.TripCount==8&&C.Map.Sites[0].Shade+C.Map.Sites[1].Shade==28);
    FPanel Panel;
    assert(Panel.Open(C)&&Panel.Id()==312&&Panel.AtEnd());
    Panel.Input(EKey::PageUp);
    assert(Panel.Id()==280&&Panel.Trip().Birth==19474&&Panel.Trip().Carry==91&&
        Panel.Trip().CarryBorn==3887&&Panel.Trip().HoldKnown&&Panel.Trip().Returned);
    assert(Panel.Trip().Depart==22044&&Panel.Trip().Arrive==22080);
    Panel.Input(EKey::PageDown);
    for(int T:{22270,22198,22152,22017}){
        Panel.Input(EKey::Up);assert(Panel.Tick()==T);
    }
    Panel.Input(EKey::PageDown);
    assert(Panel.Id()==324&&Panel.Trip().FromUse==22334&&Panel.Trip().ToUse==23187);
    int Samples=0;
    for(int I=0;I<C.Map.TripCount;++I){
        const auto& Trip=C.Map.Trips[I];
        assert(R->Restore(Copy.data(),Trip.First));
        for(int T=Trip.First;T<=Trip.Last;++T){
            if(T!=Trip.First)ll_step(Copy.data(),1);
            ll_view(Copy.data(),R->Frame.get());
            FPoint P;
            assert(C.Map.Sample(R->Book,I,T,P));
            const auto* Actors=R->Frame->actors;
            const auto* End=Actors+R->Frame->count;
            const auto* A=std::find_if(Actors,End,[&](const LLActor& V){return V.id==Trip.Id;});
            assert(A!=End&&A->birthTick==Trip.Birth&&P.X==A->x&&P.Y==A->y);
            if(Trip.Carry&&T>=Trip.Depart-1&&T<=Trip.Arrive){
                assert(A->holding==Trip.Carry);
                const auto& Reed=R->Frame->materials.pieces[A->holding-1];
                assert(Reed.owner==A->id&&Reed.born==Trip.CarryBorn&&Reed.grabTick==21981);
            }
            if(Trip.Carry&&T>=Trip.Arrive){
                const auto& Reed=R->Frame->materials.pieces[90];
                if(T<22095)assert(Reed.owner==280&&Reed.grabTick==21981);
                else assert(Reed.maker==280&&Reed.placed==22095&&Reed.revision==5);
            }
            const auto& From=C.Map.Sites[Trip.From];
            const auto& To=C.Map.Sites[Trip.To];
            if(T==Trip.Depart-1)assert(From.Pin.Squared(P)<=96*96);
            if(T>=Trip.Depart&&T<Trip.Arrive)assert(From.Pin.Squared(P)>96*96&&To.Pin.Squared(P)>96*96);
            if(T==Trip.Arrive)assert(To.Pin.Squared(P)<=96*96);
            ++Samples;
        }
    }
    auto Incorrect=R->Evidence;
    Incorrect.Guests.back().Birth++;
    assert(!C.Map.Build(R->Book,&Incorrect)&&!C.Map.Ready);
    assert(C.Map.Build(R->Book)&&!C.Map.Archived&&C.Map.TripCount);
    std::printf("PASS %d native positions across eight recorded journeys, %d live journeys in %d displayed sites\n",
        Samples,C.Map.TotalTrips,C.Map.SiteCount);
    std::printf("PASS %zu hashed stops, 28 local credits, %zu retained bytes in %zu temporary stamps\n",
        std::size(Checks),ll_size()*R->Stamps.size(),R->Stamps.size());
}
