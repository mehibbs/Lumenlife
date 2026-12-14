#pragma once
// Temporary observation of a single paused cursor. No controller, world,
// history or save structures depend on this header. Used in native tests too.
#include "LumenCore.h"
#include "LumeRenewal.h"
#include "LumeSocial.h"
#include "PlaceEvents.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <vector>

namespace LumePlaces
{
constexpr int Window=4800;
enum class EKind { Shelter, Food, Crossing };

struct FPoint
{
    float X=0, Y=0;
    float Squared(FPoint Other) const
    {
        const float DX=X-Other.X,DY=Y-Other.Y;
        return DX*DX+DY*DY;
    }
};
// One uninterrupted hold, clipped to the observed ticks. A pickup can
// precede First. A later pickup of the same material starts another span.
struct FHold
{
    int First=0,Last=0,Piece=0,Born=0,Grab=0;
};
struct FTrack
{
    int First=0,Generation=0,Birth=0;
    float Gathered=0;
    bool Walking=false,HoldsKnown=false;
    std::vector<FPoint> Points;
    std::vector<FHold> Holds;
    int Last() const {return First+int(Points.size())-1;}
    FPoint At(int Tick) const {return Points[Tick-First];}
};
struct FPiece
{
    int Number=0,Born=0,Revision=0;
    std::array<int,3> Links{};
    FPoint Centre;
    float Angle=0,Half=0;
    bool Same(const LLFrond& P) const
    {
        return !P.owner&&Born==P.born&&Revision==P.revision&&Centre.X==P.x&&Centre.Y==P.y&&
            Angle==P.angle&&Half==P.half&&std::equal(Links.begin(),Links.end(),P.links);
    }
};
struct FUse
{
    int Tick=0,Id=0,Piece=0,Maker=0,Next=-1;
    int Left=0,Out=0;
    bool Returned=false;
    int Rank() const {return Returned?(Out?2:1):0;}
};
struct FSite
{
    EKind Kind=EKind::Shelter;
    FPoint Pin;
    int Last=0,Best=0;
    std::vector<FPiece> Pieces;
    std::vector<FUse> Uses;
    float Distance2(FPoint P) const
    {
        float D=Pin.Squared(P);
        for(const FPiece& Piece:Pieces)D=std::min(D,Piece.Centre.Squared(P));
        return D;
    }
    int Clear() const {return Kind==EKind::Shelter?150:300;}
};
struct FJourney
{
    int End=0,PeakTick=0,Left=0,Out=0,EmptyFirst=0,EmptyTicks=0;
    double Distance=0;
    float Peak=0;
    bool Died=false;
    std::vector<unsigned char> Presence;
};

// The current founding era only. The first sample establishes continuity. A
// visit at the rewind boundary cannot prove a prior material state or a meal.
class FBook
{
    struct FMember
    {
        FPiece Piece;
        int Head=-1;
    };
    struct FGroup
    {
        int Count=0,Site=-1;
        bool Stable=false;
    };
    std::array<FMember,MAT_MAX> Members{};
    std::array<FGroup,MAT_MAX> Groups{};
    int Visits=0;
    bool HadMaterials=false;

