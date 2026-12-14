#pragma once
#include "PlaceRoutes.h"

namespace LumePlaces
{
enum class EEntry { Change, Placement, Repair, Visit, Death, Empty };
struct FEntry
{
    int Tick;
    EEntry Kind;
    int Id=0,Piece=0,Born=0,Revision=0;
    int Other=0; // second frond, mover, last empty tick or role mask
    int Shared=0,Total=0;
    bool Selected=false,Same=false,InsideAtDeath=false,bCauseKnown=false;
    int LeftShelter=0;
    // Zero dates are unavailable. A release can have several simultaneous
    // causes. No cause is inferred from a death on the same tick.
    unsigned Causes=0;
    int Released=0,MoverDied=0;
};

// Built only on request, from one fully verified read. The selected frond's
// observed centre stays fixed even if it is moved or the slot is reused.
struct FHistory
{
    static constexpr int Rows=7,Radius=96,Guest=1,Mover=2;
    bool Open=false,Complete=false,bCauseGap=true;
    int First=0,Through=0;
    int Page=0,Selected=0,Longest=0;
    FPoint Centre;
    std::vector<FEntry> Entries;
    std::vector<int> PageStarts;
    std::vector<unsigned char> Presence;

    int Pages() const {return int(PageStarts.size());}
    int Offset() const {return PageStarts[Page];}
    int End() const {return Page+1<Pages()?PageStarts[Page+1]:int(Entries.size());}
    void Turn(int Direction)
    {
        if(Complete)Page=(Page+Direction+Pages())%Pages();
    }

