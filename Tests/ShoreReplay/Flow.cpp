// Test the archive-only projector and completed tick reader without Unreal.
#include "Standalone.h"
#include "../../Source/Lumenlife/LumeClock.cpp"
#include "../../Source/Lumenlife/LifeLedger.cpp"
#include "../../Source/Lumenlife/LessonMemory.cpp"
#include "../../Source/Lumenlife/SiteMemory.cpp"

struct FShoreStudySession
{
    static void Project(FLumeClock& Clock,const TArray<uint8>& Verified)
    {
        Clock.Active=Verified;
        Clock.At=ll_tick(Verified.GetData());
        Clock.LastTick=INDEX_NONE;
        Clock.Render();
        assert(Clock.Frame.Tick==Clock.Cursor()&&Clock.Frame.Tick==Clock.Present());
        assert(Clock.Frame.Seed==Clock.Sample().seed&&Clock.Frame.Epoch==Clock.Sample().epoch);
        assert(Clock.Frame.Rules==ll_rules(Verified.GetData())&&Clock.Active==Verified);
        assert(Clock.LookAhead.IsEmpty()&&Clock.Rewind.IsEmpty()&&Clock.Ledger.Num()==0);
        assert(!Clock.Next&&Clock.Oldest()==Clock.Frame.Tick);
        assert(!Clock.CanResume()&&!Clock.IsWorkingShore()&&Clock.Export().IsEmpty()&&Clock.Export(true).IsEmpty());
        assert(Clock.Library().IsEmpty()&&!Clock.ResumeLatest());
        Clock.Seek(Clock.Cursor()+1);
        assert(Clock.Active==Verified&&Clock.Frame.Tick==Clock.Cursor());
    }
};

namespace
{
    void ProjectCurrent()
    {
        FLumeClock Player,Projector;
        assert(Player.ResetRules(709,LL_RULE_WORKING_SHORE_V1));
        Player.Seek(40);Player.Render();
        const auto Run=Player.Ledger.RunId();
        TArray<uint8> Before,After,Observed,Plain;
        assert(Player.CopyShore(Before));
        for(uint32 Rule:{LL_RULE_FLOW,LL_RULE_FLOW_CURRENT,LL_RULE_FLOW_UNTOUCHED}){
            assert(!Player.ResetRules(709,Rule)&&!Player.ResetStudy(709,Rule));
        }
        assert(!Projector.ResetStudy(709,LL_RULE_WORKING_SHORE_V2));
        assert(Projector.ResetStudy(709,LL_RULE_FLOW_CURRENT));
        Observed.SetNumZeroed(ll_size());
        assert(ll_init_rules(Observed.GetData(),709,LL_RULE_FLOW_CURRENT));
        TArray<uint8> Map;
        Map.SetNumZeroed(181*118);
        ll_map(Observed.GetData(),Map.GetData());
        assert(Projector.Frame.Height==Map);
        FShoreStudySession::Project(Projector,Observed);
        ll_step(Observed.GetData(),3889);
        Plain=Observed;
        auto Flow=MakeUnique<LLFlowTick>();
        auto Shore=MakeUnique<LLShoreTick>();
        int Moves=0;
        for(int T=3890;T<=3968;++T){
            assert(ll_flow_step(Observed.GetData(),Flow.Get(),Shore.Get()));
            assert(Flow->scope.complete&&Flow->scope.tick==T);
            for(int I=0;I<Flow->count;++I){
                FFlowSample S;
                const auto& P=Flow->move[I];
                assert(FLumeClock::ReadFlowSample(*Flow,*Shore,P.light,S));
                assert(S.Scope.tick==T&&S.Scope.rules==LL_RULE_FLOW_CURRENT&&S.bHasDrift&&S.bHasEndpoint);
                assert(!S.bObstructed&&S.FreeX==S.DriftX&&S.FreeY==S.DriftY&&S.Expiry==P.expires);
                if(!S.bMeal){
                    LLShoreLight Key{};
                    float X=0,Y=0;
                    assert(ll_shore_light(Observed.GetData(),P.light.slot,&Key,&X,&Y)&&SameSingle(Key,P.light));
                    assert(S.EndX==X&&S.EndY==Y);
                }
                ++Moves;
            }
        }
        ll_step(Plain.GetData(),3968-3889);
        assert(Plain==Observed&&!Flow->count&&Moves>0); // zero-current phase
        FShoreStudySession::Project(Projector,Observed);
        assert(!Projector.ResetRules(709,LL_RULE_WILD));
        assert(Player.CopyShore(After)&&Before==After&&Player.Ledger.RunId()==Run&&Player.Cursor()==40);
        assert(!FS::exists(*FPaths::ProjectSavedDir()));
        std::printf("PASS rule 10301 projection through slack water, %d paths, no lookahead, player or save changes\n",Moves);
    }