    void Components(const LLMaterials& M,int Tick)
    {
        std::array<FGroup,MAT_MAX> Next{};
        std::array<bool,MAT_MAX> Seen{};
        int Queue[MAT_MAX];
        for(int I=0;I<M.count;I++){
            if(Seen[I])continue;
            const LLFrond& Lead=M.pieces[I];
            if(!Lead.links[0]&&!Lead.links[1]&&!Lead.links[2]){
                Members[I].Head=-1;
                continue;
            }
            Queue[0]=I;Seen[I]=true;
            int Count=1;
            bool Held=false,Same=Groups[I].Count>0;
            for(int J=0;J<Count;J++){
                const int Slot=Queue[J];
                const LLFrond& P=M.pieces[Slot];
                const FMember& Old=Members[Slot];
                if(P.owner)Held=true;
                if(Same&&(Old.Head!=I||!Old.Piece.Same(P)))Same=false;
                for(int Edge:P.links)if(Edge>0&&Edge<=M.count&&!Seen[Edge-1]){
                    Queue[Count++]=Edge-1;
                    Seen[Edge-1]=true;
                }
            }
            if(Count<3||Held){
                for(int J=0;J<Count;J++)Members[Queue[J]].Head=-1;
                continue;
            }
            Same=Same&&Count==Groups[I].Count;
            Next[I]={Count,Same?Groups[I].Site:-1,Same};
            if(Next[I].Site>=0)Sites[Next[I].Site].Last=Tick;
            if(!Same)for(int J=0;J<Count;J++){
                const int Slot=Queue[J];
                const LLFrond& P=M.pieces[Slot];
                Members[Slot]={{Slot+1,P.born,P.revision,{P.links[0],P.links[1],P.links[2]},
                    {P.x,P.y},P.angle,P.half},I};
            }
        }
        Groups=Next;
    }

    void Pin(EKind Kind,FPoint P,FUse Visit)
    {
        // A location stays at its first body position. Do not let a succession
        // of nearby visits slowly move it across the sea.
        int Found=-1;
        float Best=48*48;
        for(int I=0;I<int(Sites.size());I++)if(Sites[I].Kind==Kind){
            const float D=P.Squared(Sites[I].Pin);
            if(D<=Best&&(Found<0||D<Best)){Best=D;Found=I;}
        }
        if(Found<0){
            Found=int(Sites.size());
            FSite& S=Sites.emplace_back();
            S.Kind=Kind;S.Pin=P;S.Last=Through;
        }
        Sites[Found].Uses.push_back(Visit);
        ++Visits;
    }

    void Shade(const LLMaterials& M,int Tick)
    {
        Components(M,Tick);
        for(const LLExposure& V:M.visits){
            if(V.visitTick!=Tick||V.visited<1||V.visited>M.count)continue;
            const LLFrond& P=M.pieces[V.visited-1];
            if(P.maker<FirstId||P.maker==V.actor||!P.placed||P.placed>=Tick||
               P.born!=V.visitBorn||P.revision!=V.visitRevision)continue;
            const auto Visitor=Tracks.find(V.actor);
            if(Visitor==Tracks.end()||Visitor->second.Last()!=Tick)continue;
            const int Head=Members[V.visited-1].Head;
            if(Head<0||!Groups[Head].Stable)continue;
            int& Site=Groups[Head].Site;
            if(Site<0){
                Site=int(Sites.size());
                FSite& S=Sites.emplace_back();
                S.Last=Tick;S.Pin={P.x,P.y};
                for(int I=0;I<M.count;I++)if(Members[I].Head==Head)S.Pieces.push_back(Members[I].Piece);
            }
            Sites[Site].Uses.push_back({Tick,V.actor,V.visited,P.maker});
            ++Visits;
        }
    }

public:
    const unsigned Seed;
    const int Epoch,FirstId,From,Through;
    int SeenThrough,Start=-1;
    bool Ready=false;
    std::map<int,FTrack> Tracks;
    std::vector<FSite> Sites;
    std::array<std::vector<int>,3> Pages;
    std::vector<int> Levels;

    FBook(unsigned InSeed,int InEpoch,int InId,int InFrom,int InThrough)
        : Seed(InSeed),Epoch(InEpoch),FirstId(InId),From(InFrom),Through(InThrough),SeenThrough(InFrom-1) {}

