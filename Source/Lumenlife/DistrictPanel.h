#pragma once
#include "DistrictRoutes.h"
#include "FlowPanel.h"

namespace LumeDistrict
{
using LumeFlow::FSea;
using LumeFlow::FShot;
enum class EKey { None, Left, Right, Up, Down, PageUp, PageDown, Space, V, Tab, Escape, End };

struct FClip
{
    FSea Sea;
    bool Archived=false,Verified=false;
    int Initial=0;
    FMap Map;
    const LumePlaces::FBook* Book=nullptr; // immutable until the host closes this study

    bool Valid() const
    {
        if(!Verified||!Sea.Same(Sea)||!Sea.Rules||!Map.Ready||Map.Archived!=Archived||
           Map.Seed!=Sea.Seed||Map.Epoch!=Sea.Era||Map.First<0||Map.Through<Map.First||
           Map.TripCount<0||Map.TripCount>MaxTrips||Map.ExitCount<0||Map.ExitCount>MaxExits||
           Map.SiteCount<0||Map.SiteCount>MaxSites)return false;
        if(Book&&(!Book->Ready||Book->Seed!=Sea.Seed||Book->Epoch!=Sea.Era||
            Book->Through!=Map.Through||Book->Start>Map.First))return false;
        if(Map.TripCount&&(!Book||Initial<0||Initial>=Map.TripCount))return false;
        for(int I=0;I<Map.SiteCount;I++){
            const auto& S=Map.Sites[I];
            if(S.Site<=0||S.Enrol>Map.Through||!std::isfinite(S.Pin.X)||!std::isfinite(S.Pin.Y))return false;
        }
        for(int I=0;I<Map.TripCount;I++){
            const auto& T=Map.Trips[I];
            if(T.Id<=0||T.From<0||T.To<0||T.From>=Map.SiteCount||T.To>=Map.SiteCount||
               T.From==T.To||T.First<Map.First||T.First>=T.Depart||T.Depart>T.Arrive||
               T.Arrive>T.Last||T.Last>Map.Through||T.Last-T.First>LumePlaces::Window)return false;
        }
        return true;
    }
};

struct FFrame
{
    FSea Sea;
    int Tick=0;
    bool Verified=false,HasActor=false;
    int ActorId=0;
    LumeFlow::FPoint Position; // native XYZ including rendered lift
    float Radius=0,Heading=0;
    int Placement=0; // verified release of the carried reed after arrival
};

// A single north-up extent for the selected journey. Both axes use the
// same units, so a disk on the sea remains circular at every aspect ratio.
struct FExtent
{
    float Left=0,Top=0,Right=0,Bottom=0;
    bool Used=false;
    void Include(FPoint P,float Pad)
    {
        if(!Used){Left=Right=P.X;Top=Bottom=P.Y;Used=true;}
        Left=std::min(Left,P.X-Pad);Right=std::max(Right,P.X+Pad);
        Top=std::min(Top,P.Y-Pad);Bottom=std::max(Bottom,P.Y+Pad);
    }
    float Width() const {return Right-Left;}
    float Height() const {return Bottom-Top;}
    FPoint Centre() const {return {Left+.5f*Width(),Top+.5f*Height()};}
    void Finish()
    {
        if(!Used){Include({0,0},0);Include({1800,1170},0);return;}
        const auto Pin=Centre();
        const float Half=std::max(Width()*.5f,Height()*.625f);
        Left=Pin.X-Half;Right=Pin.X+Half;Top=Pin.Y-Half*.8f;Bottom=Pin.Y+Half*.8f;
    }
};

// Sample the projected frame, including its water level. The visible bank
// and the contour use the same signed heights. Never extend land past the
// native height field, even when part of a disk lies outside the sea.
struct FShore
{
    static constexpr int Cols=64,Rows=48;
    float Z[Rows+1][Cols+1]{};
    float X=0,Y=0,DX=0,DY=0;
    bool Ready=false;