    void MaskedPair()
    {
        // A naturally occurring obstruction by an untouched reed. This is a
        // playback and identity check, not evidence of screen construction.
        constexpr int First=3891;
        const LLShoreLight Key{52,3473,1};
        FLumeClock Projector;
        TArray<uint8> Actual,Other,Plain,Start;
        auto Flow=MakeUnique<LLFlowTick>();
        auto Shore=MakeUnique<LLShoreTick>();
        Actual.SetNumZeroed(ll_size());
        assert(Projector.ResetStudy(709,LL_RULE_FLOW_UNTOUCHED));
        assert(ll_init_rules(Actual.GetData(),709,LL_RULE_FLOW_UNTOUCHED));
        ll_step(Actual.GetData(),First-1);
        assert(ll_flow_step(Actual.GetData(),Flow.Get(),Shore.Get()));
        FFlowSample Untouched;
        assert(FLumeClock::ReadFlowSample(*Flow,*Shore,Key,Untouched)&&Untouched.Piece==94&&Untouched.bObstructed);
        assert(Untouched.Scope.rules==LL_RULE_FLOW_UNTOUCHED&&Untouched.Kind==LL_FLOW_UNTOUCHED);
        FShoreStudySession::Project(Projector,Actual);
        assert(Projector.ResetStudy(709,LL_RULE_FLOW));
        assert(ll_init_rules(Actual.GetData(),709,LL_RULE_FLOW));
        ll_step(Actual.GetData(),First-1);
        Start=Other=Plain=Actual;
        FShoreStudySession::Project(Projector,Start);
        LLFlowOmit Omit{};
        int Masked=0,Contacts=0;
        bool Ended[2]={},MaskEnded=false;
        for(int T=First;T<=First+LL_SHORE_OUTCOME_TICKS;++T){
            FFlowSample Samples[2];
            for(int Side=0;Side<2;++Side){
                auto& World=Side?Other:Actual;
                LLShoreLight Before{},After{};
                float X=0,Y=0,U=0,V=0;
                if(!Ended[Side])assert(ll_shore_light(World.GetData(),Key.slot,&Before,&X,&Y)&&SameSingle(Before,Key));
                if(Side&&!MaskEnded){
                    assert(ll_flow_masked_step(World.GetData(),&Omit,Flow.Get(),Shore.Get()));
                    if(!Flow->masked)MaskEnded=true;
                    else ++Masked;
                }else assert(ll_flow_step(World.GetData(),Flow.Get(),Shore.Get())&&!Flow->masked);
                assert(Flow->scope.complete&&Flow->scope.tick==T&&Shore->scope.complete);
                if(Ended[Side])continue;
                FFlowSample& S=Samples[Side];
                assert(FLumeClock::ReadFlowSample(*Flow,*Shore,Key,S));
                assert(S.Scope.tick==T&&S.Scope.rules==LL_RULE_FLOW&&S.Scope.seed==709);
                if(S.bHasDrift)assert(S.StartX==X&&S.StartY==Y);
                if(!Side&&S.bObstructed)++Contacts;
                if(T==First&&!Side){
                    assert(S.bObstructed&&S.Kind==LL_FLOW_UNTOUCHED&&!S.bAmbiguous);
                    assert(S.Piece==94&&S.Born==3890&&!S.Revision&&!S.GrabTick);
                    Omit={S.Scope,Key,S.Path.reed,S.Revision,S.GrabTick};
                    auto Wrong=Omit;
                    ++Wrong.scope.seed;
                    assert(!ll_flow_masked_step(Other.GetData(),&Wrong,Flow.Get(),Shore.Get())&&Other==Start);
                }
                const bool Present=ll_shore_light(World.GetData(),Key.slot,&After,&U,&V)&&SameSingle(After,Key);
                if(S.bMeal||S.bExpired){
                    assert(!Present);
                    Ended[Side]=true;
                }else{
                    assert(Present);
                    if(S.bHasEndpoint)assert(S.EndX==U&&S.EndY==V);
                    else assert(!S.bHasDrift&&U==X&&V==Y);
                }
            }
            if(T==First){
                const auto& A=Samples[0];const auto& B=Samples[1];
                assert(Masked==1&&B.bHasDrift&&!B.bObstructed&&B.StartX==A.StartX&&B.StartY==A.StartY);
                assert(A.EndX==Untouched.EndX&&A.EndY==Untouched.EndY);
                assert(B.DriftX==A.FreeX&&B.DriftY==A.FreeY&&(B.DriftX!=A.DriftX||B.DriftY!=A.DriftY));
                assert(!A.bMeal&&!B.bMeal&&!A.bHeldMove&&!B.bHeldMove);
                // Same tick, two different images. Neither may contain a
                // position or observation taken from the next frame.
                for(const auto* Image:{&Actual,&Other,&Actual}){
                    FShoreStudySession::Project(Projector,*Image);
                    const auto& Expected=Image==&Actual?A:B;
                    bool Drawn=false;
                    for(const auto& Food:Projector.Frame.Food)
                        if(Food.Position.X==10*Expected.EndX&&Food.Position.Y==10*Expected.EndY)Drawn=true;
                    assert(Drawn);
                }
                std::printf("709 tick %d light 52/3473/1 reed 94/3890 actual %.8g %.8g masked %.8g %.8g\n",
                    T,A.EndX,A.EndY,B.EndX,B.EndY);
            }
        }
        ll_step(Plain.GetData(),LL_SHORE_OUTCOME_TICKS+1);
        assert(Plain==Actual&&Masked>0&&Masked<=LL_SHORE_OUTCOME_TICKS&&MaskEnded);
        FShoreStudySession::Project(Projector,Other);
        FShoreStudySession::Project(Projector,Start);
        assert(Projector.Frame.Tick==First-1&&!FS::exists(*FPaths::ProjectSavedDir()));
        std::printf("PASS rule 103 actual and masked through %d, %d masked ticks, %d contacts, world %u tide %u\n",
            First+LL_SHORE_OUTCOME_TICKS,Masked,Contacts,ll_hash(Actual.GetData()),ll_tide_hash(Actual.GetData()));
    }

