#include "MealView.h"

namespace LumeMeals
{
namespace
{
constexpr int PageSize=4;
constexpr int LastTick=2000000000;

bool InSea(FPoint P)
{
    return P.X>=0&&P.X<=1800&&P.Y>=0&&P.Y<=1170;
}

bool FoodValid(const FFood& F)
{
    return F.Source>0&&F.Source<=65535&&F.Profile>0&&F.Profile<=65535&&F.PartA>=0&&F.PartA<=1000&&
        F.Pattern>=EPattern::Halo&&F.Pattern<=EPattern::Plain;
}

bool Compatible(const FFood& A,const FFood& B)
{
    return A.Profile!=B.Profile||(A.PartA==B.PartA&&A.Pattern==B.Pattern);
}

bool RouteValid(const FMeal& M)
{
    const auto& L=M.Light;
    if(!M.Sea.Same(M.Sea)||M.Sea.Rules!=LL_RULE_BLUEPRINT||M.Sea.Seed!=L.Seed||
       M.Tick<1||M.Tick>LastTick||M.Ordinal<1||M.Ordinal>320||
       L.Born<0||L.Born>M.Tick||L.Era<1||L.Era>L.Born+1||L.Era>M.Sea.Era||
       L.Slot<1||L.Slot>320||!L.Generation||L.Generation>4u+2u*unsigned(L.Born)||
       !FoodValid(L.Food)||!InSea(L.Origin)||M.PushCount<0||M.PushCount>MaxPushes)return false;
    int Era=L.Era,Tick=L.Born;
    auto Position=L.Origin;
    for(int I=0;I<M.PushCount;++I){
        const auto& P=M.Pushes[I];
        // One winner per light. A sweep follows the meal loop, so that
        // tick's move cannot lead to a contact until a later tick.
        if(P.Tick<Tick||(I&&P.Tick==Tick)||P.Tick>=M.Tick||P.Era<Era||P.Era>M.Sea.Era||
           P.Piece<1||P.Piece>192||P.Born<0||P.Born>P.Tick||P.Revision<0||P.Holder<1||
           !InSea(P.To)||P.To.Same(Position)||!P.A.Finite()||!P.B.Finite()||
           (P.A.Same(P.B)&&!P.A.Same({})))return false;
        Era=P.Era;
        Tick=P.Tick;
        Position=P.To;
    }
    if(!M.At.Same(Position)||!InSea(M.Mouth)||!(M.Radius>0&&M.Radius<=32))return false;
    const float X=M.Mouth.X-M.At.X,Y=M.Mouth.Y-M.At.Y;
    return X*X+Y*Y<M.Radius*M.Radius;
}

bool BodyValid(const FMeal& M)
{
    if(!M.Eater.KnownAt(M.Tick)||M.Eater.Birth< -24*LL_SHORE_HZ||M.Units< -8||M.Units>8||
       M.ParentUnits< -8||M.ParentUnits>8||std::abs(M.Units-M.ParentUnits)>1)return false;
    if(!M.Parent.Id)return !M.Units&&!M.ParentUnits;
    return M.Parent.KnownAt(M.Eater.Birth)&&M.Parent.Birth>=-24*LL_SHORE_HZ&&M.Parent.Id<M.Eater.Id&&
        M.Eater.Entered==M.Eater.Birth&&M.Eater.Entered<M.Tick;
}

bool EnergyValid(const FMeal& M)
{
    if(!FoodValid(M.Other)||!Compatible(M.Light.Food,M.Other)||M.Other.PartA+M.Light.Food.PartA!=1000||
       !(std::isfinite(M.Before)&&M.Before<=122&&M.Gross>0&&M.Gross<=15&&M.Base>0&&M.Base<=18.6f&&
         M.Debit>=0&&std::isfinite(M.Debit)))return false;
    const float Ceiling=M.Base*1.21f;
    for(const auto* G:{&M.Ordinary,&M.Inherited,&M.Swapped,&M.Reversed}){
        if(!(G->Offered>=0&&G->Offered<=Ceiling&&G->Absorbed==std::min(G->Offered,122.f-M.Before)))return false;
    }
    // Check complementary offers at the study strength. Display the
    // native credits directly, including ties caused by the energy cap.
    const double Ordinary=M.Ordinary.Offered;
    const double Room=std::min(Ordinary,Ceiling-Ordinary);
    const double Shift=.5*Room*(M.Units/8.)*(2*M.Light.Food.PartA-1000)/1000.;
    return std::abs(M.Inherited.Offered-(Ordinary+Shift))<.00001&&
        std::abs(M.Swapped.Offered-(Ordinary-Shift))<.00001&&M.Reversed.Offered==M.Swapped.Offered;
}

bool DietValid(const FMeal& M)
{
    const auto& D=M.Diet;
    if(!D.Count)return true;
    if(D.Count<0||D.Count>MaxFoods||!(D.Range>0&&std::isfinite(D.Range)))return false;
    for(double Energy:{D.Pearls,D.Remains,D.Stolen,D.Lost,D.Received,D.Given}){
        if(!(Energy>=0&&std::isfinite(Energy)))return false;
    }
    int Nearby=0;
    bool Found=false;
    for(int I=0;I<D.Count;++I){
        const auto& Row=D.Lights[I];
        if(!FoodValid(Row.Food)||!Compatible(Row.Food,M.Light.Food)||!Compatible(Row.Food,M.Other)||
           Row.Meals<0||Row.Nearby<0||Row.Nearby>320||!(Row.Absorbed>=0&&std::isfinite(Row.Absorbed))||
           (!Row.Meals&&Row.Absorbed))return false;
        Nearby+=Row.Nearby;
        for(int J=0;J<I;++J){
            const auto& Other=D.Lights[J].Food;
            if(!Compatible(Other,Row.Food)||(Other.Source==Row.Food.Source&&Other.Profile==Row.Food.Profile))return false;
        }
        if(Row.Food.Source==M.Light.Food.Source&&Row.Food.Profile==M.Light.Food.Profile)
            Found=Row.Meals>0&&Row.Absorbed>=M.Ordinary.Absorbed;
    }
    return Found&&Nearby<=320;
}
}

bool FClip::Valid() const
{
    if(!Verified||Count<0||Count>MaxMeals)return false;
    for(int I=0;I<Count;++I){
        const auto& M=Meals[I];
        if(!RouteValid(M)||!BodyValid(M)||!EnergyValid(M)||!DietValid(M))return false;
        for(int J=0;J<I;++J){
            const auto& N=Meals[J];
            if(M.Sea.Seed!=N.Sea.Seed)continue;
            if(M.Sea.Run!=N.Sea.Run||!Compatible(M.Light.Food,N.Light.Food))return false;
            if(M.Light.Slot==N.Light.Slot&&M.Light.Generation==N.Light.Generation)return false;
            if(!M.Sea.Same(N.Sea))continue;
            if(M.Tick==N.Tick&&M.Ordinal==N.Ordinal)return false;
            // Cross-check a life whether it appears as eater or parent.
            if(M.Eater.Id==N.Eater.Id&&(!M.Eater.Same(N.Eater)||!M.Parent.Same(N.Parent)||
                M.Units!=N.Units||M.ParentUnits!=N.ParentUnits))return false;
            if(M.Parent.Id==N.Eater.Id&&(!M.Parent.Same(N.Eater)||M.ParentUnits!=N.Units))return false;
            if(N.Parent.Id==M.Eater.Id&&(!N.Parent.Same(M.Eater)||N.ParentUnits!=M.Units))return false;
            if(M.Parent.Id&&M.Parent.Id==N.Parent.Id&&
               (!M.Parent.Same(N.Parent)||M.ParentUnits!=N.ParentUnits))return false;
        }
    }
    return true;
}

bool FPanel::Open(const FClip& C)
{
    if(Leaving||Active()||!C.Valid())return false;
    Clip=C;
    return true;
}

void FPanel::Select(int Index)
{
    Selected=Index;
    At=0;
    Current=EPage::Route;
}

const FLight* FPanel::Choice(int Index) const
{
    if(Index<0||Index>=Count()||(Index!=Selected&&Current!=EPage::Lights))return nullptr;
    return &Clip.Meals[Index].Light;
}

int FPanel::Pushes() const
{
    return Count()&&Current!=EPage::Lights?std::min(At,Clip.Meals[Selected].PushCount):0;
}

const FPush* FPanel::Push(int Index) const
{
    return Index>=0&&Index<Pushes()?&Clip.Meals[Selected].Pushes[Index]:nullptr;
}

FPoint FPanel::Position() const
{
    if(const auto* P=Push(Pushes()-1))return P->To;
    return Light()?Light()->Origin:FPoint{};
}

const FMeal* FPanel::Meal() const
{
    if(!Count()||Current==EPage::Lights)return nullptr;
    const auto& M=Clip.Meals[Selected];
    return At>M.PushCount?&M:nullptr;
}

int FPanel::Tick() const
{
    if(const auto* M=Meal())return M->Tick;
    if(const auto* P=Push(Pushes()-1))return P->Tick;
    return Light()?Light()->Born:0;
}

int FPanel::Relative() const
{
    const auto* M=Meal();
    if(!M)return -1;
    int Best=-1;
    for(int I=0;I<Clip.Count;++I){
        const auto& R=Clip.Meals[I];
        if(!R.Sea.Same(M->Sea)||R.Tick>=M->Tick||R.Eater.Id==M->Eater.Id)continue;
        if(!R.Eater.Same(M->Parent)&&!R.Parent.Same(M->Eater)&&
           (!M->Parent.Id||!R.Parent.Same(M->Parent)))continue;
        if(Best<0||R.Tick>Clip.Meals[Best].Tick)Best=I;
    }
    return Best;
}

const FMeal* FPanel::RelatedMeal() const
{
    const int Match=Relative();
    return Match<0?nullptr:&Clip.Meals[Match];
}

bool FPanel::Enabled(EKey Key) const
{
    if(Leaving)return false;
    if(Key==EKey::Escape||Key==EKey::End)return true;
    if(!Count())return false;
    const bool Route=Current==EPage::Route,Picker=Current==EPage::Lights;
    switch(Key){
    case EKey::L:return !Picker;
    case EKey::R:return !Route;
    case EKey::One:case EKey::Two:case EKey::Three:case EKey::Four:
        return Picker&&First+int(Key)-int(EKey::One)<Count();
    case EKey::Tab:return Picker?Count()>PageSize:Count()>1;
    case EKey::Left:case EKey::A:return Route&&At>0;
    case EKey::Right:case EKey::M:return Route&&!Meal();
    case EKey::Space:return Route;
    case EKey::C:return Meal()&&Current!=EPage::Copies;
    case EKey::D:return Meal()&&Current!=EPage::Diet;
    case EKey::F:return Meal()&&(Current!=EPage::Family||Relative()>=0);
    default:return false;
    }
}

void FPanel::Handle(EKey Key)
{
    if(!Enabled(Key))return;
    Fraction=0;
    if(Key==EKey::Space){
        if(Meal())At=0;
        Playing=!Playing;
        return;
    }
    Playing=false;
    switch(Key){
    case EKey::Escape:case EKey::End:Close();break;
    case EKey::Left:--At;break;
    case EKey::Right:++At;break;
    case EKey::A:At=0;break;
    case EKey::M:At=Clip.Meals[Selected].PushCount+1;break;
    case EKey::L:
        First=(Selected/PageSize)*PageSize;
        Current=EPage::Lights;
        break;
    case EKey::R:Current=EPage::Route;break;
    case EKey::Tab:
        if(Current==EPage::Lights)First=First+PageSize<Count()?First+PageSize:0;
        else Select((Selected+1)%Count());
        break;
    case EKey::One:case EKey::Two:case EKey::Three:case EKey::Four:
        Select(First+int(Key)-int(EKey::One));
        break;
    case EKey::C:Current=EPage::Copies;break;
    case EKey::D:Current=EPage::Diet;break;
    case EKey::F:
        if(Current==EPage::Family){
            Select(Relative());
            At=Clip.Meals[Selected].PushCount+1;
        }else Current=EPage::Family;
        break;
    default:break;
    }
}

void FPanel::Advance(float Seconds)
{
    if(!Playing||!(Seconds>0&&std::isfinite(Seconds)))return;
    Fraction+=4.*Seconds;
    if(Fraction<1)return;
    // One dated event at a time, even on a long frame. No interpolated
    // light positions or invented observations between events.
    Fraction=std::min(Fraction-1.,.999);
    ++At;
    if(Meal())Playing=false;
}

void FPanel::Close()
{
    Playing=false;
    Leaving=true;
}
}