    template<class Read> bool Sample(const FExtent& Bounds,Read Height)
    {
        Ready=false;
        X=std::max(0.f,Bounds.Left);Y=std::max(0.f,Bounds.Top);
        DX=(std::min(1800.f,Bounds.Right)-X)/Cols;
        DY=(std::min(1170.f,Bounds.Bottom)-Y)/Rows;
        if(!(DX>0&&DY>0))return false;
        for(int J=0;J<=Rows;J++)for(int I=0;I<=Cols;I++){
            Z[J][I]=float(Height(X+I*DX,Y+J*DY));
            if(!std::isfinite(Z[J][I]))return false;
        }
        Ready=true;return true;
    }
    template<class Fill> void Banks(Fill Draw) const
    {
        if(!Ready)return;
        for(int J=0;J<Rows;J++){
            float Start=X,A=(Z[J][0]+Z[J+1][0])*.5f;
            for(int I=1;I<=Cols;I++){
                const float B=(Z[J][I]+Z[J+1][I])*.5f;
                if((A>0)!=(B>0)){
                    const float Cut=X+(I-1+A/(A-B))*DX;
                    if(A>0)Draw(Start,Y+J*DY,Cut-Start,DY);
                    Start=Cut;
                }
                A=B;
            }
            if(A>0)Draw(Start,Y+J*DY,X+Cols*DX-Start,DY);
        }
    }
    template<class Line> void Contour(float Level,Line Draw) const
    {
        if(!Ready)return;
        for(int J=0;J<Rows;J++)for(int I=0;I<Cols;I++){
            const float H[]={Z[J][I]-Level,Z[J][I+1]-Level,Z[J+1][I+1]-Level,Z[J+1][I]-Level};
            const float U=X+I*DX,V=Y+J*DY;
            const FPoint P[]={{U,V},{U+DX,V},{U+DX,V+DY},{U,V+DY}};
            FPoint Ends[4];
            int N=0;
            for(int E=0;E<4;E++){
                const int Q=(E+1)%4;
                if((H[E]>0)==(H[Q]>0))continue;
                const float T=H[E]/(H[E]-H[Q]);
                Ends[N++]={P[E].X+T*(P[Q].X-P[E].X),P[E].Y+T*(P[Q].Y-P[E].Y)};
            }
            if(N==2)Draw(Ends[0],Ends[1]);
            if(N==4){
                // Resolve a saddle by the sign of the bilinear determinant.
                const int A=H[0]*H[2]>=H[1]*H[3]?0:1;
                Draw(Ends[A],Ends[A+1]);Draw(Ends[A+2],Ends[(A+3)%4]);
            }
        }
    }
};

class FPanel
{
    FClip Clip;
    FFrame Sample;
    FExtent Extent;
    FShore Shore;
    int Selected=-1;
    double At=0;
    bool Playing=false,Above=true,Leaving=false;

