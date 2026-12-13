#include "../../Source/Lumenlife/PlaceRoutes.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumePlaces;
using Bytes=std::vector<unsigned char>;

static const FUse& Find(const FBook& B,EKind Kind,int Id,int Tick,const FSite*& Site)
{
    for(const int Index:B.Pages[int(Kind)]){
        const FSite& S=B.Sites[Index];
        for(const FUse& U:S.Uses)if(U.Id==Id&&U.Tick==Tick){Site=&S;return U;}
    }
    std::abort();
}

static void Check(const FBook& B,int Id,int Tick,int Piece,int Left,int Out,int Back,double Distance)
{
    const FSite* S=nullptr;
    const FUse& U=Find(B,EKind::Shelter,Id,Tick,S);
    FJourney J=B.Journey(*S,U);
    assert(J.End==Back&&U.Returned&&U.Piece==Piece&&J.Left==Left&&J.Out==Out);
    assert(U.Left==Left&&U.Out==Out&&std::abs(J.Distance-Distance)<.001);
    std::printf("  #%d at #%d, %d -> %d, left %d, clear %d, %.3f units\n",Id,Piece,Tick,Back,Left,Out,J.Distance);
}

static void Read(unsigned Seed,bool Social,int Tick,int Present=0,int FirstId=1)
{
    Bytes Stamp(ll_size());
    if(Social)ll_init_social(Stamp.data(),Seed);else ll_init_wild(Stamp.data(),Seed);
    const int Oldest=std::max(0,std::max(Tick,Present)-Window);
    ll_step(Stamp.data(),Oldest-Oldest%160);
    Bytes Visible=Stamp;
    ll_step(Visible.data(),Tick-ll_tick(Visible.data()));
    Bytes Live=Visible;
    if(Present>Tick)ll_step(Live.data(),Present-Tick);
    const Bytes Before=Live,AtTick=Visible,Original=Stamp;
    auto Picture=std::make_unique<LLPicture>();
    ll_view(Visible.data(),Picture.get());
    auto Begin=std::chrono::steady_clock::now();
    FReader R(Stamp.data(),Visible.data(),Seed,Picture->epoch,FirstId,Oldest);
    const FBook& B=R.Book;
    int Chunks=0;
    while(!R.Failed&&!B.Ready){
        R.Step(13);
        ++Chunks;
        assert(Chunks<=400&&B.SeenThrough<=Tick);
    }
    const double Millis=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Begin).count();
    assert(!R.Failed&&B.Ready&&B.SeenThrough==Tick);
    assert(Stamp==Original&&Live==Before&&Visible==AtTick);
    size_t Samples=0,Allocation=0;
    for(const auto& It:B.Tracks){
        assert(It.second.First>=B.Start&&It.second.Last()<=Tick);
        Samples+=It.second.Points.size();
        Allocation+=It.second.Points.capacity()*sizeof(FPoint);
    }
    assert(Samples<=size_t(Window+1)*256);
    std::printf("Sea %u social %d [%d,%d] sites %zu/%zu/%zu positions %zu buffers %zu B took %.1f ms\n",
        Seed,Social,Oldest,Tick,B.Pages[0].size(),B.Pages[1].size(),B.Pages[2].size(),Samples,Allocation,Millis);
    for(const auto& Page:B.Pages)for(const int Index:Page){
        const FSite& S=B.Sites[Index];
        assert(!S.Uses.empty()&&S.Last<=Tick);
        for(const FUse& U:S.Uses){
            assert(U.Tick>B.Start&&U.Tick<=S.Last);
            assert(U.Rank()<=S.Uses[S.Best].Rank());
            if(U.Next>=0)assert(S.Uses[U.Next].Id==U.Id&&S.Uses[U.Next].Tick>U.Tick);
        }
    }
    if(Tick==0||Oldest==Tick)assert(B.Sites.empty());
    else if(Seed==71028&&Social){
        const FSite* S=nullptr;
        const FUse& U=Find(B,EKind::Shelter,89,8290,S);
        const FJourney J=B.Journey(*S,U);
        assert(S->Pieces.size()==4&&U.Piece==5&&U.Maker==52);
        assert(J.Left==8322&&J.Out==8394&&J.PeakTick==8431&&std::abs(J.Peak-173.1101f)<.001f);
        if(Tick==8607)assert(!U.Returned&&U.Next<0&&J.End==Tick);
        else{
            Check(B,89,8290,5,8322,8394,8608,444.846192);
            if(Tick>=9600){
                assert(J.EmptyFirst==8636&&J.EmptyTicks==(Tick==9600?965:1084));
                assert(S->Last==std::min(9768,Tick));
                assert(S->Uses.size()==5);
            }
        }
    }else if(Seed==71003&&!Social){
        Check(B,105,10132,27,10238,0,10638,381.799491);
        Check(B,105,10375,8,10538,0,11899,1297.06993);
    }else if(Seed==71028&&!Social){
        Check(B,232,18681,78,18723,18784,19433,991.245335);
        Check(B,232,19433,78,19451,19513,20083,848.124462);
    }else if(Seed==71003&&Social){
        const FSite* S=nullptr;
        const FUse& Meal=Find(B,EKind::Food,17,358,S);
        assert(Meal.Returned&&S->Uses[Meal.Next].Tick==1111);
        const FUse& Passage=Find(B,EKind::Crossing,45,4452,S);
        assert(Passage.Returned&&S->Uses[Passage.Next].Tick==4746);
    }else if(Seed==70020&&Tick>=7930){
        assert(B.Epoch==2&&B.Start==7930);
        for(const auto& It:B.Tracks)assert(It.first>=FirstId);
    }
    FSelection Menu;
    Menu.Open(B);
    assert((Menu.Current(B)==nullptr)==B.Sites.empty());
    if(Seed==71028&&Social&&Tick==9720){
        assert(Menu.Current(B)&&Menu.Current(B)->Uses[Menu.Visit].Id==89&&Menu.Trip.End==8608);
        Menu.NextVisit(B,1);
        assert(Menu.Trip.End==9720&&Menu.Trip.EmptyTicks==1084);
        assert(Menu.Trip.Presence.back()&&Menu.Trip.Left==8636&&Menu.Trip.Out==8703);
        Menu.NextVisit(B,-1);
        assert(Menu.Trip.End==8608);
    }
    for(int Tab=0;Tab<3;Tab++){
        Menu.Select(B,Tab,0);
        if(B.Pages[Tab].empty()){assert(!Menu.Current(B));continue;}
        for(int Index:{0,int(B.Pages[Tab].size())-1}){
            Menu.Select(B,Tab,Index);
            const auto& Site=*Menu.Current(B);
            assert(Menu.Visit==Site.Best&&Menu.Offset()<=Index&&Menu.Offset()+Menu.Rows>Index);
            Menu.NextVisit(B,-1);Menu.NextVisit(B,1);
            assert(Menu.Visit==Site.Best);
            const FUse& U=Site.Uses[Menu.Visit];
            const FTrack& Track=B.Tracks.find(U.Id)->second;
            const auto& Plot=Menu.Plot;
            assert(Plot.Ticks.front()==U.Tick&&Plot.Ticks.back()==Menu.Trip.End);
            assert(Plot.Ticks.size()<=517&&Menu.Trip.Presence.size()==size_t(Site.Last-U.Tick+1));
            for(const int T:Plot.Ticks){
                const FPoint P=Plot.Project(Track.At(T));
                assert(P.X>=22&&P.X<=578&&P.Y>=22&&P.Y<=366);
                assert(Plot.World(P.X,P.Y).Squared(Track.At(T))<.00001f);
            }
            for(int T:{Menu.Trip.PeakTick,Menu.Trip.Left,Menu.Trip.Out})
                if(T)assert(std::find(Plot.Ticks.begin(),Plot.Ticks.end(),T)!=Plot.Ticks.end());
        }
    }
    Bytes Control=Before;
    ll_step(Live.data(),80);ll_step(Control.data(),80);
    assert(Live==Control);
}

