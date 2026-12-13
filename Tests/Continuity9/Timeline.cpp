#include "../../Source/Lumenlife/PlaceHistory.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#ifdef NDEBUG
#error Assertions required
#endif
using namespace LumePlaces;
using Bytes=std::vector<unsigned char>;

static FSelection Choose(const FBook& B,int Id,int Tick)
{
    FSelection V;
    for(int I=0;I<int(B.Pages[0].size());I++){
        const FSite& S=B.Sites[B.Pages[0][I]];
        for(int J=0;J<int(S.Uses.size());J++)if(S.Uses[J].Id==Id&&S.Uses[J].Tick==Tick){
            V.Select(B,0,I,J);
            return V;
        }
    }
    assert(false);return V;
}

static FHistory Read(unsigned Seed,bool Social,int Tick,int LiveTick,int Id,int Visit,int Founding=0)
{
    Bytes Stamp(ll_size());
    if(Social)ll_init_social(Stamp.data(),Seed);else ll_init_wild(Stamp.data(),Seed);
    auto P=std::make_unique<LLPicture>();
    int First=1;
    if(Founding){
        Bytes Sample=Stamp;ll_step(Sample.data(),Founding);ll_view(Sample.data(),P.get());
        assert(P->epoch==2&&P->count==30);
        First=P->actors[0].id;
        for(int I=1;I<P->count;I++)First=std::min(First,P->actors[I].id);
    }
    const int Oldest=std::max(0,LiveTick-Window);
    ll_step(Stamp.data(),Oldest-Oldest%160);
    Bytes Cursor=Stamp;
    ll_step(Cursor.data(),Tick-ll_tick(Cursor.data()));
    Bytes Live=Cursor;
    ll_step(Live.data(),LiveTick-Tick);
    const Bytes Initial=Stamp,AtTick=Cursor,Before=Live;
    ll_view(Cursor.data(),P.get());
    FReader R(Stamp.data(),Cursor.data(),Seed,P->epoch,First,Oldest);
    FHistory H;
    FSelection V;
    H.Build(R,V);assert(!H.Open);
    while(!R.Failed&&!R.Book.Ready)R.Step(11);
    const FBook& B=R.Book;
    assert(!R.Failed&&B.Ready&&R.Events.Complete&&B.Start==std::max(Oldest,Founding));
    for(const auto& M:R.Events.Moves)assert(M.Id>=First&&M.Tick>=B.Start&&M.Tick<=Tick);
    for(const auto& D:R.Events.Deaths)assert(D.Id>=First&&D.Tick>=B.Start&&D.Tick<=Tick);
    if(Id)V=Choose(B,Id,Visit);
    else {
        V.Open(B);
        assert(V.Current(B)&&V.Tab==0);
        const auto& Default=V.Current(B)->Uses[V.Visit];
        Id=Default.Id;Visit=Default.Tick;
    }
    const auto Begin=std::chrono::steady_clock::now();
    H.Build(R,V);
    const double Time=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Begin).count();
    assert(H.Complete&&H.Open&&H.Entries[H.Selected].Id==Id&&H.Entries[H.Selected].Tick==Visit);
    assert(H.Presence.size()==size_t(B.Through-B.Start+1));
    int Marked=0,Prev=B.Start;
    for(const auto& E:H.Entries){
        assert(E.Tick>=Prev&&E.Tick<=Tick&&(!E.Id||E.Id>=First));
        if(E.Kind==EEntry::Visit)assert(E.Other>=First&&E.Other!=E.Id);
        if(E.Kind==EEntry::Empty)assert(E.Other<=Tick&&E.Other-E.Tick>=96);
        Marked+=E.Selected;Prev=E.Tick;
    }
    assert(Marked==1);
    const int Page=H.Page;
    assert(H.Offset()<=H.Selected&&H.Selected<H.End());
    for(int J=0;J<H.Pages();J++){
        assert(H.Offset()<H.End()&&H.End()-H.Offset()<=H.Rows);
        if(H.Offset())assert(H.Entries[H.Offset()].Tick!=H.Entries[H.Offset()-1].Tick);
        H.Turn(-1);
    }
    assert(Page==H.Page);
    H.Turn(1);H.Turn(-1);assert(Page==H.Page);
    // Independently scan every live body, including uncredited passers-by.
    Bytes Check=Initial;
    ll_step(Check.data(),B.Start-ll_tick(Check.data()));
    int Longest=0,Gap=0;
    for(int T=B.Start;T<=Tick;T++){
        ll_view(Check.data(),P.get());
        for(const auto& E:H.Entries)if(E.Kind==EEntry::Death&&E.Tick==T){
            bool Found=false;
            for(int I=P->numBeats-1;I>=0&&P->beats[I].tick==T;I--){
                const LLBeat& D=P->beats[I];
                if(D.kind==LL_LOSS&&D.a==E.Id){
                    const float X=D.x-H.Centre.X,Y=D.y-H.Centre.Y;
                    assert(E.InsideAtDeath==(X*X+Y*Y<=96.f*96.f));Found=true;
                }
            }
            assert(Found);
        }
        bool Inside=false;
        for(int I=0;I<P->count;I++){
            const LLActor& A=P->actors[I];
            const float X=A.x-H.Centre.X,Y=A.y-H.Centre.Y;
            if(X*X+Y*Y<=96.f*96.f)Inside=true;
        }
        assert(Inside==!!H.Presence[T-B.Start]);
        Gap=Inside?0:Gap+1;Longest=std::max(Gap,Longest);
        if(T<Tick)ll_step(Check.data(),1);
    }
    assert(Check==Cursor&&Longest==H.Longest);
    assert(Stamp==Initial&&Cursor==AtTick&&Live==Before);
    Bytes Control=Before;
    ll_step(Live.data(),80);ll_step(Control.data(),80);
    assert(Live==Control);
    const size_t Extra=R.Events.Moves.capacity()*sizeof(FPlacement)+R.Events.Deaths.capacity()*sizeof(FDeath)+
        H.Entries.capacity()*sizeof(FEntry)+H.PageStarts.capacity()*sizeof(int)+H.Presence.capacity();
    std::printf("Sea %u social %d [%d,%d] page %d/%d rows %zu longest gap %d extra buffers %zu B build %.3f ms\n",
        Seed,Social,B.Start,Tick,Page+1,H.Pages(),H.Entries.size(),Longest,Extra,Time);
    FHistory Blocked;
    R.Events.Complete=false;
    Blocked.Build(R,V);assert(Blocked.Open&&!Blocked.Complete&&Blocked.Entries.empty());
    R.Failed=true;
    Blocked.Build(R,V);assert(!Blocked.Open);
    return H;
}