    void Samples()
    {
        // Constructed boundary records. No field result is assumed here.
        auto Flow=MakeUnique<LLFlowTick>();
        auto Shore=MakeUnique<LLShoreTick>();
        const LLShoreLight Key{3,0,1};
        Flow->scope={LL_FLOW_ABI,LL_RULE_FLOW,709,1,64,1};
        Shore->scope={LL_SHORE_ABI,LL_RULE_FLOW,709,1,64,1};
        FFlowSample S;
        auto Read=[&](){return FLumeClock::ReadFlowSample(*Flow,*Shore,Key,S);};
        auto Reject=[&](){
            S.bMeal=S.bObstructed=S.bHasEndpoint=true;
            assert(!Read()&&!S.Scope.complete&&!S.bMeal&&!S.bObstructed&&!S.bHasEndpoint);
        };
        for(uint32 Rule:{LL_RULE_WORKING_SHORE_V1,LL_RULE_FOOTING,LL_RULE_FOOTING_FLOW}){
            Flow->scope.rules=Shore->scope.rules=Rule;
            Reject();
        }
        Flow->scope.rules=Shore->scope.rules=LL_RULE_FLOW;
        assert(Read()&&!S.bHasDrift&&!S.bHasEndpoint&&!S.bExpired);
        Flow->count=Flow->shallow=Flow->singles=1;
        LLFlowPath& P=Flow->move[0];
        P.light=Key;P.expires=87*16;
        P.x0=500;P.y0=P.freeY=P.y1=600;
        P.freeX=P.x1=500.125f;
        assert(Read()&&S.bHasDrift&&S.EndX==P.freeX&&!S.bObstructed);
        P.reed={4,16};P.grabTick=40;P.revision=1;P.kind=LL_FLOW_PLACED;
        P.placed=50;P.maker=7;P.contenders=1;P.pose={501,600,1.5f};
        P.half=16;P.width=8;P.wet=.8f;P.wear=.2f;P.radius=1;
        P.contactX=501;P.contactY=600;P.fraction=.5f;P.x1=500.0625f;
        Flow->reeds=1;Flow->contacts=1;
        assert(Read()&&S.bObstructed&&S.Piece==4&&S.Born==16&&S.GrabTick==40&&S.Revision==1);
        assert(!S.bAmbiguous&&S.EndX==P.x1&&S.Path.maker==7&&S.Path.placed==50);
        P.limit=LL_FLOW_JAM;P.x1=P.x0;
        assert(Read()&&S.bHasDrift&&S.bHasEndpoint&&S.bAmbiguous&&S.StartX==S.EndX&&S.Limit==LL_FLOW_JAM);
        P.limit=LL_FLOW_CLEAR;P.x1=500.0625f;P.contenders=2;
        Shore->meals=1;Shore->meal[0]={Key,12,P.x1,P.y1,0};
        assert(Read()&&S.bMeal&&S.Eater==12&&!S.Absorbed&&S.bAmbiguous);
        P.contenders=1;
        Shore->meal[0].absorbed=8;
        assert(Read()&&S.bMeal&&!S.bAmbiguous&&S.Absorbed==8);
        auto& H=Shore->haul[0];
        H.reed=P.reed;H.holder=21;H.pair=1;H.release=LL_SHORE_HELD;H.revision=P.revision;
        Shore->hauls=1;
        assert(Read()&&S.bRegripped&&S.bMeal&&!S.bAmbiguous); // feeding came first
        auto& E=Shore->effect[0];
        E.light=Key;E.reed=H.reed;E.holder=H.holder;E.pair=H.pair;E.revision=H.revision;E.contenders=1;
        E.fromX=P.x1;E.fromY=E.toY=P.y1;E.toX=P.x1+2;
        Shore->effects=1;
        Reject(); // one light cannot be eaten and swept
        Shore->meals=0;
        assert(Read()&&S.bRegripped&&S.bHeldMove&&S.bAmbiguous&&S.EndX==E.toX&&S.DriftX==E.fromX);
        E.toX+=.125f;Reject();E.toX-=.125f;
        H.pair=2;Reject();H.pair=1;
        E.fromX+=.01f;Reject();
        Shore->effects=Shore->hauls=0;
        P.freeX=500.25f;Reject();P.freeX=500.125f;
        P.x1=500.15f;Reject();P.x1=500.0625f;
        P.grabTick=65;Reject();P.grabTick=40;
        P.placed=65;Reject();P.placed=50;
        ++P.light.generation;Reject();P.light=Key;
        ++P.light.born;Reject();P.light=Key;
        ++P.expires;Reject();--P.expires;
        ++Shore->scope.epoch;Reject();--Shore->scope.epoch;
        ++Shore->scope.tick;Reject();--Shore->scope.tick;
        Shore->scope.complete=0;Reject();Shore->scope.complete=1;
        Flow->scope.complete=2;Reject();Flow->scope.complete=1;
        Flow->count=LL_FLOW_LIGHTS+1;Reject();
        Flow->count=Flow->contacts=0;
        Shore->meals=1;
        assert(Read()&&S.bMeal&&!S.bHasDrift&&S.bHasEndpoint&&S.EndX==Shore->meal[0].x);
        Shore->meals=0;
        Flow->scope.tick=Shore->scope.tick=P.expires-1;
        assert(Read()&&!S.bExpired&&!S.bMeal&&!S.bHasEndpoint);
        Flow->scope.tick=Shore->scope.tick=P.expires;
        assert(Read()&&S.bExpired&&!S.bMeal&&!S.bHasEndpoint);
        ++Flow->scope.tick;++Shore->scope.tick;Reject();
        std::printf("PASS synthetic current, stall, obstruction, regrip, meal, expiry, identity and motion bounds, %zu bytes/sample\n",sizeof S);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    FCommandLine::Flags="-LumeProof";
    ProjectCurrent();
    MaskedPair();
    Samples();
}
