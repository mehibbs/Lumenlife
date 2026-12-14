#pragma once
#include "WithinReach.h"
#include <algorithm>

namespace LumeMeals
{
using LumeReach::FSea;
using LumeReach::FLife;
using LumeReach::FPoint;

constexpr int MaxMeals=12,MaxPushes=64,MaxFoods=8;
enum class EKey { None, Left, Right, Space, Tab, A, M, C, D, F, R, L, One, Two, Three, Four, Escape, End };
enum class EPage { Route, Lights, Copies, Diet, Family };
enum class EPattern { Halo, Rim, Plain };

// Labels and patterns are presentation only. Source and profile IDs
// are independent. Fractions are in thousandths of a unit of light.
struct FFood
{
    int Source=0,Profile=0,PartA=0;
    EPattern Pattern=EPattern::Plain;
};
struct FLight
{
    unsigned Seed=0;
    int Era=0,Slot=0,Born=0;
    unsigned Generation=0;
    FFood Food;
    FPoint Origin;
};

// One actual displacement. From is the previous position (Origin for
// the first). A and B can both be zero when shaft pose is unavailable.
struct FPush
{
    int Tick=0,Era=0,Holder=0,Piece=0,Born=0,Revision=0;
    FPoint To,A,B;
};
struct FGain
{
    float Offered=0,Absorbed=0;
    float Lost() const {return Offered-Absorbed;}
};
struct FIntake
{
    FFood Food;
    int Meals=0,Nearby=0; // actual contacts and lights present locally before this contact
    double Absorbed=0; // actual rule 110 energy through this contact
};
struct FDiet
{
    int Count=0; // zero means no verified ledger
    float Range=0; // native radius about the eater for Nearby
    FIntake Lights[MaxFoods]{};
    double Pearls=0,Remains=0,Stolen=0,Lost=0,Received=0,Given=0;
};

// Each recording covers one light from placement to an exact mouth
// contact. Sea.Era is the eater's era. Light.Era is the creation era.
// Positions are in native XY. Eater and Parent are {Id,Birth,Entered}.
struct FMeal
{
    FSea Sea;
    FLight Light;
    int PushCount=0;
    FPush Pushes[MaxPushes]{};
    int Tick=0,Ordinal=1;
    FPoint At,Mouth;
    float Radius=0; // contact radius, including the native seven-unit margin
    FLife Eater,Parent;
    int Units=0,ParentUnits=0; // projected digestive allocation in eighths
    float Before=0,Gross=0,Base=0,Debit=0;
    FFood Other; // comparison profile only, complementary to Light.Food
    FGain Ordinary,Inherited,Swapped,Reversed; // recorded, projected, change food, change allocation
    FDiet Diet; // same life, admission through the selected contact
};
struct FClip
{
    bool Verified=false,Interrupted=false;
    int Count=0;
    FMeal Meals[MaxMeals]{};
    bool Valid() const;
};

class FPanel
{
    FClip Clip;
    EPage Current=EPage::Route;
    int Selected=0,At=0,First=0;
    bool Leaving=false,Playing=false;
    double Fraction=0;
    void Select(int Index);
public:
    float TextScale=1;
    bool Reduced=false;
    bool Open(const FClip& C);
    bool Enabled(EKey Key) const;
    void Handle(EKey Key);
    void Advance(float Seconds);
    void Close();
    bool Active() const {return Clip.Verified&&!Leaving;}
    bool Returning() const {return Leaving;}
    bool Running() const {return Playing;}
    bool Interrupted() const {return Clip.Interrupted;}
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    EPage Page() const {return Current;}
    int Index() const {return Selected;}
    int Count() const {return Active()?Clip.Count:0;}
    int Step() const {return At;}
    int Tick() const;
    int FirstLight() const {return First;}
    const FLight* Choice(int Index) const; // allocation-only picker
    const FLight* Light() const {return Choice(Selected);}
    int Pushes() const;
    const FPush* Push(int Index) const; // zero-based, visible moves only
    FPoint Position() const;
    const FMeal* Meal() const; // hidden until the contact
    int Relative() const; // earlier parent, sibling or child contact, -1 if absent
    const FMeal* RelatedMeal() const;
};
}
