#include "../../Source/Lumenlife/DistrictPanel.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include "Canvas.h"
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumeDistrict;

// Feed synthetic observations through the production district reader.
struct FFixture
{
    LumePlaces::FBook Book{21,2,1,20,840};
    FClip Clip;
    FFixture()
    {
        Book.Start=20;Book.SeenThrough=840;Book.Ready=true;
        Clip.Sea={{4,3,2,1},21,3,2};Clip.Archived=true;Clip.Verified=true;Clip.Initial=6;
        Clip.Book=&Book;
        FArchive A;
        A.Seed=21;A.Epoch=2;A.Centres={{17,30,{200,200}},{13,40,{456,200}}};
        Book.Sites.resize(2);
        Book.Sites[0].Kind=LumePlaces::EKind::Food;
        Book.Sites[1].Kind=LumePlaces::EKind::Crossing;
        for(int I=0;I<8;I++){
            const int Id=42+I,First=60+I*100;
            auto& Track=Book.Tracks[Id];
            Track.Birth=21+I;Track.Generation=I+1;Track.First=First;
            for(int J=0;J<=64;J++)Track.Points.push_back({
                (I%2)?456.f-4*J:200.f+4*J,200.f+(J==33?11.f:0.f)});
            if(I>=6){
                Track.HoldsKnown=true;
                if(I==6)Track.Holds={{First+17,First+53,19,12,First+17}};
                else Track.Holds={{First+17,First+31,19,12,First+17},{First+33,First+52,19,12,First+33}};
            }
            A.Guests.push_back({I%2?13:17,Id,Track.Birth,First+7,9,14,First+2});
            A.Guests.push_back({I%2?17:13,Id,Track.Birth,First+49,22,15,First+43});
            Book.Sites[0].Uses.push_back({First+5,Id});
            Book.Sites[1].Uses.push_back({First+61,Id});
        }
        auto& S=Book.Sites.emplace_back();
        S.Kind=LumePlaces::EKind::Shelter;S.Pin=A.Centres[0].Pin;S.Last=491;
        S.Uses.push_back({67,42,9,14});
        auto& Late=Book.Tracks[71];
        Late.First=Late.Birth=Book.Through;Late.Points.push_back(S.Pin);
        assert(Clip.Map.Build(Book,&A)&&Clip.Map.TripCount==8);
        assert(Clip.Map.Trips[6].Carry==19&&!Clip.Map.Trips[7].Carry);
        assert(Clip.Map.Sites[0].Occupants==1&&Clip.Map.Sites[0].LastLost==492);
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
    auto Placed=Old;
    Placed.Placement=P.Tick()+1;assert(!P.Present(Placed));
    Placed.Placement=P.Trip().Arrive;assert(!P.Present(Placed));
    Placed.Placement=P.Tick();assert(P.Present(Placed));
    P.Input(EKey::PageDown);
    auto Other=FrameAt(P);
    Other.Placement=P.Tick();assert(!P.Present(Other));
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
    C.Archived=false;R.Book.Sites.clear();assert(C.Map.Build(R.Book));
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

static void Chart()
{
    namespace Keys=DistrictCheck::EKeys;
    FFixture R;
    FPanel P;
    DistrictCheck::FSurface Screen;
    Screen.Paint(P);
    assert(Screen.Says(L"Tracing")&&Screen.Has(Keys::Escape));
    assert(P.Open(R.Clip));
    const auto Present=[&](){
        assert(P.Present(FrameAt(P)));
        assert(P.SampleShore([](float X,float Y){return X+.4f*Y-402.f;}));
        Screen.Paint(P);
    };
    for(const auto Size:{std::pair{1280,720},std::pair{1920,1080},std::pair{3440,1440}}){
        Screen.W=float(Size.first);Screen.H=float(Size.second);
        for(float Scale:{1.f,1.5f,2.f}){
            P.TextScale=Scale;P.Reduced=false;Present();
            assert(Screen.Says(L"Trip 7 of 8")&&Screen.Says(L"17 → 13")&&Screen.Says(L"8 completed"));
            assert(Screen.Says(L"Guest shade #9 at 667")&&Screen.Says(L"Guest shade #22 at 709"));
            assert(Screen.Says(L"Meals")&&Screen.Says(L"Bank")&&Screen.Says(L"entries")&&Screen.Says(L"Longest"));
            assert(Screen.Says(L"Map paused at tick 840")&&Screen.Says(L"Replay 724"));
            assert(Screen.Says(L"Inside")&&Screen.Says(L"group end")&&Screen.Says(L"492"));
            assert(Screen.Says(L"Carried #19")&&Screen.Says(L"96-unit radius"));
            assert(Screen.Has(Keys::Tab)&&Screen.Has(Keys::PageDown)&&Screen.Has(Keys::Up));
            assert(!Screen.Has(Keys::Down)&&Screen.Has(Keys::SpaceBar)&&Screen.Has(Keys::V));
            assert(Screen.Has(Keys::Escape)&&!Screen.Has(Keys::Right)&&Screen.Has(Keys::Left));
            assert(!Screen.Says(L"city")&&!Screen.Says(L"service")&&!Screen.Says(L"bridge"));
            P.Input(EKey::Up);Present();
            assert(P.Tick()==709&&Screen.Has(Keys::Down)&&Screen.ButtonsSeen.size()==10);
            P.Input(EKey::Up);Present();
            assert(Screen.Says(L"Entered 700")&&!Screen.Says(L"at 709"));
            assert(Screen.Says(L"Map paused at tick 840")&&Screen.Says(L"Replay 700")&&Screen.Says(L"492"));
            const auto Full=Screen.Strokes.size();
            P.Reduced=true;Screen.Paint(P);
            assert(Screen.Strokes.size()<Full);
            for(int I=0;I<2;I++){
                P.Input(EKey::V);Screen.Paint(P);
                const auto Pos=P.Frame().Position;
                ShoreCanvas::FVector2D At;
                assert(Screen.ProjectWorldLocationToScreen({Pos.X*10.,Pos.Y*10.,Pos.Z*10.},At));
                assert(std::abs(At.X/Screen.W-(1.+P.MapFraction())*.5)<.001);
                assert(std::abs(At.Y/Screen.H-.5)<.001);
            }
            P.Input(EKey::PageDown);Present();
            assert(Screen.Says(L"Trip 8 of 8")&&Screen.Says(L"#49")&&!Screen.Says(L"Carried"));
            assert(!Screen.Has(Keys::PageDown)&&Screen.Has(Keys::PageUp));
            P.Input(EKey::PageUp);
        }
    }
    auto C=R.Clip;
    C.Map.ClippedSites=2;C.Map.TotalTrips=17;C.Map.Complete=false;
    Screen.W=1280;Screen.H=720;P.TextScale=2;
    assert(P.Open(C));Present();
    assert(Screen.Says(L"2 sites omitted")&&Screen.Says(L"9 older trips hidden"));
    assert(Screen.Says(L"17 completed")&&!Screen.Says(L"shade lost"));
    C.Map.Sites[0].LastLost=990;
    assert(P.Open(C));Present();
    assert(!Screen.Says(L"990"));
    C.Archived=false;R.Book.Sites.clear();assert(C.Map.Build(R.Book)&&P.Open(C));
    Screen.Paint(P);
    assert(Screen.Says(L"No completed journeys")&&Screen.Says(L"Tab   Open the recorded example"));
    assert(Screen.Has(Keys::Tab)&&Screen.Has(Keys::Escape)&&Screen.ButtonsSeen.size()==2);
    P.Input(EKey::Escape);Screen.Paint(P);
    assert(P.Returning()&&Screen.ButtonsSeen.empty());
    std::puts("PASS clickable HUD at 720p, 1080p and ultrawide, text 100/150/200%, both cameras and mark dates");
    std::puts("PASS occupancy, ended groups, omitted sites and trips tied to the paused map tick");
}

int main()
{
    Travel();
    Reject();
    Coastline();
    Chart();
    std::printf("PASS panel %zu bytes including chart %zu bytes\n",sizeof(FPanel),sizeof(FShore));
}