    void Build(const FReader& Reader,const FSelection& Choice)
    {
        *this=FHistory{};
        const FBook& B=Reader.Book;
        const FSite* Anchor=Choice.Current(B);
        if(Reader.Failed||!B.Ready||!Anchor||Anchor->Kind!=EKind::Shelter)return;
        Open=true;First=B.Start;Through=B.Through;
        if(!Reader.Events.Complete)return;
        const FUse& SelectedUse=Anchor->Uses[Choice.Visit];
        std::array<int,MAT_MAX+1> Born{};
        Born.fill(-1);
        for(const FPiece& Piece:Anchor->Pieces){
            Born[Piece.Number]=Piece.Born;
            if(Piece.Number==SelectedUse.Piece)Centre=Piece.Centre;
        }
        const auto Inside=[this](FPoint P){return Centre.Squared(P)<=Radius*Radius;};
        struct FRole {int Mask=0,Died=0;const FEntry* Latest=nullptr;};
        std::map<int,FRole> Roles;
        const auto Add=[this](FEntry E){
            if(Entries.size()>=FEvents::Limit)return false;
            Entries.push_back(E);return true;
        };
        if(Anchor->Last<B.Through&&!Add({Anchor->Last+1,EEntry::Change}))return;
        for(size_t I=0;I<Reader.Events.Moves.size();++I){
            const FPlacement& M=Reader.Events.Moves[I];
            if(!Inside({M.X,M.Y}))continue;
            Roles[M.Id].Mask|=Mover;
            if(!Add({M.Tick,M.Partner?EEntry::Repair:EEntry::Placement,M.Id,M.Piece,M.Born,M.Revision,M.Partner}))return;
            auto& E=Entries.back();
            E.Released=M.Tick;
            if(I<Reader.MoveCauses.size())E.Causes=Reader.MoveCauses[I];
            E.bCauseKnown=E.Causes!=0;
        }
        for(int Index:B.Pages[int(EKind::Shelter)]){
            const FSite& S=B.Sites[Index];
            int Shared=0;
            for(const FPiece& P:S.Pieces)Shared+=Born[P.Number]==P.Born;
            // A return belongs to the later use of that exact shelter.
            // Going outside the disk alone cannot establish one.
            std::vector<int> Departures(S.Uses.size());
            for(int J=0;J<int(S.Uses.size());J++){
                const FUse& V=S.Uses[J];
                if(V.Returned)Departures[V.Next]=V.Left;
                const auto It=std::lower_bound(S.Pieces.begin(),S.Pieces.end(),V.Piece,
                    [](const FPiece& P,int Number){return P.Number<Number;});
                if(It==S.Pieces.end()||It->Number!=V.Piece)return;
                if(!Inside(It->Centre))continue;
                Roles[V.Id].Mask|=Guest;Roles[V.Maker].Mask|=Mover;
                if(!Add({V.Tick,EEntry::Visit,V.Id,V.Piece,It->Born,It->Revision,V.Maker,
                    Shared,int(S.Pieces.size()),&V==&SelectedUse,&S==Anchor}))return;
                Entries.back().LeftShelter=Departures[J];
            }
        }
        for(const FDeath& D:Reader.Events.Deaths){
            const auto It=Roles.find(D.Id);
            if(It!=Roles.end()){
                FEntry Loss{D.Tick,EEntry::Death,D.Id};
                It->second.Died=D.Tick;
                Loss.Other=It->second.Mask;
                Loss.InsideAtDeath=Inside({D.X,D.Y});
                if(!Add(Loss))return;
            }
        }

        // Every living position counts here, including visitors without a
        // credit and animals passing through after the selected group changed.
        Presence.resize(B.Through-B.Start+1);
        for(const auto& Pair:B.Tracks){
            const FTrack& Track=Pair.second;
            for(int T=Track.First;T<=Track.Last();T++)if(Inside(Track.At(T)))Presence[T-B.Start]=1;
        }
        for(int T=B.Start;T<=B.Through;){
            if(Presence[T-B.Start]){++T;continue;}
            const int Begin=T;
            while(T<=B.Through&&!Presence[T-B.Start])++T;
            Longest=std::max(Longest,T-Begin);
            if(T-Begin>96&&!Add({Begin,EEntry::Empty,0,0,0,0,T-1}))return;
        }
        std::stable_sort(Entries.begin(),Entries.end(),[](const FEntry& A,const FEntry& Other){
            return A.Tick<Other.Tick||(A.Tick==Other.Tick&&A.Kind<Other.Kind);
        });
        // The sweep sees only earlier dates and the current tick. A reused
        // slot or changed revision must not inherit a prior release.
        std::array<const FEntry*,MAT_MAX+1> LastMove{};
        bCauseGap=Reader.CauseGap;
        for(auto& E:Entries){
            if(E.Kind==EEntry::Change||E.Kind==EEntry::Empty)continue;
            auto& Role=Roles[E.Kind==EEntry::Visit?E.Other:E.Id];
            if((Role.Mask&Mover)&&Role.Died<=E.Tick)E.MoverDied=Role.Died;
            const FEntry* Move=nullptr;
            if(E.Kind==EEntry::Placement||E.Kind==EEntry::Repair){
                LastMove[E.Piece]=Role.Latest=&E;
            }else if(E.Kind==EEntry::Visit){
                const FEntry* Prior=LastMove[E.Piece];
                if(Prior&&Prior->Id==E.Other&&Prior->Born==E.Born&&Prior->Revision==E.Revision&&
                   Prior->Tick<E.Tick)Move=Prior;
            }else if(Role.Latest&&Role.Latest->Tick==E.Tick)Move=Role.Latest;
            if(Move){
                E.Released=Move->Tick;E.Causes=Move->Causes;E.bCauseKnown=Move->bCauseKnown;
            }
            if(E.Kind!=EEntry::Death&&!E.bCauseKnown)bCauseGap=true;
        }
        // Keep a release, change and death on one page when they fit.
        const int Count=int(Entries.size());
        for(int I=0;I<Count;){
            PageStarts.push_back(I);
            int Next=std::min(Count,I+Rows);
            if(Next<Count){
                while(Next>I&&Entries[Next].Tick==Entries[Next-1].Tick)--Next;
                if(Next==I)Next=I+Rows;
            }
            for(int J=I;J<Next;J++)if(Entries[J].Selected){Selected=J;Page=Pages()-1;Complete=true;}
            I=Next;
        }
    }
};
}
