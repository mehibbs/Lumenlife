#include <cassert>
#include <cstdio>
#include "../../Source/Lumenlife/JourneyArchive.h"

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
    std::printf("PASS %zu hashed stops, 28 local credits, %zu retained bytes in %zu temporary stamps\n",
        std::size(Checks),ll_size()*R->Stamps.size(),R->Stamps.size());
}