static void Synthetic()
{
    Bytes Start(ll_size());ll_init_wild(Start.data(),71003);
    Bytes End=Start;ll_step(End.data(),240);
    FReader R(Start.data(),End.data(),71003,1,1,0);
    auto P=std::make_unique<LLPicture>();
    P->seed=71003;P->epoch=1;P->wild=1;P->count=1;
    auto& A=P->actors[0];A.id=3;A.gen=2;
    auto& M=P->materials;
    M.count=3;M.pieces[0].links[0]=2;M.pieces[1].links[0]=1;M.pieces[1].links[1]=3;M.pieces[2].links[0]=2;
    auto& Q=M.pieces[0];
    Q.born=1;Q.maker=1;Q.placed=1;Q.revision=1;
    auto& V=M.visits[0];V.visited=1;V.visitRevision=1;V.visitBorn=1;V.actor=3;
    for(int T=0;T<=240;T++){
        P->tick=T;
        A.x=(T>=5&&T<=100)||(T>=104&&T<=200)?97.f:96.f;
        if(T==3||T==103||T==201)V.visitTick=T;
        if(T==101){
            // Same numbers and revision. Every piece is a new object.
            for(int I=0;I<3;I++)M.pieces[I].born=101;
            V.visitBorn=101;
            M.placements=2;Q.placed=101;M.pieces[1].placed=101;M.pieces[1].maker=2;
            Q.fixed=M.pieces[1].fixed=101;M.repairs=1;
        }
        assert(R.Book.Observe(*P));R.Events.Observe(*P,1);
    }
    assert(R.Book.Finish());
    FHistory H;
    H.Build(R,Choose(R.Book,3,3));
    assert(H.Complete&&H.Longest==97);
    int Empty=0,Visits=0,Moves=0;
    for(const auto& E:H.Entries){
        if(E.Kind==EEntry::Empty){assert(E.Tick==104&&E.Other==200);Empty++;}
        if(E.Kind==EEntry::Visit){assert(E.Selected?E.Same&&E.Shared==3:!E.Same&&!E.Shared);Visits++;}
        if(E.Kind==EEntry::Placement)Moves++;
        assert(E.Kind!=EEntry::Repair);
    }
    assert(Empty==1&&Visits==3&&Moves==2);
    FEvents Dense;
    for(int I=0;I<=FEvents::Limit;I++){
        P->tick=I+500;Q.placed=P->tick;M.placements++;
        Dense.Observe(*P,1);
    }
    assert(!Dense.Complete&&Dense.Moves.size()==FEvents::Limit);
}
int main()
{
    Synthetic();
    for(const int T:{12584,12585,13893,13894}){
        const auto H=Read(71003,false,T,13894,105,10132);
        assert(std::any_of(H.Entries.begin(),H.Entries.end(),[](const FEntry& E){
            return E.Tick==10638&&E.Id==105&&E.Same&&E.LeftShelter==10238;
        }));
        assert(std::any_of(H.Entries.begin(),H.Entries.end(),[](const FEntry& E){
            return E.Tick==11899&&E.Id==105&&!E.Same&&E.LeftShelter==10538;
        }));
        int Repair=0,Death=0,Change=0,Later=0;
        for(const auto& E:H.Entries){
            if(E.Tick==12585&&E.Kind==EEntry::Repair&&E.Id==105&&E.Piece==118&&E.Other==115)Repair++;
            if(E.Kind==EEntry::Death&&E.Id==105){assert(E.Tick==12585);Death++;}
            if(E.Kind==EEntry::Change){assert(E.Tick==12585);Change++;}
            if(E.Tick==13894&&E.Kind==EEntry::Visit&&E.Id==148){
                assert(!E.Same&&E.Other==105&&E.Piece==118&&E.Shared==4&&E.Total==5);Later++;
            }
        }
        assert(Repair==(T>=12585)&&Death==Repair&&Change==Repair&&Later==(T==13894));
    }
    const auto H=Read(71012,true,21946,21946,214,19553);
    assert(H.Longest==2067);
    assert(std::any_of(H.Entries.begin(),H.Entries.end(),[](const FEntry& E){
        return E.Kind==EEntry::Visit&&E.Id==234&&E.Tick==21946&&!E.Same&&E.Shared==7;
    }));
    Read(71009,true,7824,7824,88,7417,6321);
    assert(Read(71028,true,9720,9720,89,8290).Longest==1043);
    Read(709,true,9600,9600,0,0);
    std::puts("PASS place history, replacement, ambiguous repair, cursor, death, gaps, era and inert replay");
}
