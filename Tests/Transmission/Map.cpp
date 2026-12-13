// Verify the shipping data and projection without creating an engine world.
#include "../../Source/Lumenlife/LightHistory.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main(){
    using namespace LumeLightHistory;
    static_assert(Sea==71001&&Receiver==5);
    for(const FSample& sample:Samples){
        const FMap map(sample);
        const auto within=[&](FPoint p){
            FPoint q=map.Project(p);
            assert(q.X>=88 && q.X<=538 && q.Y>=67 && q.Y<=235);
            return q;
        };
        FPoint sender=within(sample.Source),receiver=within({0,0});
        assert(std::abs(sender.X-receiver.X)>60);
        assert(490+50*map.Scale<615);
        assert(sample.Emission>0&&sample.Band>sample.MaskedBand&&sample.MaskedBand>=0);
        assert(std::abs(sample.Turn)<.25f&&std::abs(sample.MaskedTurn)<.25f);
        for(int j=0;j<96;j++){
            const FPoint a=within(sample.Recorded[j]),b=within(sample.Replay[j]);
            if(j==95)assert(std::hypot(a.X-b.X,a.Y-b.Y)>6.f);
        }
        std::printf("PASS light history tick %d, sender %d, turn %+.4f, masked %+.4f\n",
            sample.Tick,sample.Sender,sample.Turn,sample.MaskedTurn);
    }
}
