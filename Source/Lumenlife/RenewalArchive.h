#pragma once
#include "LumenCore.h"
#include "LumeSocial.h"
#include <memory>
#include <vector>
#include "RenewalPanel.h"
#include "LumeRenewal.h"

namespace ShelterArchive
{
using namespace LumeRenewal;

// These keys select observations, not a sequence of controller actions.
// Check every event and the complete time between the two visits anew.
struct FMark
{
    int Tick,Id,Piece,Revision,Peer;
    EKind Kind;
    unsigned World,Tide;
    int Related=0;
    EReason Reason=EReason::None;
    unsigned Memory=0;
};
struct FSite
{
    unsigned Seed,Rules;
    int Born,Initial,Count;
    FPoint Pin;
    float Heading;
    const FMark* Marks;
};
static constexpr FMark Finn[]={
    {4968,49,27,1,115,EKind::Join,3199806028u,2393076384u},
    {8267,49,27,1,115,EKind::Death,1318135890u,752364767u},
    {10132,105,27,1,115,EKind::Guest,3464728862u,3265311120u,49},
    {10638,105,27,1,115,EKind::Guest,1643164911u,2247664204u,49},
    {12585,105,118,2,115,EKind::Join,884318756u,1857522478u,49,EReason::DeathRelease},
    {13894,148,118,2,115,EKind::Guest,1435487098u,1323086949u,105,EReason::DeathRelease}
};
static constexpr FMark Rejoined[]={
    {7357,52,124,1,0,EKind::Move,1527703838u,706745319u},
    {7662,52,124,1,0,EKind::Death,3275460778u,2223684517u},
    {7938,61,130,1,45,EKind::Join,1258941712u,1304726849u,52},
    {7980,61,130,2,0,EKind::Move,3021992873u,2028137066u,52},
    {8686,64,130,2,45,EKind::Guest,1944063950u,640095042u,61},
    {10632,61,130,2,45,EKind::Death,3459429198u,2407633856u,52},
    {11773,109,130,3,45,EKind::Guest,1653824538u,1647701327u,98},
    {11995,98,130,4,45,EKind::Break,2672012598u,3796155058u,61},
    {12508,109,154,1,45,EKind::Join,863897323u,3441092292u,98},
    {12613,109,154,1,45,EKind::Death,1537282349u,2148387191u,98},
    {12687,98,130,6,45,EKind::Rejoin,3536756367u,3374873581u,61,EReason::NoLoss},
    {13216,124,130,6,45,EKind::Guest,412457783u,3510184005u,98,EReason::NoLoss}
};
static constexpr FMark Vacancy[]={
    {19553,214,95,1,0,EKind::Guest,507880212u,765879792u,170,EReason::None,2327958465u},
    {19644,214,95,1,0,EKind::Leave,1850964312u,3909348757u,0,EReason::None,2855673170u},
    {21712,242,95,1,0,EKind::Enter,3018208261u,2789297390u,0,EReason::NoLivingWork,1354951285u},
    {21946,234,65,1,0,EKind::Guest,4273049259u,1511213744u,87,EReason::NoLivingWork,221672438u}
};
static constexpr FSite Sites[]={
    {71003,LL_RULE_WILD,4058,4,int(std::size(Finn)),{740,1040,4},.25f,Finn},
    {71012,LL_RULE_WILD,3953,7,int(std::size(Rejoined)),{1420,568,5},-.52f,Rejoined},
    {71012,LL_RULE_SOCIAL,3934,1,int(std::size(Vacancy)),{99.389656f,623.920288f,3},1.1f,Vacancy}
};
struct FPerson
{
    int Born=0,Parent=0,Generation=0,Root=0;
};
static bool Linked(const LLFrond& P,int Slot)
{
    for(int Id:P.links)if(Id==Slot)return true;
    return false;
}
struct FArchive
{
    std::unique_ptr<LLPicture> Picture=std::make_unique<LLPicture>();
    std::unique_ptr<LLRenewalTick> Tick=std::make_unique<LLRenewalTick>();
    std::vector<FPerson> Lives;
    std::vector<unsigned char> Scan,Starts[16];
    LumeRenewal::FClip Clip;
    bool Failed=false,PairBroken=false;
    int Broken=0,Partner=0;
    int Site=0,Next=0,Rendered=-1,Showing=-1,LastInside=-1;
    const ShelterArchive::FSite& Source() const {return ShelterArchive::Sites[Site];}

