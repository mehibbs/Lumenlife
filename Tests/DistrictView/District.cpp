#include "../../Source/Lumenlife/DistrictPanel.h"
#include <cassert>
#include <cstdio>
#include <limits>
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumeDistrict;

// Supply a track reader only for this standalone synthetic fixture.
bool FMap::Sample(const LumePlaces::FBook& Book,int Index,int Tick,FPoint& Out) const
{
    const auto& T=Trips.at(Index);
    const auto It=Book.Tracks.find(T.Id);
    if(It==Book.Tracks.end()||It->second.Birth!=T.Birth||
        Tick<It->second.First||Tick>It->second.Last())return false;
    Out=It->second.At(Tick);return true;
}

struct FFixture
{
    LumePlaces::FBook Book{21,2,1,20,840};
    FClip Clip;
    FFixture()
    {
        Book.Start=20;Book.SeenThrough=840;Book.Ready=true;
        Clip.Sea={{4,3,2,1},21,3,2};Clip.Archived=true;Clip.Verified=true;Clip.Initial=6;
        Clip.Book=&Book;
        auto& M=Clip.Map;
        M.Seed=21;M.Epoch=2;M.First=20;M.Through=840;M.Ready=M.Complete=M.Archived=true;
        M.SiteCount=2;M.TripCount=M.TotalTrips=8;
        M.Sites[0].Site=17;M.Sites[0].Pin={200,200};M.Sites[0].Enrol=30;
        M.Sites[1].Site=13;M.Sites[1].Pin={456,200};M.Sites[1].Enrol=40;
        M.Sites[0].Shade=5;M.Sites[1].Food=4;M.Sites[1].Crossings=2;
        M.Sites[0].EmptyFirst=380;M.Sites[0].EmptyTicks=41;
        for(int I=0;I<8;I++){
            auto& T=M.Trips[I];
            T.Id=42+I;T.Birth=21+I;T.Generation=I+1;
            T.From=I%2;T.To=1-T.From;T.First=60+I*100;T.Last=T.First+64;
            T.Depart=T.First+25;T.Arrive=T.First+40;
            T.FromUse=T.First+7;T.FromPiece=9;T.ToUse=T.First+49;T.ToPiece=22;
            auto& Track=Book.Tracks[T.Id];
            Track.Birth=T.Birth;Track.Generation=T.Generation;Track.First=T.First;
            for(int J=0;J<=64;J++)Track.Points.push_back({
                (I%2)?456.f-4*J:200.f+4*J,200.f+(J==33?11.f:0.f)});
        }
    }
};
static FFrame FrameAt(const FPanel& P)
{
    FFrame F;
    F.Sea=P.Location().Sea;F.Tick=P.Tick();F.Verified=true;
    if(P.HasTrip()){
        FPoint XY;
        assert(P.PointAt(F.Tick,XY));
        F.HasActor=true;F.ActorId=P.Id();F.Position={XY.X,XY.Y,7};F.Radius=9;F.Heading=-.6f;
    }
    return F;
}

