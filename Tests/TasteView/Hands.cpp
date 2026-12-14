#include "../GrowthView/Primitives.h"
#include "LumenCore.h"
#include "LumeBlueprint.h"
#include "LumeFrame.h"
#include "WithinReachGrip.h"
#include "Arm.inl"

// The rule 112 line may diverge after the first meal. Locate a held
// reed on that actual path rather than borrowing a rule 110 serial.
static void Hands(unsigned Rule)
{
    World Data(ll_size());
    assert(ll_init_rules(Data.data(),71038,Rule));
    ll_step(Data.data(),1002);
    const auto Verify=[&](int Id,bool Loaded){
        const World Original=Data;
        LLBlueprintBody Native{};
        assert(ll_blueprint_body(Data.data(),Id,&Native)&&Native.scope.rules==Rule);
        for(float Fraction:{0.f,.25f,.5f,.75f}){
            auto Frame=FrameFor(Data,Id,Fraction);
            const auto& Grip=Frame.Bodies.front().ShoreGrip;
            const auto Hand=Project(Frame);
            assert(Hand.Valid&&Hand.Loaded==Loaded);
            if(!Fraction){
                Near(Hand.X,10.*(Loaded?Grip.loadedX:Native.targetX));
                Near(Hand.Y,10.*(Loaded?Grip.loadedY:Native.targetY));
            }
            Render(Frame); // actual constructor and both tips at all three detail levels
            Frame.Bodies.front().ShoreBody.scope.rules=Rule==LL_RULE_TASTE?LL_RULE_BLUEPRINT:LL_RULE_TASTE;
            assert(!Project(Frame).Valid);
        }
        assert(Original==Data);
        std::printf("PASS sea 71038 rule %u tick %d #%d %s hand, four samples x three detail levels\n",
            Rule,ll_tick(Data.data()),Id,Loaded?"held":"free");
    };
    Verify(32,false);
    ll_step(Data.data(),3852-ll_tick(Data.data()));
    auto Picture=std::make_unique<LLPicture>();
    for(int Tick=3852;Tick<=4100;++Tick){
        ll_view(Data.data(),Picture.get());
        for(int I=0;I<Picture->count;++I){
            const auto& Actor=Picture->actors[I];
            if(Actor.holding){
                Verify(Actor.id,true);
                return;
            }
        }
        ll_step(Data.data(),1);
    }
    assert(false);
}

int main()
{
    Hands(LL_RULE_BLUEPRINT);
    Hands(LL_RULE_TASTE);
}