    bool Observe(const LLPicture& P)
    {
        if(Ready||Through<From||Through-From>Window||From<0||P.seed!=Seed||!P.wild||P.epoch>Epoch||
           P.tick!=SeenThrough+1||P.tick>Through||FirstId<1||P.count<0||P.count>256||
           P.materials.count<0||P.materials.count>MAT_MAX)return false;
        SeenThrough=P.tick;
        if(P.epoch<Epoch)return Start<0;
        if(Start<0)Start=P.tick;
        Levels.push_back(P.level);
        for(int I=0;I<P.count;I++){
            const LLActor& A=P.actors[I];
            if(A.id<FirstId)return false;
            FTrack& Row=Tracks[A.id];
            const FPoint Here={A.x,A.y};
            if(Row.Points.empty()){
                Row.First=P.tick;Row.Generation=A.gen;Row.Birth=A.birthTick;Row.HoldsKnown=true;
            }
            else{
                if(Row.Last()+1!=P.tick||Row.Birth!=A.birthTick)return false;
                if(A.gathered>Row.Gathered)Pin(EKind::Food,Here,{P.tick,A.id});
                if(A.walking&&!Row.Walking)Pin(EKind::Crossing,Here,{P.tick,A.id});
            }
            if(Row.HoldsKnown&&A.holding){
                const LLFrond* Held=A.holding>0&&A.holding<=P.materials.count?
                    &P.materials.pieces[A.holding-1]:nullptr;
                if(!Held||Held->owner!=A.id||Held->born<0||Held->grabTick<Held->born||
                   Held->grabTick>P.tick||Held->grabTick<A.birthTick){
                    Row.Holds.clear();Row.HoldsKnown=false;
                }else{
                    const FHold* Prior=Row.Holds.empty()?nullptr:&Row.Holds.back();
                    if(Prior&&Prior->Last==P.tick-1&&Prior->Piece==A.holding&&
                       Prior->Born==Held->born&&Prior->Grab==Held->grabTick)Row.Holds.back().Last=P.tick;
                    else Row.Holds.push_back({P.tick,P.tick,A.holding,Held->born,Held->grabTick});
                }
            }
            Row.Walking=A.walking!=0;Row.Gathered=A.gathered;
            Row.Points.push_back(Here);
        }
        // An unreciprocated owner or a second reed claiming the same hand
        // leaves this life without a verified inventory, even if it looked free.
        for(int I=0;I<P.materials.count;++I){
            const int Owner=P.materials.pieces[I].owner;
            if(!Owner)continue;
            const auto It=Tracks.find(Owner);
            if(It==Tracks.end()||It->second.Last()!=P.tick)continue;
            auto& Track=It->second;
            if(Track.Holds.empty()||Track.Holds.back().Last!=P.tick||Track.Holds.back().Piece!=I+1){
                Track.Holds.clear();Track.HoldsKnown=false;
            }
        }
        if(P.materials.count)Shade(P.materials,P.tick);
        else if(HadMaterials)Groups={};
        HadMaterials=P.materials.count!=0;
        // A corrupt or unexpectedly dense sample must never look complete.
        return Visits<=65536;
    }

    bool Finish()
    {
        if(Ready||SeenThrough!=Through||Start<0||Visits>65536)return false;
        for(int I=0;I<int(Sites.size());I++){
            FSite& S=Sites[I];
            std::map<int,int> Following;
            for(int J=int(S.Uses.size())-1;J>=0;J--){
                FUse& U=S.Uses[J];
                const auto It=Following.find(U.Id);
                if(It!=Following.end()){
                    U.Next=It->second;
                    const int Stop=S.Uses[U.Next].Tick;
                    const FTrack& Path=Tracks.find(U.Id)->second;
                    if(Stop-U.Tick>96)for(int T=U.Tick+1;T<Stop;T++){
                        const float D=S.Distance2(Path.At(T));
                        if(!U.Left&&D>72*72)U.Left=T;
                        if(D>S.Clear()*S.Clear()){U.Out=T;break;}
                    }
                    U.Returned=U.Left>0;
                }
                Following[U.Id]=J;
                const FUse& Best=S.Uses[S.Best];
                if(U.Rank()>Best.Rank()||(U.Rank()==Best.Rank()&&U.Tick>Best.Tick))S.Best=J;
            }
            Pages[int(S.Kind)].push_back(I);
        }
        for(auto& Indices:Pages)std::stable_sort(Indices.begin(),Indices.end(),[this](int A,int B){
            const FSite& X=Sites[A];const FSite& Y=Sites[B];
            const FUse& U=X.Uses[X.Best];const FUse& V=Y.Uses[Y.Best];
            return U.Rank()!=V.Rank()?U.Rank()>V.Rank():U.Tick>V.Tick;
        });
        Ready=true;
        return true;
    }

