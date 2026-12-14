#include "TipView.h"

namespace LumeTips
{
namespace
{
bool Recorded(const FSea& Sea)
{
    return Sea.Rules==LL_RULE_BLUEPRINT&&Sea.Same(Sea);
}

bool MemberValid(const FMember& M,int Through)
{
    return M.Id>0&&M.Birth>=-24*LL_SHORE_HZ&&M.Birth<=Through&&
        (!M.Death||(M.Death>std::max(0,M.Birth)&&M.Death<=Through))&&
        M.Key[0]>0&&M.Key[0]<=M.Id&&(!M.Key[1]||(M.Key[1]>M.Key[0]&&M.Key[1]<=M.Id))&&
        M.Spread>=-4&&M.Spread<=4&&(M.Key[1]||!M.Spread);
}

bool BirthValid(const FBirth& B)
{
    const auto& P=B.Parent;
    const auto& C=B.Child;
    if(!Recorded(B.Sea)||!MemberValid(P,B.Through)||!MemberValid(C,B.Through)||
       P.Id>=C.Id||C.Birth<=std::max(P.Birth,0)||(P.Death&&P.Death<=C.Birth))return false;
    if(B.Edit==EEdit::Split)return !P.Key[1]&&C.Key[0]==P.Key[0]&&C.Key[1]==C.Id&&std::abs(C.Spread)<=1;
    if(B.Edit==EEdit::Loss)return P.Key[1]&&!C.Key[1]&&(C.Key[0]==P.Key[0]||C.Key[0]==P.Key[1]);
    if(P.Key[0]!=C.Key[0]||P.Key[1]!=C.Key[1]||std::abs(P.Spread-C.Spread)>1)return false;
    switch(B.Edit){
    case EEdit::Copy:return P.Spread==C.Spread;
    case EEdit::Spread:return P.Spread!=C.Spread;
    case EEdit::RefusedSplit:return P.Key[1]!=0;
    case EEdit::RefusedLoss:return P.Key[1]==0;
    default:return false;
    }
}

bool InRange(FPoint P)
{
    return std::abs(P.X)<=4096&&std::abs(P.Y)<=4096;
}

bool OnShaft(const FPose& P,FPoint At)
{
    if(!InRange(At))return false;
    const double X=double(P.B.X)-P.A.X,Y=double(P.B.Y)-P.A.Y;
    const double U=double(At.X)-P.A.X,V=double(At.Y)-P.A.Y;
    const double T=std::clamp((U*X+V*Y)/(X*X+Y*Y),0.,1.);
    return std::hypot(U-T*X,V-T*Y)<.001;
}

double Displacement(const FPose& Start,const FPose& P,float Radius)
{
    const double X=double(P.A.X)+P.B.X-Start.A.X-Start.B.X;
    const double Y=double(P.A.Y)+P.B.Y-Start.A.Y-Start.B.Y;
    return std::hypot(X,Y)*.5/Radius;
}

bool TurnValid(const FTurn& T)
{
    if(T.Steps<0||T.Steps>TurnTicks||T.Stop<EStop::Complete||T.Stop>EStop::Dead||
       (T.Stop==EStop::Complete&&T.Steps!=TurnTicks)||T.Spread< -4||T.Spread>4||
       !(T.Radius>0&&T.Radius<=16.4f&&T.Width>0&&T.Width<=10))return false;
    if(!T.Constructed||T.Actor.Id){
        if(!Recorded(T.Sea)||T.Tick<1||T.Actor.Birth< -24*LL_SHORE_HZ||!T.Actor.KnownAt(T.Tick)||T.Piece<1||T.Piece>192||
           T.Born<0||T.Born>T.Tick||T.Revision<0)return false;
    }else if(T.Tick||T.Piece||T.Born||T.Revision||T.Sea.Rules)return false;
    const auto& Start=T.Frame[0][0];
    for(int Arm=0;Arm<T.Arms();Arm++){
        const auto& Row=T.Frame[Arm];
        const bool Single=Arm==int(EArm::Single);
        if(!Row[0].A.Same(Start.A)||!Row[0].B.Same(Start.B)||!Row[0].Centre.Same(Start.Centre)||
           !Row[0].Shoulder.Same(Start.Shoulder)||Row[0].Cost!=0)return false;
        if(!Single&&(!Row[0].Tip[0].Same(Start.Tip[0])||!Row[0].Tip[1].Same(Start.Tip[1])||
           Row[0].Primary!=Start.Primary))return false;
        for(int I=0;I<=T.Steps;++I){
            const auto& P=Row[I];
            if(!InRange(P.Centre)||!InRange(P.Shoulder)||!InRange(P.Tip[0])||(!Single&&!InRange(P.Tip[1]))||
               !InRange(P.A)||!InRange(P.B)||P.A.Same(P.B)||P.Primary<0||P.Primary>(Single?1:2)||
               (P.Primary&&!OnShaft(P,P.Anchor[P.Primary-1]))||
               (P.Second&&(Arm!=int(EArm::Split)||!T.Spread||!P.Primary||!OnShaft(P,P.Anchor[2-P.Primary])))||
               !(P.Cost>=0&&std::isfinite(P.Cost))||
               (P.Error!=-1&&!(P.Error>=0&&std::isfinite(P.Error)))||
               (P.Distance!=-1&&!(P.Distance>=0&&std::abs(P.Distance-Displacement(Start,P,T.Radius))<.001)))return false;
            if(I){
                const auto& Prior=Row[I-1];
                if(P.Cost<Prior.Cost)return false;
                // Frame zero may precede the grab. Never switch primary or
                // join a second pickup to a previous hold after release.
                if(P.Primary&&(I>1||Prior.Primary)&&P.Primary!=Prior.Primary)return false;
                // The recording follows one attempt. Only the body on the
                // original path can continue after the release reading.
                if(!T.Constructed&&I>1&&!Prior.Primary&&
                   (!P.A.Same(Prior.A)||!P.B.Same(Prior.B)||P.Cost!=Prior.Cost||
                    P.Distance!=Prior.Distance||P.Error!=Prior.Error))return false;
            }
        }
    }
    return true;
}
}

int FBirth::Added() const
{
    return Edit==EEdit::Split?Child.Key[1]:0;
}

int FBirth::Lost() const
{
    return Edit==EEdit::Loss?Parent.Key[Child.Key[0]==Parent.Key[0]?1:0]:0;
}

bool FClip::Valid() const
{
    if(!Verified||BirthCount<0||BirthCount>MaxBirths||TurnCount<0||TurnCount>MaxTurns)return false;
    for(int I=0;I<BirthCount;++I)if(!BirthValid(Births[I]))return false;
    for(int I=0;I<TurnCount;++I)if(!TurnValid(Turns[I]))return false;
    return true;
}

bool FPanel::Open(const FClip& C)
{
    if(Leaving||Active()||!C.Valid())return false;
    Clip=C;
    Comparing=!Clip.BirthCount&&Clip.TurnCount;
    return true;
}

const FBirth* FPanel::Birth() const
{
    return Active()&&!Comparing&&Clip.BirthCount?&Clip.Births[BirthIndex]:nullptr;
}

const FTurn* FPanel::Turn() const
{
    return Active()&&Comparing?&Clip.Turns[TurnIndex]:nullptr;
}

const FPose* FPanel::Pose(EArm Arm) const
{
    const auto* T=Turn();
    return T&&Arm>=EArm::Split&&int(Arm)<T->Arms()?&T->Frame[int(Arm)][At]:nullptr;
}

double FPanel::Moved(EArm Arm) const
{
    const auto* P=Pose(Arm);
    if(!P)return 0;
    return P->Distance<0?Displacement(Turn()->Frame[0][0],*P,Turn()->Radius):P->Distance;
}

int FPanel::Held(EArm Arm) const
{
    if(!Pose(Arm))return 0;
    int N=0;
    while(N<At&&Turn()->Frame[int(Arm)][N+1].Primary)++N;
    return N;
}

bool FPanel::Passed(EArm Arm) const
{
    return At==TurnTicks&&Turn()&&Turn()->Stop==EStop::Complete&&Held(Arm)==TurnTicks&&Moved(Arm)>=1;
}

int FPanel::NextEdit() const
{
    if(Birth())for(int Offset=1;Offset<Clip.BirthCount;++Offset){
        const int I=(BirthIndex+Offset)%Clip.BirthCount;
        if(Clip.Births[I].Edit!=EEdit::Copy)return I;
    }
    return -1;
}

bool FPanel::Enabled(EKey Key) const
{
    if(Leaving)return false;
    if(Key==EKey::Escape||Key==EKey::End)return true;
    if(!Active())return false;
    switch(Key){
    case EKey::B:return Comparing&&Clip.BirthCount;
    case EKey::C:return !Comparing&&Clip.TurnCount;
    case EKey::Tab:return Count()>1;
    case EKey::Left:return Comparing?At>0:BirthIndex>0;
    case EKey::Right:return Comparing?At<Turn()->Steps:BirthIndex+1<Clip.BirthCount;
    case EKey::Space:return Comparing&&Turn()->Steps>0;
    case EKey::One:case EKey::Two:case EKey::Three:return Comparing;
    case EKey::Four:return Comparing&&Turn()->HasHalf;
    default:return false;
    }
}

void FPanel::Handle(EKey Key)
{
    if(!Enabled(Key))return;
    if(Key==EKey::Escape||Key==EKey::End){Close();return;}
    if(Key>=EKey::One&&Key<=EKey::Four){
        Selected=EArm(int(Key)-int(EKey::One));
        return;
    }
    Fraction=0;
    if(Key==EKey::Space){
        if(At==Turn()->Steps)At=0;
        Playing=!Playing;
        return;
    }
    Playing=false;
    if(Key==EKey::B||Key==EKey::C)Comparing=Key==EKey::C;
    else if(Key==EKey::Tab){
        if(Comparing){
            TurnIndex=(TurnIndex+1)%Clip.TurnCount;
            At=0;Selected=EArm::Split;
        }else{
            const int Next=NextEdit();
            BirthIndex=Next<0?(BirthIndex+1)%Clip.BirthCount:Next;
        }
    }else{
        int& Cursor=Comparing?At:BirthIndex;
        Cursor+=Key==EKey::Left?-1:1;
    }
}

void FPanel::Advance(float Seconds)
{
    if(!Playing||!(Seconds>0&&std::isfinite(Seconds)))return;
    Fraction+=4.*Seconds;
    if(Fraction<1)return;
    // Quarter speed. A late frame never skips a contact or a release.
    Fraction=std::min(Fraction-1.,.999);
    if(++At==Turn()->Steps)Playing=false;
}

void FPanel::Close()
{
    Playing=false;
    Leaving=true;
}
}