    bool Begin(int Index,std::array<unsigned,4> Run)
    {
        if(Index<0||Index>=int(std::size(Sites)))return false;
        Site=Index;Next=0;PairBroken=false;
        LastInside=Showing=Rendered=-1;
        for(auto& Start:Starts)Start.clear();
        Lives.clear();Lives.emplace_back();
        const auto& S=Source();
        Clip={};
        Clip.Sea={Run,S.Seed,S.Rules,1};
        Clip.Centre=S.Pin;Clip.Heading=S.Heading;Clip.Radius=96;
        Clip.Count=S.Count;Clip.Initial=S.Initial;
        for(int I=0;I<S.Count;I++){
            auto& E=Clip.Events[I];
            E.Tick=S.Marks[I].Tick;E.First=E.Tick-16;E.Last=E.Tick+16;
        }
        Scan.resize(ll_size());
        return ll_init_rules(Scan.data(),S.Seed,S.Rules)!=0;
    }

    LumeRenewal::ERelation Relation(int Id,int Other) const
    {
        using LumeRenewal::ERelation;
        if(Other>=int(Lives.size())||Other<=0||!Lives[Other].Generation||Id==Other)
            return ERelation::Unknown;
        if(Lives[Id].Parent==Other)return ERelation::Child;
        for(int Ancestor=Lives[Id].Parent;Ancestor>0;Ancestor=Lives[Ancestor].Parent)
            if(Ancestor==Other)return ERelation::Descendant;
        return Lives[Id].Root==Lives[Other].Root?ERelation::SameLine:ERelation::OtherLine;
    }

    bool Confirm(int Inside)
    {
        using namespace LumeRenewal;
        const auto& S=Source();
        const auto& Ref=S.Marks[Next];
        auto& E=Clip.Events[Next];
        if(Ref.Id>=int(Lives.size())||!Lives[Ref.Id].Generation||Ref.Piece>Picture->materials.count||
           Ref.Peer>Picture->materials.count||Starts[Next].empty()||ll_hash(Scan.data())!=Ref.World||
           ll_tide_hash(Scan.data())!=Ref.Tide||ll_social_hash(Scan.data())!=Ref.Memory)return false;
        const auto& P=Picture->materials.pieces[Ref.Piece-1];
        if(P.born!=S.Born||P.revision!=Ref.Revision)return false;
        E.Actor={Ref.Id,Lives[Ref.Id].Born,0,Lives[Ref.Id].Generation};
        E.Kind=Ref.Kind;E.Piece=Ref.Piece;E.Peer=Ref.Peer;E.Related=Ref.Related;
        E.Relation=Relation(Ref.Id,Ref.Related);
        E.Reason=Ref.Reason;
        for(int I=0;I<Picture->numBeats;I++){
            const auto& B=Picture->beats[I];
            if(B.tick==E.Tick&&B.kind==LL_LOSS&&B.a==Ref.Id){
                E.Actor.Died=B.tick;
                if(E.Kind==EKind::Death)E.Causes=B.value>0?LL_RELEASE_AGE:LL_RELEASE_STARVED;
            }
        }
        if(Ref.Peer&&Picture->materials.pieces[Ref.Peer-1].born!=S.Born)return false;
        if(E.IsRelease()||Ref.Kind==EKind::Move){
            const LLRelease* Release=nullptr;
            for(int I=0;I<Tick->releases;I++){
                const auto& R=Tick->release[I];
                if(R.reed.slot==E.Piece&&R.reed.born==S.Born&&R.mover==Ref.Id&&
                   R.birth==E.Actor.Born&&R.newRevision==Ref.Revision)Release=&R;
            }
            if(!Release||P.maker!=Ref.Id||P.placed!=E.Tick||P.owner)return false;
            E.Causes=Release->flags;
            if(E.Peer){
                bool Joined=false;
                for(int I=0;I<Tick->links;I++){
                    const auto& Link=Tick->link[I];
                    if(Link.kind==LL_RENEWAL_JOIN&&Link.reed.slot==E.Piece&&Link.peer.slot==E.Peer&&
                       Link.reed.born==S.Born&&Link.peer.born==S.Born&&Link.mover==Ref.Id)Joined=true;
                }
                if(!Joined||!ShelterArchive::Linked(P,E.Peer))return false;
            }
            if(E.Kind==EKind::Rejoin&&(!PairBroken||Broken!=E.Piece||Partner!=E.Peer))return false;
            if(Ref.Reason==EReason::DeathRelease&&!E.AtDeath())return false;
        }else if(E.Kind==EKind::Guest){
            for(int I=0;I<Tick->shades;I++){
                const auto& V=Tick->shade[I];
                if(V.user==Ref.Id&&V.birth==E.Actor.Born&&V.reed.slot==E.Piece&&V.reed.born==S.Born&&
                   V.revision==P.revision&&V.guest&&V.qualified&&V.maker==Ref.Related)
                    E.Saving=V.accumulated;
            }
            if(E.Saving<.056f)return false;
        }else if(E.Kind==EKind::Death){
            if(E.Actor.Died!=E.Tick)return false;
        }else if(E.Kind==EKind::Break){
            for(int I=0;I<Tick->links;I++){
                const auto& L=Tick->link[I];
                if(L.kind==LL_RENEWAL_BREAK&&L.reed.born==S.Born&&L.peer.born==S.Born&&
                   ((L.reed.slot==E.Piece&&L.peer.slot==E.Peer)||(L.reed.slot==E.Peer&&L.peer.slot==E.Piece)))
                    {PairBroken=true;Broken=E.Piece;Partner=E.Peer;}
            }
            if(!PairBroken||P.owner!=Ref.Id||ShelterArchive::Linked(P,E.Peer))return false;
        }else if(E.Kind==EKind::Enter||E.Kind==EKind::Leave){
            if(Inside!=Ref.Id)return false;
            if(E.Kind==EKind::Enter){
                if(!Next||LastInside!=Clip.Events[Next-1].Tick)return false;
                E.Interval=EInterval::Empty;
            }
        }else return false;
        E.Verified=true;
        return E.Valid();
    }