    FJourney Journey(const FSite& Site,const FUse& U) const
    {
        const FTrack& Path=Tracks.find(U.Id)->second;
        FJourney J;
        J.End=U.Next>=0?Site.Uses[U.Next].Tick:std::min(Site.Last,Path.Last());
        J.Died=U.Next<0&&Path.Last()<Site.Last;
        // The gap strip covers the whole remaining observation of the place,
        // even if this visitor died or came back before the end.
        J.Presence.resize(Site.Last-U.Tick+1);
        for(const auto& Pair:Tracks){
            const FTrack& Row=Pair.second;
            const int Last=std::min(Row.Last(),Site.Last);
            for(int T=std::max(Row.First,U.Tick);T<=Last;T++){
                auto& Present=J.Presence[T-U.Tick];
                if(!Present&&Site.Distance2(Row.At(T))<=72*72)Present=1;
            }
        }
        int Gap=0;
        for(int T=U.Tick;T<=Site.Last;T++){
            Gap=J.Presence[T-U.Tick]?0:Gap+1;
            if(Gap>J.EmptyTicks){J.EmptyTicks=Gap;J.EmptyFirst=T-Gap+1;}
            if(T>J.End)continue;
            const FPoint P=Path.At(T);
            if(T>U.Tick)J.Distance+=std::sqrt(double(P.Squared(Path.At(T-1))));
            const float D=Site.Distance2(P);
            if(!J.Left&&D>72*72)J.Left=T;
            if(!J.Out&&D>Site.Clear()*Site.Clear())J.Out=T;
            if(!J.PeakTick||D>J.Peak){J.Peak=D;J.PeakTick=T;}
        }
        J.Peak=std::sqrt(J.Peak);
        return J;
    }
};

// Map coordinates in a 600 by 388 design surface. Keep the scale identical
// along both axes. All metrics are calculated before sampling for display.
struct FPlot
{
    float Scale=1;
    FPoint Centre;
    std::vector<int> Ticks;
    FPoint Project(FPoint P) const {return {300+(P.X-Centre.X)*Scale,194+(P.Y-Centre.Y)*Scale};}
    FPoint World(float X,float Y) const {return {Centre.X+(X-300)/Scale,Centre.Y+(Y-194)/Scale};}
    void Build(const FSite& Site,const FTrack& Path,const FUse& U,const FJourney& J)
    {
        FPoint Low=Site.Pin,High=Low;
        const auto Include=[&](FPoint P,float Extra){
            Low.X=std::min(Low.X,P.X-Extra);Low.Y=std::min(Low.Y,P.Y-Extra);
            High.X=std::max(High.X,P.X+Extra);High.Y=std::max(High.Y,P.Y+Extra);
        };
        Include(Site.Pin,72);
        for(const FPiece& Piece:Site.Pieces)Include(Piece.Centre,72);
        Ticks.clear();
        const int Stride=1+(J.End-U.Tick)/512;
        for(int T=U.Tick;T<=J.End;T++){
            Include(Path.At(T),0);
            if((T-U.Tick)%Stride==0||T==J.Left||T==J.Out||T==J.PeakTick||T==J.End)Ticks.push_back(T);
        }
        Centre={(Low.X+High.X)*.5f,(Low.Y+High.Y)*.5f};
        Scale=std::min(554.f/(High.X-Low.X),342.f/(High.Y-Low.Y));
    }
};

struct FSelection
{
    static constexpr int Rows=6;
    int Tab=0,Index=0,Visit=0;
    FJourney Trip;
    FPlot Plot;

