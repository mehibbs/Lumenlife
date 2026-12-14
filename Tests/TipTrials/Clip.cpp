#include "TipView.h"
#include "../../Source/Lumenlife/TipTrials.inl"
#include <cassert>
#include <cstdio>

int main(){
    using namespace LumeTips;
    FClip c;
    c.BirthCount=1;
    c.Births[0].Through=30;
    assert(!LumeTipTrials::Read(c,{})&&!c.TurnCount);
    const std::array<unsigned,4> run={1,2,3,4};
    assert(LumeTipTrials::Read(c,run)&&c.TurnCount==2&&!c.Verified);
    assert(c.BirthCount==1&&c.Births[0].Through==30&&!c.Interrupted);
    c.BirthCount=0;
    c.Verified=true;
    FPanel panel;
    assert(c.Valid()&&panel.Open(c));
    for(int k=0;k<2;k++){
        const FTurn& t=c.Turns[k];
        assert(t.Sea.Run==run&&t.Sea.Rules==110&&t.Sea.Seed==71038&&t.Sea.Era==1);
        assert(!t.Constructed&&t.HasHalf&&t.Steps==16&&t.Born==3852&&!t.Revision);
        assert(t.Actor.Id==(k?49:46)&&t.Actor.Birth==(k?3866:2263)&&t.Tick==(k?3873:3854));
        assert(t.Spread==(k?4:2)&&t.Piece==(k?54:76)&&panel.Index()==k);
        for(int i=0;i<=16;i++){
            if(i)panel.Handle(EKey::Right);
            assert(panel.Step()==i);
            for(int arm=0;arm<4;arm++){
                const auto key=EArm(arm);
                const FPose& p=*panel.Pose(key);
                const int held=k&&i>12?12:i;
                assert(panel.Held(key)==held&&panel.Passed(key)==(!k&&i==16&&key!=EArm::Half));
                assert(p.Primary==(i&&i==held?(key==EArm::Single?1:2):0));
                assert(p.Second==(i&&i==held&&key==EArm::Split));
                assert(p.Cost==t.Frame[0][i].Cost&&p.Centre.Same(t.Frame[0][i].Centre));
                if(k&&i>13){
                    const FPose& stop=t.Frame[arm][13];
                    assert(stop.Cost==p.Cost&&p.A.Same(stop.A)&&p.B.Same(stop.B));
                }
            }
        }
        panel.Handle(EKey::Tab);
    }
    std::puts("PASS two recorded turns, 136 verified frames including a release on step 13");
}
