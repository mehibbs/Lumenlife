// Real card labels, commands and layout. Stand in for the engine's key and
// transform types, and check the same hit rectangles at each reading size.
using FTransform = std::array<double,7>;
class SWidget {};
enum class EKeys { AnyKey, J, W, K, Z, Q, Left, Right, P, SpaceBar, R, PageUp, PageDown, T, I, F10,
    B, G, F12, Five, Six, Y, F5, A, V, U, M, F, F7, Escape, End, BackSpace, F8 };
using FKey = EKeys;
template<class T> TSharedPtr<T> MakeShared() { return std::make_shared<T>(); }
template<class T> using TWeakPtr = std::weak_ptr<T>;
template<int> struct TInlineAllocator {};
template<class T,class> using TActions = TArray<T>;
#define TArray TActions
#include "JustNowSession.h"
#undef TArray
#define UE_ARRAY_COUNT(A) std::size(A)
#include "ObservationSession.cpp"
#include "Captions.inl"
#include "ReadPlaces.inl"

struct FCardCanvas
{
    const FObservationSession* Investigation;
    const FJustNowSession* JustNow;
    float Size;
    float StudyTextScale() const { return Size; }

    void Draw(const FLumeClock& Sim,float W,float H) const
    {
        const auto* A = this;
        const auto& F = Sim.Frame;
        const float K = std::min(W/1440.f,H/810.f);
        constexpr int White=0, Mint=1, Gray=2, Gold=3, Navy=4, Petrol=5, Panel=6;
        struct FRect { float X,Y,End,Bottom; FKey Key; };
        std::vector<FRect> Hits;
        const auto Target = [&](float X,float Y,float Width,float Height,FKey Key){
            if (Key == EKeys::AnyKey) return false;
            const FRect Hit{X,Y,X+Width*K,Y+Height*K,Key};
            assert(X >= 0 && Y >= 0 && Hit.End <= W && Hit.Bottom <= H && Height*K >= 30);
            for (const auto& Other : Hits)
            {
                assert(Other.Key != Key);
                assert(X >= Other.End || Y >= Other.Bottom || Hit.End <= Other.X || Hit.Bottom <= Other.Y);
            }
            Hits.push_back(Hit);
            return false;
        };
        const auto Box = [&](float X,float Y,float Width,float Height,int){
            assert(X >= 0 && Y >= 0 && X+Width*K <= W+.01f && Y+Height*K <= H+.01f);
        };
        const auto Fit = [&](const FString& Text,float X,float Y,float Px,float Width,int Ink,float Align=0.f){
            assert(!Text.empty());
            Box(X-Align*Width*K,Y,Width,Px,Ink);
        };
        const auto Button = [&](const FString&,float X,float Y,float Width,FKey Key){
            Target(X,Y,Width,38,Key);
        };
#include "ObservationPanel.inl"
        assert(Hits.size()==size_t(Choices.Num()+1));
    }
};

static void CheckCards(const FLumeClock& Clock,const FJustNow& Clip,const LumeObservation::FRoute& Route)
{
    using namespace LumeObservation;
    FObservationSession Session;
    Session.Route = Route;
    Session.Book = MakeShared<FObservationBook>();
    FJustNowSession Recent;
    Recent.Clip = Clip;
    Session.Book->Keep(Route.Record,Clip.Position,Recent.View);
    if (Route.Record.Subject.Piece)
    {
        assert(Session.Caption().find("Ivy")!=std::string::npos && Session.Caption().find("Finn")!=std::string::npos);
        assert(Session.Source().find("12585")!=std::string::npos);
    }
    else
    {
        assert(Session.Caption().find("was born to")!=std::string::npos);
        assert(Session.Source().find("9465")!=std::string::npos);
    }
    for (auto Mode : {EPanel::Card,EPanel::Evidence,EPanel::Tools,EPanel::Source,EPanel::Replay,EPanel::Timeline,EPanel::Kept})
    {
        Session.Route.Page.Panel = Mode;
        const auto Items = Session.Actions(Clock,Clip);
        const auto Has = [&](FKey Key)
        {
            for (const auto& Item : Items)
                if (Item.Key == Key) return true;
            return false;
        };
        assert(Has(EKeys::K) == (Mode != EPanel::Kept));
        assert(Has(EKeys::Z) == (Mode == EPanel::Card || Mode == EPanel::Evidence
            || Mode == EPanel::Replay || Mode == EPanel::Timeline));
        assert(Has(EKeys::P) == (Mode == EPanel::Card));
        for (float Size : {1.f,1.5f,2.f})
        {
            const FCardCanvas Canvas{&Session,&Recent,Size};
            Canvas.Draw(Clock,1280,720);
            Canvas.Draw(Clock,1920,1080);
            Canvas.Draw(Clock,3440,1440);
        }
    }
    std::puts("PASS caption source and 63 layouts, unique keys, disjoint hits and viewport bounds");
}
