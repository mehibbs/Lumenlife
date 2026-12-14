#include "Standalone.h"
#include "LumeClock.cpp"
#include "LifeLedger.cpp"
#include "LessonMemory.cpp"
#include "SiteMemory.cpp"
#include "Clock.h"
#ifdef NDEBUG
#error Assertions required
#endif

// The same test friend used in the historical clock review.
struct FDistrictSession
{
    static void Check(const FLumeClock& Clock,const void* Data,const LLHistory* Notes,int Present)
    {
        assert(Clock.Ledger.Complete()&&Clock.Present()==Present);
        assert(Clock.Cursor()==Notes->tick&&Clock.InPast()==(Notes->tick<Present));
        assert(Clock.Source().size()==ll_size());
        assert(!std::memcmp(Clock.Source().GetData(),Data,ll_size()));
        assert(!std::memcmp(&Clock.Record(),Notes,sizeof(*Notes)));
        if(Clock.InPast())
        {
            int Base=-1;
            for(const auto& Stamp:Clock.Rewind)
                if(Stamp.Tick<=Notes->tick)Base=Stamp.Tick;
            assert(Base>=0&&Notes->tick-Base==159);
        }
    }
};

static std::unique_ptr<FLumeClock> Live;

static void OpenClock(unsigned Seed,unsigned Rule)
{
    assert(!Live);
    Live=std::make_unique<FLumeClock>();
    assert(Live->ResetRules(Seed,Rule));
}

static void SeekClock(int Tick)
{
    Live->Seek(Tick);
}

static void VerifyClock(const void* Data,const LLHistory* Notes,int Present)
{
    FDistrictSession::Check(*Live,Data,Notes,Present);
}

static void CloseClock()
{
    Live.reset();
}

extern "C" __declspec(dllexport) const ReturnClock* CLOCK_ENTRY()
{
    static const ReturnClock Api{OpenClock,SeekClock,VerifyClock,CloseClock};
    return &Api;
}
