#pragma once

// At 10x a short stall can outlast both the engine's delta limit and
// the presentation cap. Recover that single interval on the live path.
// Never charge a pause, a return from a menu or a long suspension.
struct FLumeFastClock
{
    double Last=0.;

    float Step(double Now,float Frame,bool Fast)
    {
        const double Before=Last;
        Last=Fast?Now:0.;
        const double Gap=Now-Before;
        if(Fast&&Before>0.&&Frame>=.25f&&Gap>.25&&Gap<=2.)return float(Gap);
        return Frame;
    }
};