    int Offset() const {return Index/Rows*Rows;}
    const FSite* Current(const FBook& B) const
    {
        if(!B.Ready||B.Pages[Tab].empty())return nullptr;
        return &B.Sites[B.Pages[Tab][Index]];
    }
    void Select(const FBook& B,int Category,int Row,int Entry=-1)
    {
        if(!B.Ready||Category<0||Category>=3)return;
        const int Count=int(B.Pages[Category].size());
        Tab=Category;Index=Count?std::clamp(Row,0,Count-1):0;
        const FSite* Site=Current(B);
        if(!Site){Visit=0;Trip={};Plot={};return;}
        Visit=Entry<0?Site->Best:std::min(Entry,int(Site->Uses.size())-1);
        Trip=B.Journey(*Site,Site->Uses[Visit]);
        const FUse& U=Site->Uses[Visit];
        Plot.Build(*Site,B.Tracks.find(U.Id)->second,U,Trip);
    }
    void Open(const FBook& B)
    {
        int Category=0;
        while(Category<2&&B.Pages[Category].empty())++Category;
        Select(B,B.Pages[Category].empty()?0:Category,0);
    }
    void NextVisit(const FBook& B,int Direction)
    {
        const FSite* Site=Current(B);
        if(!Site)return;
        const int Count=int(Site->Uses.size());
        Select(B,Tab,Index,(Visit+Direction+Count)%Count);
    }
};

// Bounded readback on the game thread. The retained source and visible cursor
// are borrowed only during construction. Verify the rule and all its hashes
// before publishing any guest, placement or death.
struct FReader
{
    FBook Book;
    FEvents Events;
    // One flag word per placement, in Events.Moves order. Missing is unknown.
    std::vector<unsigned> MoveCauses;
    bool CauseGap=false;
    const bool Social;
    const unsigned Rules,WorldHash,TideHash,MemoryHash;
    bool Failed=false;

    FReader(const void* Stamp,const void* Cursor,unsigned Seed,int Era,int FirstId,int Oldest)
        : Book(Seed,Era,FirstId,Oldest,ll_tick(Cursor)),Social(ll_is_social(Cursor)!=0),
          Rules(ll_rules(Cursor)),WorldHash(ll_hash(Cursor)),TideHash(ll_tide_hash(Cursor)),MemoryHash(ll_social_hash(Cursor)),
          Copy(ll_size()),Picture(std::make_unique<LLPicture>())
    {
        const int Begin=ll_tick(Stamp);
        Failed=Begin>Oldest||Oldest-Begin>=160||Oldest>Book.Through||Book.Through-Oldest>Window||
            (ll_is_social(Stamp)!=0)!=Social||ll_rules(Stamp)!=Rules||!ll_shore_hashes(Cursor,&Expected);
        if(!Failed){
            std::memcpy(Copy.data(),Stamp,Copy.size());
            Renewal=std::make_unique<LLRenewalTick>();
        }
    }
    bool MatchesCursor(const void* State,size_t Bytes) const
    {
        return !Failed&&Book.Ready&&State&&Bytes==Copy.size()&&!std::memcmp(State,Copy.data(),Bytes);
    }
    void Step(int Limit)
    {
        if(Failed||Book.Ready)return;
        void* State=Copy.data();
        while(Limit-->0){
            const bool Advanced=ll_tick(State)<Book.SeenThrough+1;
            if(Advanced&&!ll_renewal_step(State,Renewal.get())){Failed=true;return;}
            if(ll_tick(State)<Book.From)continue;
            ll_view(State,Picture.get());
            if(!Book.Observe(*Picture)){Failed=true;return;}
            if(Picture->epoch==Book.Epoch){
                const size_t Begin=Events.Moves.size();
                Events.Observe(*Picture,Book.FirstId);
                // A stamp exactly at the boundary has a completed picture
                // but no observation of the step that led to it.
                if(Advanced&&!Matches(*Renewal))CauseGap=true;
                else if(Advanced&&Events.Complete&&Begin<Events.Moves.size()){
                    MoveCauses.resize(Events.Moves.size());
                    for(size_t I=Begin;I<Events.Moves.size();++I)
                        MoveCauses[I]=Causes(*Renewal,Events.Moves[I]);
                }
            }
            if(Book.SeenThrough==Book.Through){
                Renewal.reset();
                LLShoreHashes Actual{};
                Failed=Rules!=ll_rules(State)||WorldHash!=ll_hash(State)||TideHash!=ll_tide_hash(State)||
                    MemoryHash!=ll_social_hash(State)||!ll_shore_hashes(State,&Actual)||
                    Expected.rules!=Actual.rules||Expected.body!=Actual.body||Expected.lights!=Actual.lights||
                    !Book.Finish();
                return;
            }
        }
    }
private:
    LLShoreHashes Expected{};
    std::vector<unsigned char> Copy;
    std::unique_ptr<LLPicture> Picture;
    std::unique_ptr<LLRenewalTick> Renewal;

