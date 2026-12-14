// Headless checks of traveller observations and the disposable district camera.
#include "Standalone.h"
#include "../../Source/Lumenlife/PlaceRoutes.h"

namespace
{
    void Holds()
    {
        using namespace LumePlaces;
        assert(!FTrack{}.HoldsKnown);
        auto P=MakeUnique<LLPicture>();
        P->seed=709;P->epoch=1;P->wild=1;P->count=2;P->materials.count=1;
        P->actors[0].id=1;P->actors[1].id=2;
        auto& Reed=P->materials.pieces[0];
        Reed.born=2;Reed.grabTick=7;
        FBook B(709,1,1,10,16);
        for(int T=10;T<=16;++T){
            P->tick=T;
            Reed.owner=T==12?0:1;
            P->actors[0].holding=Reed.owner?1:0;
            if(T==13||T==14)Reed.grabTick=T;
            if(T==15)Reed.born=Reed.grabTick=T;
            assert(B.Observe(*P));
        }
        assert(B.Finish());
        const auto& A=B.Tracks.at(1);
        assert(A.HoldsKnown&&A.Holds.size()==4);
        assert(A.Holds[0].First==10&&A.Holds[0].Last==11&&A.Holds[0].Grab==7&&A.Holds[0].Piece==1);
        assert(A.Holds[1].First==13&&A.Holds[1].Last==13&&A.Holds[1].Grab==13);
        assert(A.Holds[2].First==14&&A.Holds[2].Last==14&&A.Holds[2].Born==2);
        assert(A.Holds[3].First==15&&A.Holds[3].Last==16&&A.Holds[3].Born==15);
        assert(B.Tracks.at(2).HoldsKnown&&B.Tracks.at(2).Holds.empty());
        FBook Bad(709,1,1,16,16);
        Reed.owner=2;
        assert(Bad.Observe(*P)&&Bad.Finish()&&!Bad.Tracks.at(1).HoldsKnown);
        std::puts("PASS clipped pickups, release, immediate regrip, slot reuse, free and inconsistent hands");
    }
}

int main()
{
    Holds();
}