    bool Verify(LumeRenewal::FPanel& Panel)
    {
        const auto& S=Source();
        auto* Data=Scan.data();
        const int End=std::min(ll_tick(Data)+96,Clip.Events[S.Count-1].Tick);
        while(ll_tick(Data)<End){
            if(!ll_renewal_step(Data,Tick.get())||!Tick->scope.complete||Tick->scope.version!=LL_RENEWAL_ABI||
               Tick->scope.rules!=S.Rules||Tick->scope.epoch!=1||Tick->scope.seed!=S.Seed||
               Tick->scope.tick!=ll_tick(Data))return false;
            ll_view(Data,Picture.get());
            const int T=Picture->tick;
            int Inside=0;
            for(int I=0;I<Picture->count;I++){
                const auto& A=Picture->actors[I];
                if(A.id<1||A.id>4096||A.parent<0||A.parent>=A.id)return false;
                if(A.id>=int(Lives.size()))Lives.resize(A.id+1);
                auto& Life=Lives[A.id];
                if(!Life.Generation){
                    Life={A.birthTick,A.parent,A.gen,A.parent?Lives[A.parent].Root:A.id};
                    if(!Life.Root)return false;
                }else if(Life.Born!=A.birthTick)return false;
                const float DX=A.x-S.Pin.X,DY=A.y-S.Pin.Y;
                if(DX*DX+DY*DY<=96.f*96.f)Inside=A.id;
            }
            if(PairBroken&&!(T==S.Marks[Next].Tick&&S.Marks[Next].Kind==EKind::Rejoin)&&
               (Picture->materials.pieces[Broken-1].born!=S.Born||
                Picture->materials.pieces[Partner-1].born!=S.Born||
                Linked(Picture->materials.pieces[Broken-1],Partner)))return false;
            if(T==Clip.Events[Next].First)Starts[Next]=Scan;
            if(T==Clip.Events[Next].Tick){
                if(!Confirm(Inside))return false;
                if(Clip.Events[Next].Kind==LumeRenewal::EKind::Rejoin)PairBroken=false;
                ++Next;
            }
            if(Inside)LastInside=T;
        }
        if(Next<S.Count)return true;
        Clip.Verified=true;Panel.CanSwitch=true;
        Scan.clear();
        return Panel.Open(Clip);
    }
};
}