    bool Matches(const LLRenewalTick& T) const
    {
        const auto& S=T.scope;
        return S.complete==1&&S.version==LL_RENEWAL_ABI&&S.rules==Rules&&S.seed==Book.Seed&&
            S.tick==Book.SeenThrough&&S.epoch==Book.Epoch&&T.releases>=0&&T.releases<=MAT_MAX&&
            T.links>=0&&T.links<=MAT_MAX*MAT_LINKS&&T.joins>=0&&T.joins<=T.links&&
            T.breaks==T.links-T.joins&&T.shades>=0&&T.shades<=MAT_VISITORS;
    }
    unsigned Causes(const LLRenewalTick& T,const FPlacement& M) const
    {
        constexpr unsigned Reasons=LL_RELEASE_MOTOR|LL_RELEASE_STRAIN|LL_RELEASE_STARVED|
            LL_RELEASE_AGE|LL_RELEASE_CONTROLS;
        unsigned Flags=0;
        for(int I=0;I<T.releases;++I){
            const auto& R=T.release[I];
            if(R.reed.slot!=M.Piece)continue;
            if(Flags||R.reed.born!=M.Born||R.mover!=M.Id||R.birth< -24*LL_SHORE_HZ||R.birth>R.heldSince||
               M.Revision<=0||R.newRevision!=M.Revision||R.oldRevision!=M.Revision-1||
               R.end.x!=M.X||R.end.y!=M.Y||R.heldSince<M.Born||R.heldSince>M.Tick||
               !(R.flags&Reasons)||(R.flags&~(Reasons|LL_RELEASE_REJOIN))||
               R.firstLink<0||R.joins<0||R.joins>MAT_LINKS||R.firstLink>T.joins-R.joins)return 0;
            const auto Life=Book.Tracks.find(M.Id);
            if(Life!=Book.Tracks.end()&&Life->second.Birth!=R.birth)return 0;
            bool Rejoined=false,Partner=false;
            for(int J=R.firstLink;J<R.firstLink+R.joins;++J){
                const auto& L=T.link[J];
                if(L.kind!=LL_RENEWAL_JOIN||L.mover!=M.Id||L.birth!=R.birth||
                   L.reed.slot!=M.Piece||L.reed.born!=M.Born||L.revision!=M.Revision||
                   L.peer.slot<1||L.peer.slot>Picture->materials.count||L.peer.slot==M.Piece)return 0;
                const auto& Peer=Picture->materials.pieces[L.peer.slot-1];
                if(Peer.born!=L.peer.born||Peer.revision!=L.peerRevision)return 0;
                if(L.repair){
                    Rejoined=true;
                    if(L.peer.slot==M.Partner)Partner=true;
                }
            }
            if((M.Partner&&!Partner)||Rejoined!=bool(R.flags&LL_RELEASE_REJOIN))return 0;
            Flags=R.flags;
        }
        return Flags;
    }
};
}
