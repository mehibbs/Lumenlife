#include <cassert>
#include <cstdio>
#include "../Source/Lumenlife/LumeScore.h"

int main()
{
    using namespace LumeScore;
    FSequence Director;
    Director.Reset(709);
    assert(Director.Step(4.99,false,false,true,.8f,false)==EAction::Hold);
    assert(Director.Step(.02,false,false,true,.8f,false)==EAction::Start);
    assert(Director.Last==Deep);
    const double Left=Director.Remaining;
    assert(Director.Step(300,false,true,false,.1f,false)==EAction::Hold&&Director.Remaining==Left);
    assert(Director.Step(.1,true,true,false,.1f,false)==EAction::Release);
    assert(Director.Step(20,true,false,false,.1f,false)==EAction::Hold);
    assert(Director.Step(30,false,false,false,.1f,true)==EAction::Hold);
    assert(Director.Step(.1,false,false,false,.1f,false)==EAction::Start);
    assert(Director.Last!=Deep);
    const int Before=Director.Last;
    Director.Next();
    assert(Director.Step(.4,false,false,false,.1f,false)==EAction::Hold);
    assert(Director.Step(.5,false,false,false,.1f,false)==EAction::Start);
    assert(Director.Last!=Before&&Director.Last!=Deep);
    assert(Offset[Satie]+PlayFor[Satie]<Offset[Bach]);
    assert(Offset[Bach]+PlayFor[Bach]<152.164f);

    int Starts=0;
    for(unsigned Seed=70001;Seed<=70064;++Seed){
        FSequence Mixer;
        Mixer.Reset(Seed);
        int Last=-1,Mask=0,At=0;
        for(int J=1;J<=18000;J++){
            const EAction Action=Mixer.Step(.1,false,false,J<1700,(J%1800)/1800.f,false);
            if(Action!=EAction::Start)continue;
            if(Last>=0){
                const double Gap=(J-At)/10.-PlayFor[Last];
                assert(Gap>=19.99&&Gap<=55.21);
            }
            At=J;
            assert(Last!=Mixer.Last);
            Last=Mixer.Last;
            assert(Last>=0&&Last<Count);
            assert(!(Mask&(1<<Last)));
            Mask|=1<<Last;
            if(Mask==(1<<Count)-1)Mask=0;
            ++Starts;
        }
        assert(Mixer.Visits>=14);
    }
    printf("PASS 64 half-hour listening sessions, %d selections, pauses, film priority, rests and phrase boundaries.\n",Starts);
}
