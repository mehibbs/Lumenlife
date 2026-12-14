#include <cstdio>
#include <cassert>
#include "../../Source/Lumenlife/RenewalArchive.h"

int main()
{
    using namespace LumeRenewal;
    ShelterArchive::FArchive A;
    assert(!A.Begin(-1,{1,2,3,4}));
    for(int I=0;I<3;I++){
        FPanel Panel;
        assert(A.Begin(I,{1,2,3,4}));
        while(!Panel.Active()){
            if(!A.Verify(Panel)){
                std::printf("Site %d mark %d at tick %d rejected\n",I,A.Next,ll_tick(A.Scan.data()));
                return 2;
            }
        }
        for(int J=0;J<A.Clip.Count;J++){
            const auto& E=A.Clip.Events[J];
            const auto& Key=A.Source().Marks[J];
            auto Data=A.Starts[J];
            assert(ll_tick(Data.data())==E.First);
            ll_step(Data.data(),E.Tick-E.First);
            assert(ll_valid(Data.data())&&ll_hash(Data.data())==Key.World&&ll_tide_hash(Data.data())==Key.Tide);
            assert(ll_social_hash(Data.data())==Key.Memory);
            if(E.Tick==12585)assert(E.AtDeath()&&E.Causes==(LL_RELEASE_REJOIN|LL_RELEASE_AGE));
            if(E.Tick==12687)assert(E.Kind==EKind::Rejoin&&E.Causes==(LL_RELEASE_REJOIN|LL_RELEASE_MOTOR));
            if(E.Tick==13216)assert(E.Saving>.0699f&&E.Saving<.0700f);
            if(E.Tick==13894)assert(E.Saving>.0589f&&E.Saving<.0590f);
            if(E.Tick==21712)assert(E.Interval==EInterval::Empty&&E.Tick-A.Clip.Events[J-1].Tick==2068);
            std::printf("PASS %u/%u %d #%d reed %d flags %u saved %.6f\n",A.Clip.Sea.Seed,
                A.Clip.Sea.Rules,E.Tick,E.Actor.Id,E.Piece,E.Causes,E.Saving);
        }
    }
    return 0;
}