    void Seek(double T)
    {
        if(Tick()!=int(T)){Sample={};Shore.Ready=false;}
        At=T;
    }
    bool Choose(int I)
    {
        Playing=false;Sample={};Shore.Ready=false;Extent={};Selected=I;
        for(int J=0;J<Clip.Map.SiteCount;J++)Extent.Include(Clip.Map.Sites[J].Pin,Radius+14.f);
        At=Last();
        // Check the whole interval once before enabling a continuous replay.
        // Never substitute a chord between two archived presence records.
        if(HasTrip())for(int Offset=0;Offset<=Last()-First();Offset++){
            FPoint P;
            if(!PointAt(First()+Offset,P))return false;
            Extent.Include(P,14.f);
        }
        Extent.Finish();
        return true;
    }
    int Mark(bool Next) const
    {
        const auto& T=Trip();
        int Best=Next?T.Last:T.First;
        for(int M:{T.FromUse,T.Depart,T.Arrive,T.ToUse}){
            if(!M||M<T.First||M>T.Last)continue;
            if(Next&&M>Tick())Best=std::min(Best,M);
            if(!Next&&M<Tick())Best=std::max(Best,M);
        }
        return Best;
    }
public:
    float TextScale=1;
    bool CanSwitch=true,Reduced=false;
    bool Open(const FClip& C)
    {
        Leaving=Playing=false;Above=true;Sample={};Shore.Ready=false;Selected=-1;At=0;
        if(!C.Valid()){Clip={};return false;}
        Clip=C;
        if(Choose(Clip.Map.TripCount?Clip.Initial:-1))return true;
        Clip={};Selected=-1;At=0;return false;
    }
    bool Active() const {return Clip.Verified;}
    bool Returning() const {return Leaving;}
    bool Running() const {return Playing;}
    bool Overhead() const {return Above;}
    bool HasFrame() const {return Sample.Verified;}
    bool HasTrip() const {return Selected>=0;}
    bool AtEnd() const {return Active()&&Tick()==Last();}
    int Index() const {return Selected;}
    int Tick() const {return int(At);}
    int First() const {return HasTrip()?Trip().First:Clip.Map.Through;}
    int Last() const {return HasTrip()?Trip().Last:Clip.Map.Through;}
    int Id() const {return HasTrip()?Trip().Id:0;}
    const FTrip& Trip() const {return Clip.Map.Trips[HasTrip()?Selected:0];}
    const FClip& Location() const {return Clip;}
    const FFrame& Frame() const {return Sample;}
    const FExtent& Bounds() const {return Extent;}
    const FShore& Coast() const {return Shore;}
    template<class Read> bool SampleShore(Read Height)
    {
        return Active()&&!Leaving&&(!HasTrip()||HasFrame())&&Shore.Sample(Extent,Height);
    }
    float Scale() const {return std::isfinite(TextScale)?std::clamp(TextScale,1.f,2.f):1.f;}
    bool PointAt(int T,FPoint& P) const
    {
        return HasTrip()&&!Leaving&&T>=First()&&T<=Tick()&&
            Clip.Map.Sample(*Clip.Book,Selected,T,P)&&std::isfinite(P.X)&&std::isfinite(P.Y);
    }
    bool Enabled(EKey Key) const
    {
        if(Leaving)return false;
        if(Key==EKey::Escape||Key==EKey::End)return true;
        if(!Active())return false;
        if(Key==EKey::Tab)return CanSwitch;
        if(!HasTrip())return false;
        switch(Key){
        case EKey::PageUp:return Index()>0;
        case EKey::PageDown:return Index()+1<Clip.Map.TripCount;
        case EKey::Left:case EKey::Up:return Tick()>First();
        case EKey::Right:case EKey::Down:return Tick()<Last();
        case EKey::Space:case EKey::V:return true;
        default:return false;
        }
    }
    void Input(EKey Key)
    {
        if(!Enabled(Key))return;
        switch(Key){
        case EKey::Escape:case EKey::End:Leaving=true;Playing=false;Sample={};Shore.Ready=false;break;
        case EKey::PageUp:case EKey::PageDown:
            if(!Choose(Index()+(Key==EKey::PageUp?-1:1)))Leaving=true;
            break;
        case EKey::Left:case EKey::Right:Playing=false;Seek(Tick()+(Key==EKey::Left?-1:1));break;
        case EKey::Up:case EKey::Down:Playing=false;Seek(Mark(Key==EKey::Down));break;
        case EKey::Space:
            if(AtEnd())Seek(First());
            Playing=!Playing;break;
        case EKey::V:Above=!Above;break;
        default:break; // the host replaces the entire source on Tab
        }
    }
    void Advance(float Seconds)
    {
        if(!Playing||!(Seconds>0&&std::isfinite(Seconds)))return;
        Seek(std::min(double(Last()),At+16.*Seconds));
        if(AtEnd())Playing=false;
    }
    bool Present(const FFrame& F)
    {
        Shore.Ready=false;
        FPoint P;
        const bool Same=Active()&&!Leaving&&F.Verified&&F.Tick==Tick()&&F.Sea.Same(Clip.Sea);
        if(!Same||F.HasActor!=HasTrip()||
           (F.Placement&&(!HasTrip()||!Trip().HoldKnown||!Trip().Carry||
                          F.Placement<=Trip().Arrive||F.Placement>F.Tick))||(HasTrip()&&
           (F.ActorId!=Id()||!F.Position.Valid()||!std::isfinite(F.Heading)||
            !(F.Radius>0&&std::isfinite(F.Radius))||!PointAt(Tick(),P)||
            std::abs(F.Position.X-P.X)>.01f||std::abs(F.Position.Y-P.Y)>.01f))){
            Sample={};Playing=false;return false;
        }
        Sample=F;
        return true;
    }
    // Reserve the left of the frame for the chart. Aim beside the traveller
    // so the native subject appears in the centre of the remaining picture.
    double MapFraction() const {return Above?.45:.29;}
    FShot Camera(double Aspect) const
    {
        if(!Active()||Leaving||!(Aspect>0&&std::isfinite(Aspect))||(HasTrip()&&!HasFrame()))return {};
        FShot S;
        const auto Centre=Extent.Centre();
        S.X=HasTrip()?Sample.Position.X:Centre.X;
        S.Y=HasTrip()?Sample.Position.Y:Centre.Y;
        S.Z=HasTrip()?Sample.Position.Z:0;
        S.Heading=Above||Reduced?-1.5707963267948966:Sample.Heading;
        S.Altitude=Above?1.42:.37;S.Fov=Above?1.02:.91;
        const double Slope=std::tan(.5*S.Fov);
        const double Half=HasTrip()?(Above?std::max(62.,6.*Sample.Radius):std::max(15.,2.*Sample.Radius)):Radius*1.5;
        S.Distance=Half/(Slope*std::min(.40,.49/Aspect));
        const double Shift=MapFraction()*Slope*S.Distance;
        S.X+=std::sin(S.Heading)*Shift;S.Y-=std::cos(S.Heading)*Shift;
        return S.Valid()?S:FShot{};
    }
};
}