static void Travel()
{
    FFixture R;
    FPanel P;
    assert(P.Enabled(EKey::Escape)&&!P.Active());
    P.Input(EKey::Escape);assert(P.Returning());
    assert(P.Open(R.Clip)&&P.Active()&&P.HasTrip()&&P.Index()==6&&P.Overhead()&&!P.Running());
    assert(P.Id()==48&&P.AtEnd()&&P.Present(FrameAt(P))&&P.Enabled(EKey::Tab));
    const auto Old=FrameAt(P);
    P.Input(EKey::PageDown);
    assert(P.Index()==7&&P.Id()==49&&P.AtEnd()&&!P.Enabled(EKey::PageDown)&&!P.HasFrame());
    assert(!P.Present(Old));
    P.Input(EKey::PageUp);assert(P.Present(Old));
    auto T=P.Trip();
    for(int Tick:{T.ToUse,T.Arrive,T.Depart,T.FromUse,T.First}){
        P.Input(EKey::Up);
        assert(!P.HasFrame()&&P.Tick()==Tick&&P.Present(FrameAt(P)));
    }
    assert(!P.Enabled(EKey::Up)&&!P.Enabled(EKey::Left));
    for(int Tick:{T.FromUse,T.Depart,T.Arrive,T.ToUse,T.Last}){
        P.Input(EKey::Down);assert(P.Tick()==Tick);
    }
    P.Input(EKey::Space);assert(P.Running()&&P.Tick()==T.First);
    P.Advance(.125f);assert(P.Tick()==T.First+2);
    P.Input(EKey::Left);assert(!P.Running()&&P.Tick()==T.First+1);
    P.Input(EKey::Right);assert(P.Tick()==T.First+2);
    FPoint XY;
    assert(!P.PointAt(T.First+33,XY));
    P.Input(EKey::Space);P.Advance(31.f/16.f);
    assert(P.PointAt(T.First+33,XY)&&XY.Y==211);
    P.Input(EKey::Space);P.Advance(1);assert(P.Tick()==T.First+33);
    P.Input(EKey::Space);P.Advance(100);assert(P.AtEnd()&&!P.Running()&&P.Index()==6);
    P.Input(EKey::V);assert(!P.Overhead());
    P.Input(EKey::End);assert(P.Returning()&&!P.HasFrame()&&!P.Camera(1.8).Valid());
    auto& C=R.Clip;
    C.Archived=C.Map.Archived=false;C.Map.TripCount=C.Map.TotalTrips=C.Map.SiteCount=0;
    assert(P.Open(C)&&P.Active()&&!P.HasTrip()&&P.Index()==-1&&P.Tick()==840);
    assert(P.Enabled(EKey::Tab)&&!P.Enabled(EKey::Space)&&P.Present(FrameAt(P)));
    std::puts("PASS loading, eight trips, both jump directions, 16 Hz replay, sampled bend, empty live map and return");
}

static void Reject()
{
    FFixture R;
    FPanel P;
    const auto Bad=[&](auto Change){
        auto C=R.Clip;Change(C);assert(!P.Open(C)&&!P.Active()&&!P.HasFrame());
    };
    Bad([](auto& C){++C.Sea.Era;});
    Bad([](auto& C){C.Map.Archived=false;});
    Bad([](auto& C){C.Map.TripCount=33;});
    Bad([](auto& C){C.Map.Trips[6].To=9;});
    Bad([](auto& C){C.Book=nullptr;});
    Bad([](auto& C){C.Map.Trips[6].Birth++;});
    Bad([](auto& C){C.Map.Ready=false;});
    assert(P.Open(R.Clip));
    const auto Good=FrameAt(P);
    const auto Other=[&](auto Change){
        auto F=Good;Change(F);assert(P.Present(Good)&&!P.Present(F)&&!P.HasFrame());
    };
    Other([](auto& F){++F.Tick;});
    Other([](auto& F){++F.Sea.Rules;});
    Other([](auto& F){++F.Sea.Run[2];});
    Other([](auto& F){++F.ActorId;});
    Other([](auto& F){F.Position.X+=3;});
    R.Book.Tracks.at(48).Points[22].Y=std::numeric_limits<float>::quiet_NaN();
    assert(!P.Open(R.Clip));
    std::puts("PASS mismatched era, source, identity, coordinates, missing observation and stale frame withheld");
}

static void Coastline()
{
    FFixture R;
    FPanel P;
    assert(P.Open(R.Clip)&&P.Present(FrameAt(P)));
    const auto Height=[](float X,float Y){return X+.2f*Y-357.f;};
    assert(P.SampleShore(Height));
    int Banks=0,Segments=0;
    P.Coast().Banks([&](float X,float Y,float W,float H){
        assert(W>0&&H>0&&std::abs(Height(X,Y+H*.5f))<.001f);Banks++;
    });
    P.Coast().Contour(0,[&](FPoint A,FPoint B){
        assert(std::abs(Height(A.X,A.Y))<.001f&&std::abs(Height(B.X,B.Y))<.001f);Segments++;
    });
    assert(Banks==FShore::Rows&&Segments>=Banks);
    P.Input(EKey::Left);assert(!P.Coast().Ready&&P.Present(FrameAt(P)));
    assert(!P.SampleShore([](float,float){return std::numeric_limits<float>::infinity();}));
    assert(!P.Coast().Ready);
    std::puts("PASS projected waterline, bank strips, missing topography and tick invalidation");
}

int main()
{
    Travel();
    Reject();
    Coastline();
    std::printf("PASS panel %zu bytes including chart %zu bytes\n",sizeof(FPanel),sizeof(FShore));
}