static void Boundaries()
{
    auto Frame=std::make_unique<LLPicture>();
    Frame->seed=71003;Frame->epoch=1;Frame->wild=1;Frame->count=1;
    LLActor& A=Frame->actors[0];
    A.id=3;
    LLMaterials& M=Frame->materials;
    M.count=3;
    M.pieces[0].links[0]=2;M.pieces[1].links[0]=1;M.pieces[1].links[1]=3;M.pieces[2].links[0]=2;
    LLFrond& P=M.pieces[0];
    P.maker=1;P.placed=5;P.born=1;P.revision=1;
    LLExposure& V=M.visits[0];
    V.visited=1;V.actor=3;V.visitRevision=1;V.visitBorn=1;
    FBook B(71003,1,1,20,235);
    for(int T=20;T<=235;T++){
        Frame->tick=T;
        A.x=T==22?72.f:T==23?150.f:T==24?151.f:0.f;
        if(T==20||T==21||T==117||T==120||T==121||T==225)V.visitTick=T;
        if(T==120){P.revision++;V.visitRevision++;}
        if(T==122)A.x=80;
        if(T==226)Frame->count=0;
        assert(B.Observe(*Frame));
    }
    assert(B.Finish()&&B.Sites.size()==2);
    const auto& First=B.Sites[0];
    assert(First.Last==119&&First.Uses.size()==2&&!First.Uses[0].Returned);
    const FJourney J=B.Journey(First,First.Uses[0]);
    assert(J.Left==23&&J.Out==24);
    const auto& Second=B.Sites[1];
    assert(Second.Uses.size()==2&&Second.Uses[0].Returned);
    assert(B.Journey(Second,Second.Uses[1]).Died);
    assert(!B.Observe(*Frame)&&!B.Finish());
    FBook Later(71003,2,31,240,244);
    Frame->epoch=2;Frame->count=1;A.id=32;V.actor=32;
    for(int T=240;T<=244;T++){
        Frame->tick=T;V.visitTick=T;
        if(T==242)P.owner=31;
        if(T==243){P.owner=0;P.maker=31;P.placed=243;P.revision++;V.visitRevision++;}
        assert(Later.Observe(*Frame));
    }
    assert(Later.Finish()&&Later.Sites.size()==1&&Later.Sites.front().Uses.size()==1);
    assert(Later.Sites.front().Uses.front().Tick==244);
    FBook Wrong(71003,1,1,0,5000);
    Frame->tick=0;
    assert(!Wrong.Observe(*Frame));
    Bytes Wild(ll_size()),Different(ll_size());
    ll_init_wild(Wild.data(),71003);ll_init_social(Different.data(),71003);
    FReader Bad(Wild.data(),Different.data(),71003,1,1,0);
    assert(Bad.Failed&&!Bad.Book.Ready);
    ll_init_wild(Different.data(),71028);
    FReader Corrupt(Wild.data(),Different.data(),71003,1,1,0);
    Corrupt.Step(1);
    assert(Corrupt.Failed&&!Corrupt.Book.Ready);
}
int main()
{
    Boundaries();
    Read(709,false,0);
    Read(71028,true,8607,9900);Read(71028,true,8608,9900);
    Read(71028,true,9600);Read(71028,true,9720);Read(71028,true,9770);
    Read(71003,false,12584);Read(71028,false,21260);Read(71003,true,4760);
    Read(71003,true,5120,9920);
    Read(70020,false,7900);
    Bytes Sea(ll_size());
    ll_init_wild(Sea.data(),70020);ll_step(Sea.data(),7930);
    auto Pic=std::make_unique<LLPicture>();ll_view(Sea.data(),Pic.get());
    assert(Pic->epoch==2&&Pic->count==30);
    Read(70020,false,8200,0,Pic->actors[0].id);
    std::puts("PASS observer journeys, era, failure handling, time bounds and inert readback");
}
