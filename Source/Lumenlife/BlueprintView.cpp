#include "BlueprintView.h"
#if UE_BUILD_SHIPPING
#line 4 "BlueprintView.cpp"
#endif
#include "../../Bridge/Core/growth.h"

namespace LumeBlueprint
{
namespace
{
double Distance(FPoint A,FPoint B)
{
    return std::hypot(A.X-double(B.X),A.Y-double(B.Y));
}

bool OnShaft(FPoint A,FPoint B,FPoint P)
{
    const double X=B.X-double(A.X),Y=B.Y-double(A.Y);
    const double Length=X*X+Y*Y;
    if(!(Length>0))return false;
    const double T=std::clamp(((P.X-A.X)*X+(P.Y-A.Y)*Y)/Length,0.,1.);
    return std::hypot(P.X-A.X-T*X,P.Y-A.Y-T*Y)<.001;
}

bool ValidBirth(const FClip& C,int Index)
{
    const auto& B=C.Instructions[Index];
    const auto& M=C.Family.Members[Index];
    if(B.version!=LL_BLUEPRINT_ABI||B.rules!=C.Sea.Rules||B.seed!=C.Sea.Seed||B.epoch!=C.Sea.Era||
       B.id!=M.Id||B.birth!=M.Birth||B.parent!=M.Parent||B.applied!=B.units||
       B.inherited< -LL_BLUEPRINT_LIMIT||B.inherited>LL_BLUEPRINT_LIMIT||
       !(C.Pace[Index]>=0&&C.Pace[Index]<=1)||!M.HasBody||M.Pairs<2||
       !(M.Reach>=.03f&&M.Reach<=.97f&&M.Power>=.03f&&M.Power<=.97f))return false;
    if(!M.Parent)return B.operation==LL_BLUEPRINT_FOUNDER&&B.origin==M.Id&&!B.parentOrigin&&
        !B.inherited&&!B.units&&!B.delta&&!B.mutationKey;
    if(B.parentOrigin<1||B.parentOrigin>B.parent)return false;
    if(Index+1<C.Family.Count){
        const auto& Parent=C.Instructions[Index+1];
        if(B.inherited!=Parent.units||B.parentOrigin!=Parent.origin)return false;
    }
    // The supplied key is the birth draw. Show the realised change after
    // reflection, including when the proposed step went beyond a bound.
    const unsigned Draw=B.mutationKey&15u;
    const int Delta=Draw==0?-1:Draw==1?1:0;
    const int Proposed=B.inherited+Delta;
    return B.delta==Delta&&B.operation==(Delta?LL_BLUEPRINT_CHANGE:LL_BLUEPRINT_COPY)&&
        B.origin==(Delta?B.id:B.parentOrigin)&&
        B.units==(std::abs(Proposed)>LL_BLUEPRINT_LIMIT?B.inherited-Delta:Proposed);
}

float InstructionValue(int Units){return float(Units)/float(LL_BLUEPRINT_DENOMINATOR);}
int ComparisonUnits(int Actual){return Actual?0:LL_BLUEPRINT_LIMIT;}

FHandShape Develop(const LumeBodies::FMember& M,float Pace,float Stage,int Units,float Reach)
{
    const float Hip=.49f+.105f*Pace,Radius=M.Radius(Stage);
    LLGrowthTip Tip{};
    if(!ll_growth_tip(0,0,1,0,Radius,Hip,Reach,Stage,InstructionValue(Units),&Tip))return {};
    return {Stage,Radius,Radius*Hip,Tip.targetX,Tip.extension,Tip.pickupRadius,Units};
}

bool ValidTest(const FTest& T,const FClip& C,int Index,int Tick,bool Growth,bool Attempt)
{
    if(T.Copy.Result==EResult::Unknown)return !T.Donor&&T.Original.Result==EResult::Unknown;
    if(!T.Shoulder.Finite()||!T.A.Finite()||!T.B.Finite()||(!Attempt&&T.Original.Result!=EResult::SameReed))return false;
    const auto& Child=C.Family.Members[Index];
    const bool Endless=C.Sea.Rules==LL_RULE_BLUEPRINT;
    const int Units=Endless?C.Instructions[Index].units:0;
    if(!Growth){
        const auto* Parent=Index+1<C.Family.Count?&C.Family.Members[Index+1]:nullptr;
        if(T.Change!=EChange::Reach||!Parent||T.Donor!=Parent->Id||T.Donor!=Child.Parent||
           !Child.HasBody||!Parent->HasBody||T.From!=Child.Reach||T.To!=Parent->Reach)return false;
    }else if(T.Change!=EChange::Growth||T.Donor||T.From!=InstructionValue(Units)||
             (Endless?T.To!=InstructionValue(ComparisonUnits(Units)):!(std::abs(T.To)<=.125f)))return false;
    for(const auto* Trial:{&T.Original,&T.Copy}){
        if(!Trial->Hand.Finite()||!Trial->Nearest.Finite()||!OnShaft(T.A,T.B,Trial->Nearest)||
           !(Trial->Radius>0&&std::isfinite(Trial->Radius))||!std::isfinite(Trial->Gap)||
           Trial->Result<EResult::SameReed||Trial->Result>EResult::OtherReed||
           (Trial->Result==EResult::SameReed&&Trial->Gap>0)||
           (Trial->Result==EResult::Miss&&Trial->Gap<0)||
           std::abs(Distance(Trial->Hand,Trial->Nearest)-Trial->Radius-Trial->Gap)>.001)return false;
        if(Endless){
            const bool Changed=Trial==&T.Copy;
            const float Stage=std::min(1.f,float(Tick-Child.Birth)/Child.Maturity());
            const auto Shape=Develop(Child,C.Pace[Index],Stage,
                Growth&&Changed?ComparisonUnits(Units):Units,!Growth&&Changed?T.To:Child.Reach);
            if(std::abs(Trial->Radius-Shape.PickupRadius)>.0001f)return false;
        }
    }
    // The native winner and the strict comparison are authoritative. Never
    // reclassify a just-touching tip from rounded screen coordinates.
    return true;
}
}

bool FClip::Valid() const
{
    if(Sea.Rules==LL_RULE_BLUEPRINT_MARKER||Sea.Rules==LL_RULE_BLUEPRINT_FIXED)return false;
    if(!Verified||!Sea.Same(Sea)||First<0||Through<First||Through>2000000000||
       (Initial&&(Initial<First||Initial>Through))||LostAt<0||LostAt>Through||
       Family.Count<0||Family.Count>3)return false;
    if(Family.Count&&(Family.Tick!=Through||Family.Seed!=Sea.Seed||
       Family.Rules!=Sea.Rules||Family.Era!=Sea.Era))return false;
    if(LostAt&&(!Family.Count||!Family.Members[0].Death||Family.Members[0].Death>LostAt))return false;
    if(!Family.Count&&(Attempts[0].Tick||Attempts[1].Tick))return false;
    for(int I=0;I<3;++I){
        const auto& M=Family.Members[I];
        if((Sea.Rules!=LL_RULE_BLUEPRINT||I>=Family.Count)&&Instructions[I].version)return false;
        if(I>=Family.Count){
            if(M.Id||Grips[I][0].Tick||Grips[I][1].Tick)return false;
            continue;
        }
        if(M.Id<1||M.Gen<1||M.Entered<0||M.Entered>Through||M.Birth< -24*16||M.Birth>M.Entered||
           M.Parent<0||M.Parent>=M.Id||(M.Parent&&M.Entered!=M.Birth)||
           (M.Death&&(M.Death<=M.Entered||M.Death>Through))||M.Pairs<1||M.Pairs>LL_SHORE_PAIRS||
           !(M.Size>=0&&M.Size<=1)||(M.HasBody&&!(M.Reach>=0&&M.Reach<=1&&M.Power>=0&&M.Power<=1)))return false;
        if(Sea.Rules==LL_RULE_BLUEPRINT&&!ValidBirth(*this,I))return false;
        if(I){
            const auto& Child=Family.Members[I-1];
            if(Child.Parent!=M.Id||M.Id>=Child.Id||M.Gen!=Child.Gen-1||
               M.Entered>Child.Birth||(M.Death&&M.Death<=Child.Birth))return false;
        }
        for(int Slot=0;Slot<(I?2:4);++Slot){
            const int Age=Slot%2;
            const bool Attempt=Slot>=2;
            const auto& G=Attempt?Attempts[Age]:Grips[I][Age];
            if(!G.Tick)continue;
            if(G.Tick<First||G.Tick>Through||G.Tick<M.Entered||(M.Parent&&G.Tick==M.Entered)||
               (M.Death&&G.Tick>=M.Death)||(G.Tick-M.Birth>=M.Maturity())!=bool(Age)||
               G.Piece<1||G.Piece>MAT_MAX||G.Born<0||G.Born>G.Tick||G.Revision<0||
               G.Pair<1||G.Pair>M.Pairs||G.Tip!=1||
               ((Sea.Rules==LL_RULE_WORKING_SHORE_V1||Sea.Rules==LL_RULE_BLUEPRINT)&&G.Pair!=1)||
               (G.Released&&(G.Released<=G.Tick||G.Released>Through||(M.Death&&G.Released>M.Death)))||
               (G.Cause&&(!G.Released||G.Cause<LL_SHORE_RELEASE_GRIP||G.Cause>LL_SHORE_RELEASE_DISABLED))||
               !std::isfinite(G.Grasp)||!std::isfinite(G.Carry)||
               (G.Pressure!=-2&&!(G.Pressure>=-1&&G.Pressure<=1)))return false;
            if(Attempt&&(G.Released||G.Cause||G.Carry>0||Grips[I][Age].Tick==G.Tick||
               (!G.Test.Donor&&G.Growth.Copy.Result==EResult::Unknown)))return false;
            if(!ValidTest(G.Test,*this,I,G.Tick,false,Attempt)||!ValidTest(G.Growth,*this,I,G.Tick,true,Attempt))return false;
            if(G.Test.Donor&&G.Growth.Copy.Result!=EResult::Unknown&&
               (!G.Test.A.Same(G.Growth.A)||!G.Test.B.Same(G.Growth.B)||
                !G.Test.Shoulder.Same(G.Growth.Shoulder)||
                !G.Test.Original.Hand.Same(G.Growth.Original.Hand)||
                !G.Test.Original.Nearest.Same(G.Growth.Original.Nearest)||
                G.Test.Original.Result!=G.Growth.Original.Result||
                G.Test.Original.Radius!=G.Growth.Original.Radius||G.Test.Original.Gap!=G.Growth.Original.Gap))return false;
        }
        const auto& Young=Grips[I][0];
        if(Young.Released&&Grips[I][1].Tick&&Young.Released>=Grips[I][1].Tick)return false;
    }
    return !Family.Count||!Initial||Initial>=Family.Members[0].Entered;
}

bool FPanel::Open(const FClip& C)
{
    if(Active()||Leaving||!C.Valid())return false;
    Clip=C;
    Seek(C.Initial?C.Initial:C.Through);
    FamilyPage=!C.Archived||!NeedsFrame();
    return true;
}

void FPanel::Close()
{
    Leaving=true;Playing=false;Copy=EKey::None;Pose={};
}

int FPanel::Start() const
{
    return std::max(Clip.First,Clip.Family.Members[Selected].Entered);
}

int FPanel::Last() const
{
    const int Death=Clip.Family.Members[Selected].Death;
    return Death?Death-1:Clip.Through;
}

void FPanel::Seek(int Tick)
{
    At=Tick;Pose={};Copy=EKey::None;Unavailable=EKey::None;
}

bool FPanel::NeedsFrame() const
{
    return Active()&&!Leaving&&!Clip.RecordOnly&&Id()>0&&At>=Start()&&At<=Last();
}

LumeBodies::FLine FPanel::Family() const
{
    LumeBodies::FLine Result;
    if(!Active()||Leaving)return Result;
    Result.Seed=Clip.Sea.Seed;Result.Rules=Clip.Sea.Rules;Result.Tick=At;Result.Era=Clip.Sea.Era;
    Result.MissingParent=Clip.Family.MissingParent;
    for(int I=Selected;I<Clip.Family.Count;++I){
        auto M=Clip.Family.Members[I];
        if(M.Entered>At)continue;
        if(M.Death>At)M.Death=0;
        M.AgeTicks=(M.Death?M.Death-1:At)-M.Birth;
        Result.Members[Result.Count++]=M;
    }
    return Result;
}

LLBlueprintBirth FPanel::Instruction(int Member) const
{
    if(!Active()||Leaving||!Endless()||Member<0||Member>=Clip.Family.Count-Selected||
       Clip.Family.Members[Selected+Member].Entered>At)return {};
    return Clip.Instructions[Selected+Member];
}

FHandShape FPanel::Shape(int Member,bool Matched,EKey Swap) const
{
    const auto B=Instruction(Member);
    if(!B.version)return {};
    const auto Line=Family();
    const auto& M=Line.Members[Member];
    if(Swap==EKey::C&&Member+1>=Line.Count)return {};
    return Develop(M,Clip.Pace[Selected+Member],Line.Stage(Member,Matched),
        Swap==EKey::G?ComparisonUnits(B.units):B.units,Swap==EKey::C?Line.Members[Member+1].Reach:M.Reach);
}

int FPanel::Observed(int Member,bool Adult) const
{
    if(!Active()||Leaving||Member<0||Member>=Clip.Family.Count-Selected)return 0;
    const int Date=Clip.Grips[Selected+Member][Adult].Tick;
    return Date<=At?Date:0;
}

FGrip FPanel::Grip() const
{
    if(!Active()||Leaving)return {};
    for(auto G:Clip.Grips[Selected]){
        if(!G.Tick||G.Tick>At)continue;
        if(G.Released==At)return G;
        if(!HasFrame()||Pose.Since!=G.Tick||Pose.Piece!=G.Piece||Pose.Born!=G.Born||
           Pose.Revision!=G.Revision||Pose.Pair!=G.Pair)continue;
        if(G.Released>At){G.Released=0;G.Cause=0;}
        return G;
    }
    return {};
}

FGrip FPanel::Attempt() const
{
    if(!HasFrame()||Pose.Piece||Selected)return {};
    for(const auto& G:Clip.Attempts)if(G.Tick&&G.Tick==At)return G;
    return {};
}

FGrip FPanel::Measurement() const
{
    if(!HasFrame())return {};
    const auto G=Pose.Piece?Grip():Attempt();
    return G.Tick==At?G:FGrip{};
}

bool FPanel::Enabled(EKey Key) const
{
    if(Leaving)return false;
    if(Key==EKey::Escape||Key==EKey::End)return true;
    if(Key==EKey::I)return Active()&&FamilyPage&&Archived();
    if(!Active()||!Id())return false;
    const bool Replay=!Clip.RecordOnly&&Start()<=Last();
    switch(Key){
    case EKey::One:case EKey::Two:case EKey::Three:
        return FamilyPage&&Selected+int(Key)-int(EKey::One)<Clip.Family.Count;
    case EKey::Tab:return Selected!=0;
    case EKey::B:return !FamilyPage||Replay;
    case EKey::M:return FamilyPage;
    case EKey::J:case EKey::A:return Replay;
    case EKey::Left:return !FamilyPage&&Replay&&At>Start();
    case EKey::Right:return !FamilyPage&&Replay&&At<Last();
    case EKey::Space:return !FamilyPage&&Replay&&Start()<Last()&&(Playing||At<Last());
    case EKey::R:return !FamilyPage&&HasFrame()&&Grip().Tick>0&&Piece()!=0;
    case EKey::V:return !FamilyPage&&HasFrame();
    case EKey::C:return !FamilyPage&&(Measurement().Test.Donor>0||
        (Endless()&&HasFrame()&&!Measurement().Tick&&Selected+1<Clip.Family.Count));
    case EKey::G:return (Endless()&&(FamilyPage||HasFrame()))||
        (!FamilyPage&&Measurement().Growth.Copy.Result!=EResult::Unknown);
    default:return false;
    }
}

void FPanel::Handle(EKey Key)
{
    if(!Enabled(Key)||Key==EKey::I)return; // the host owns the separate inheritance recording
    Unavailable=EKey::None;
    if(Key!=EKey::Space&&Key!=EKey::V)Playing=false;
    Fraction=0;
    switch(Key){
    case EKey::Escape:case EKey::End:Close();break;
    case EKey::Left:case EKey::Right:Seek(At+(Key==EKey::Left?-1:1));break;
    case EKey::Space:Copy=EKey::None;Playing=!Playing;break;
    case EKey::J:case EKey::A:{
        const int Target=Clip.Grips[Selected][Key==EKey::A].Tick;
        if(!Target){Seek(Clip.Through);Unavailable=Key;FamilyPage=true;break;}
        FamilyPage=false;Seek(Target);break;
    }
    case EKey::R:{
        for(const auto& G:Clip.Grips[Selected])if(G.Tick==Pose.Since){
            if(!G.Released){Seek(Clip.Through);Unavailable=Key;break;}
            Seek(G.Released);break;
        }
        break;
    }
    case EKey::B:
        FamilyPage=!FamilyPage;Copy=EKey::None;
        if(!FamilyPage&&At>Last())Seek(Last());
        break;
    case EKey::M:Modelling=!Modelling;break;
    case EKey::C:case EKey::G:Copy=Copy==Key?EKey::None:Key;break;
    case EKey::V:Above=!Above;break;
    case EKey::One:case EKey::Two:case EKey::Three:{
        Selected+=int(Key)-int(EKey::One);
        const auto& Grips=Clip.Grips[Selected];
        const int Event=Grips[1].Tick&&Grips[1].Tick<=At?Grips[1].Tick:Grips[0].Tick;
        Seek(!Clip.RecordOnly&&Event&&Event<=At?Event:At);
        FamilyPage=!NeedsFrame();break;
    }
    case EKey::Tab:Selected=0;FamilyPage=true;Seek(Clip.Through);break;
    default:break;
    }
}

void FPanel::Advance(float Seconds)
{
    if(!Playing||!(Seconds>0&&std::isfinite(Seconds)))return;
    Fraction=std::min(double(Last()-At),Fraction+Seconds*4.); // quarter speed
    while(Fraction>=1){
        Seek(At+1);--Fraction;
        for(const auto& G:Clip.Grips[Selected])if(G.Tick==At||G.Released==At)Playing=false;
        if(At==Last())Playing=false;
        if(!Playing){Fraction=0;break;}
    }
}

namespace
{
// The native grasp uses the simulation's short sine approximation. A
// mathematical unit vector would move a loaded hand off its recorded axis.
float ShaftSine(float X)
{
    if(X>3.14159265f)X-=6.28318531f;
    if(X< -3.14159265f)X+=6.28318531f;
    const float Y=1.27323954f*X-.405284735f*X*std::abs(X);
    return Y*(.775f+.225f*std::abs(Y));
}
}

bool FPanel::Present(const FSea& Source,const FLumeFrame& Scene)
{
    Pose={};
    if(!NeedsFrame()||!Clip.Sea.Same(Source)||Scene.Tick!=At||Scene.Time*float(LL_SHORE_HZ)!=float(At)||
       Scene.Seed!=Source.Seed||Scene.Epoch!=Source.Era||Scene.Rules!=Source.Rules)return false;
    const auto* B=Scene.Get(Id());
    const auto& M=Clip.Family.Members[Selected];
    if(!B||!B->bHasShoreBody||B->Birth!=M.Birth||B->Parent!=M.Parent||B->Generation!=M.Gen||
       B->Pairs!=M.Pairs||B->Traits[2]!=M.Size||!(B->Traits[0]>=0&&B->Traits[0]<=1)||
       (M.HasBody&&(B->Reach!=M.Reach||B->Power!=M.Power)))return false;
    const auto& Body=B->ShoreBody;
    const auto& S=Body.scope;
    const auto& G=Body.grip;
    if(!S.complete||S.version!=LL_SHORE_BODY_ABI||S.seed!=Source.Seed||S.tick!=At||
       S.epoch!=Source.Era||S.rules!=Source.Rules||Body.birth.version!=LL_SHORE_BODY_ABI||
       Body.birth.reach!=B->Reach||Body.birth.power!=B->Power||G.id!=Id()||G.birth!=B->Birth||
       G.pairs!=B->Pairs||G.reed.slot!=B->Holding||G.boundPair<0||G.boundPair>G.pairs||
       ((Source.Rules==LL_RULE_WORKING_SHORE_V1||Endless())&&G.boundPair!=1)||
       bool(G.boundPair)!=B->bHasShoreGrip||bool(G.activePair)!=bool(B->Holding)||
       G.id!=B->ShoreGrip.id||G.birth!=B->ShoreGrip.birth||G.pairs!=B->ShoreGrip.pairs||
       G.boundPair!=B->ShoreGrip.boundPair||G.activePair!=B->ShoreGrip.activePair||
       G.reed.slot!=B->ShoreGrip.reed.slot||G.reed.born!=B->ShoreGrip.reed.born||
       (B->Holding&&G.activePair!=G.boundPair)||G.handX!=B->ShoreGrip.handX||G.handY!=B->ShoreGrip.handY||
       G.loadedX!=B->ShoreGrip.loadedX||G.loadedY!=B->ShoreGrip.loadedY||
       !(Body.radius>0&&Body.radius<=17&&Body.x>=0&&Body.x<=1800&&Body.y>=0&&Body.y<=1170)||
       B->Radius!=10*Body.radius||B->Angle!=Body.angle||!std::isfinite(Body.angle)||
       B->Position.X!=10*Body.x||B->Position.Y!=10*Body.y||!std::isfinite(B->Position.Z))return false;

    FPose P;
    P.Centre={Body.x,Body.y};P.Heading=Body.angle;P.Radius=Body.radius;
    P.Bound=G.boundPair>0;P.Pair=G.boundPair;P.Piece=B->Holding;
    P.Target={G.handX,G.handY};
    P.Hand=P.Piece?FPoint{G.loadedX,G.loadedY}:P.Target;
    if(!P.Target.Finite()||!P.Hand.Finite())return false;
    const float Station=P.Pair&&G.pairs>1?1.f-2.f*(P.Pair-1)/(G.pairs-1):1.f;
    const float Hip=Body.radius*(.49f+.105f*B->Traits[0])*Station;
    P.Shoulder={Body.x+Hip*ShaftSine(Body.angle+1.5707963f),Body.y+Hip*ShaftSine(Body.angle)};
    if(Endless()){
        const auto Actual=Shape(0,false);
        const FPoint Expected{Body.x+Actual.Target*ShaftSine(Body.angle+1.5707963f),
                              Body.y+Actual.Target*ShaftSine(Body.angle)};
        if(Clip.Pace[Selected]!=B->Traits[0]||std::abs(Actual.Radius-Body.radius)>.0001f||
           std::abs(Actual.Stage-Body.growth)>.00001f||Distance(P.Target,Expected)>.001)return false;
    }
    P.BodyZ=B->Position.Z*.1+.4*P.Radius;
    const auto Height=[&](FPoint Pt){return .1*Scene.Surface(10.*Pt.X,10.*Pt.Y)+.34*P.Radius;};
    P.HandZ=P.Bound?Height(P.Hand):P.BodyZ;
    const FGrip* Loose=nullptr;
    if(!Selected)for(const auto& Free:Clip.Attempts)if(Free.Tick&&Free.Tick==At)Loose=&Free;
    if(P.Piece||Loose){
        const int Slot=Loose?Loose->Piece:P.Piece;
        if(Slot<1||Slot>Scene.Fronds.Num())return false;
        const auto& R=Scene.Fronds[Slot-1];
        if(R.Id!=Slot||R.Revision<0||R.Born<0||R.Born>At||
           !(R.Half>=140&&R.Half<=270&&R.Width>=60&&R.Width<=100&&std::abs(R.GrabOffset)<=R.Half)||
           !std::isfinite(R.Angle)||!std::isfinite(R.Position.X)||!std::isfinite(R.Position.Y))return false;
        if(Loose){
            if(P.Piece||R.Owner==Id()||R.Born!=Loose->Born||R.Revision!=Loose->Revision||P.Pair!=Loose->Pair)return false;
        }else{
            if(R.Owner!=Id()||R.Born!=G.reed.born||R.Born>R.HeldSince||R.HeldSince<M.Entered||
               R.HeldSince>At||R.GrabOffset!=10*G.grabOffset)return false;
            P.Since=R.HeldSince;P.Revision=R.Revision;P.Born=R.Born;
        }
        P.Width=R.Width*.1f;
        const float C=ShaftSine(R.Angle+1.5707963f),D=ShaftSine(R.Angle);
        const auto Along=[&](float U){
            return FPoint{float(R.Position.X*.1)+C*U,float(R.Position.Y*.1)+D*U};
        };
        P.A=Along(-.1f*R.Half);P.B=Along(.1f*R.Half);
        if(P.Piece&&(Distance(P.Hand,Along(G.grabOffset))>.001||!OnShaft(P.A,P.B,P.Hand)))return false;
        P.AZ=Height(P.A);P.BZ=Height(P.B);
    }
    if(!std::isfinite(P.HandZ+P.AZ+P.BZ))return false;
    for(const auto& Event:Clip.Grips[Selected]){
        if(!Event.Tick||Event.Tick>At)continue;
        if(Event.Tick==At||(Event.Released&&At<Event.Released)||P.Since==Event.Tick){
            if(P.Piece!=Event.Piece||P.Born!=Event.Born||P.Revision!=Event.Revision||
               P.Pair!=Event.Pair||P.Since!=Event.Tick||(Event.Released&&At>=Event.Released))return false;
        }
    }
    Pose=P;
    return true;
}

// Pin the midpoint of the two shoulders in the unoccluded part of the
// picture. Aim and distance use native units, as expected by DrawStudy.
FShot FPanel::Camera(double Aspect) const
{
    if(!HasFrame()||Leaving||!(Aspect>0&&std::isfinite(Aspect)))return {};
    FShot Shot;
    Shot.Heading=Reduced?-1.5707963267948966:Pose.Heading-1.5707963267948966;
    Shot.Altitude=Above?1.4:.48;
    Shot.Fov=.92;
    const double C=std::cos(Shot.Heading),S=std::sin(Shot.Heading);
    const double Up=std::sin(Shot.Altitude),Along=std::cos(Shot.Altitude);
    const double Slope=std::tan(Shot.Fov*.5),Shift=Split()*Slope;
    const double Half=.90*(1.-Split())*Slope,Tall=.62*Slope/Aspect;
    const auto Fit=[&](FPoint Point,double Z,double Radius){
        const double X=Point.X-Pose.Shoulder.X,Y=Point.Y-Pose.Shoulder.Y,H=Z-Pose.BodyZ;
        const double Forward=X*C+Y*S,Depth=Forward*Along-H*Up;
        const double ScreenX=Y*C-X*S-Shift*Depth,ScreenY=Forward*Up+H*Along;
        const double Wide=(std::abs(ScreenX)+Radius*(1.+Shift))/Half;
        const double High=(std::abs(ScreenY)+Radius)/Tall;
        Shot.Distance=std::max(Shot.Distance,std::max(Wide,High)+Radius-Depth);
    };
    Fit(Pose.Centre,Pose.BodyZ,Pose.Radius*1.29);
    if(Pose.Bound)Fit(Pose.Hand,Pose.HandZ,.27*Pose.Radius);
    if(Pose.Piece||Attempt().Piece){
        Fit(Pose.A,Pose.AZ,Pose.Width*.5);
        Fit(Pose.B,Pose.BZ,Pose.Width*.5);
    }
    // The same minimum standoff on both sides of a pickup prevents a
    // newly loaded hand from pulling the camera into the body.
    Shot.Distance=std::max(Shot.Distance,24./std::min(Half,Tall));
    if(Above)Shot.Distance*=1.22;
    Shot.X=Pose.Shoulder.X+S*Shift*Shot.Distance;
    Shot.Y=Pose.Shoulder.Y-C*Shift*Shot.Distance;
    Shot.Z=Pose.BodyZ;
    return Shot.Valid()?Shot:FShot{};
}
}
