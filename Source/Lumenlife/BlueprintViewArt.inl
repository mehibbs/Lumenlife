namespace LumeBlueprint
{
// Every mark uses the same transform. One native unit has the same
// on-screen length along either axis, even in the enlarged layout.
enum class EInk { Guide, Body, Hand, Reed, Edge, Prior, Contact };
struct FPlot
{
    FPoint Origin,Centre;
    float C=1,S=0,Scale=1;
    FPoint operator()(FPoint At) const
    {
        const float X=At.X-Origin.X,Y=At.Y-Origin.Y;
        return {Centre.X+Scale*(X*C+Y*S),Centre.Y+Scale*(X*S-Y*C)};
    }
};

template<class Line>
void Circle(FPoint At,float Radius,EInk Ink,float Weight,bool Dashed,Line Stroke)
{
    FPoint Previous{At.X+Radius,At.Y};
    for(int I=1;I<=48;I++){
        const float A=.130899694f*I;
        const FPoint Next{At.X+Radius*std::cos(A),At.Y+Radius*std::sin(A)};
        if(!Dashed||I%2)Stroke(Previous,Next,Ink,Weight);
        Previous=Next;
    }
}

// Cut the shaft at the edge of a hand detail. The cut leaves the hand
// and measured contact at the same scale even for a long diagonal reed.
inline bool Trim(FPoint& A,FPoint& B,FPoint Centre,float HalfWidth,float HalfHeight)
{
    const float X=B.X-A.X,Y=B.Y-A.Y;
    float First=0,Last=1;
    const auto Range=[&](float Offset,float Change,float Extent){
        if(Change==0)return std::abs(Offset)<=Extent;
        const float U=(-Extent-Offset)/Change,V=(Extent-Offset)/Change;
        First=std::max(First,std::min(U,V));Last=std::min(Last,std::max(U,V));
        return First<=Last;
    };
    if(!Range(A.X-Centre.X,X,HalfWidth)||!Range(A.Y-Centre.Y,Y,HalfHeight))return false;
    B={A.X+Last*X,A.Y+Last*Y};
    A={A.X+First*X,A.Y+First*Y};
    return true;
}

// A front attachment facing right. One scale across the three family
// cards and both stages, with the shoulder held fixed on every toggle.
template<class Line>
void HandDiagram(FHandShape Actual,FHandShape Shown,bool Model,FPoint Centre,float Width,float Height,Line Stroke)
{
    if(!Shown.Radius||Width<60||Height<50)return;
    // In native units, radius <= 16.4, shoulder <= .595 radii and
    // extension <= 1.21 radii. Include the full pickup disk on either side.
    const float Scale=std::min((Height-10)/33.f,(Width-12)/63.f);
    const FPoint Shoulder{Centre.X-4*Scale,Centre.Y};
    const auto At=[&](float DX,float DY){return FPoint{Shoulder.X+Scale*DX,Shoulder.Y+Scale*DY};};
    const auto End=At(Shown.Extension,0);
    const float Side=.53f*Shown.Radius;
    if(Model){
        Circle(At(-Actual.Shoulder,0),Scale*Actual.Radius,EInk::Prior,1.5f,true,Stroke);
        Circle(At(Actual.Extension,0),Scale*Actual.PickupRadius,EInk::Prior,1.5f,true,Stroke);
    }
    Circle(At(-Shown.Shoulder,0),Scale*Shown.Radius,EInk::Body,2,false,Stroke);
    Circle(End,Scale*Shown.PickupRadius,EInk::Hand,2.5f,false,Stroke);
    Stroke(At(0,Side),End,EInk::Hand,2);
    Stroke(At(0,-Side),End,EInk::Hand,2);
    Stroke(Shoulder,End,EInk::Reed,2);
    Circle(End,3,EInk::Reed,2,false,Stroke);
}

// Diamond = hand, open ring = pickup boundary, double line = shaft.
// With the copy open, both boundaries refer to the unhauled reed.
template<class Line>
void Diagram(const FPanel& Panel,FPoint Centre,float Width,float Height,Line Stroke)
{
    if(!Panel.HasFrame()||Width<60||Height<60)return;
    const FPose& P=Panel.Frame();
    const auto G=Panel.Measurement();
    const auto& T=Panel.Growing()?G.Growth:G.Test;
    const bool Testing=Panel.Comparing()&&T.Copy.Result!=EResult::Unknown;
    const float Pickup=Panel.Endless()?Panel.Shape(0,false).PickupRadius:0;
    const bool Shaft=Testing||P.Width>0;
    const FPoint A=Testing?T.A:P.A,B=Testing?T.B:P.B;
    const FPoint Origin=Testing?T.Shoulder:P.Shoulder;
    const FPoint End=Testing?T.Copy.Hand:P.Hand;
    const float Angle=Testing?std::atan2(T.Original.Hand.Y-Origin.Y,T.Original.Hand.X-Origin.X):P.Heading;
    FPlot Plot{Origin,Centre,std::cos(Angle),std::sin(Angle),1};
    float Wide=12,Tall=12;
    const auto Include=[&](FPoint Point,float Radius){
        const FPoint Q=Plot(Point);
        Wide=std::max(Wide,std::abs(Q.X-Centre.X)+Radius);
        Tall=std::max(Tall,std::abs(Q.Y-Centre.Y)+Radius);
    };
    if(Testing){
        Include(T.Original.Hand,T.Original.Radius);
        Include(T.Original.Nearest,P.Width*.5f);
        Include(End,T.Copy.Radius);
        Include(T.Copy.Nearest,P.Width*.5f);
    }else{
        Include(P.Centre,P.Radius);
        if(P.Bound){Include(End,P.Width*.5f);Include(P.Target,std::max(Pickup,1.f));}
        if(Shaft&&!P.Piece){
            const auto& Gaps=G.Test.Donor?G.Test:G.Growth;
            Include(Gaps.Original.Nearest,P.Width*.5f);
        }
    }
    Plot.Scale=std::min((Width*.5f-12)/Wide,(Height*.5f-12)/Tall);
    const float Radius=P.Radius*Plot.Scale;
    const auto Diamond=[&](FPoint At,EInk Ink){
        const FPoint L{At.X-6,At.Y},U{At.X,At.Y-6},R{At.X+6,At.Y},D{At.X,At.Y+6};
        Stroke(L,U,Ink,2);Stroke(U,R,Ink,2);Stroke(R,D,Ink,2);Stroke(D,L,Ink,2);
    };
    Stroke({Centre.X-Width*.5f+5,Centre.Y},{Centre.X+Width*.5f-5,Centre.Y},EInk::Guide,1);
    if(!Testing)Circle(Plot(P.Centre),Radius,EInk::Body,2.f,false,Stroke);
    if(Shaft){
        FPoint L=Plot(A),R=Plot(B);
        const float Band=std::max(5.f,P.Width*Plot.Scale);
        if(Trim(L,R,Centre,(Width-Band)*.5f,(Height-Band)*.5f)){
            Stroke(L,R,EInk::Edge,Band);
            Stroke(L,R,EInk::Reed,2);
        }
    }
    if(Testing){
        Stroke(Centre,Plot(T.Original.Hand),EInk::Prior,2);
        Circle(Plot(End),T.Copy.Radius*Plot.Scale,EInk::Hand,2.f,false,Stroke);
        Circle(Plot(T.Original.Hand),T.Original.Radius*Plot.Scale,EInk::Prior,2.f,true,Stroke);
        Stroke(Centre,Plot(End),EInk::Hand,3);
        Stroke(Plot(End),Plot(T.Copy.Nearest),EInk::Contact,2);
        Circle(Plot(T.Copy.Nearest),4,EInk::Contact,2.f,false,Stroke);
    }else if(P.Bound){
        if(Pickup>0)Circle(Plot(P.Target),Pickup*Plot.Scale,EInk::Hand,2,true,Stroke);
        // Two shoulders lead to one measured target. A loaded hand follows
        // the reed, while the small hollow mark retains the free target.
        for(const float Sign:{-1.f,1.f}){
            const FPoint Root{Centre.X,Centre.Y+Sign*.53f*Radius};
            Stroke(Root,Plot(End),EInk::Hand,2.5f);
            if(!Panel.Reduced)Circle(Root,3,EInk::Body,2.f,false,Stroke);
        }
        if(P.Piece){
            Stroke(Plot(End),Plot(P.Target),EInk::Prior,1.5f);
            Circle(Plot(P.Target),5,EInk::Prior,2.f,false,Stroke);
        }
    }
    if(P.Bound)Diamond(Plot(End),P.Piece&&!Testing?EInk::Contact:EInk::Hand);
    Circle(Centre,3.5f,EInk::Body,2.f,false,Stroke);
}

// Family outlines share one scale. Only the hypothetical radius and
// free extension change in matched mode. No stance is inferred here.
template<class Line>
void GrowthDiagram(const LumeBodies::FLine& Family,int Index,bool Matched,FPoint Centre,float Extent,Line Stroke)
{
    if(Index<0||Index>=Family.Count||Extent<20)return;
    float Adult=0;
    for(int I=0;I<Family.Count;I++)Adult=std::max(Adult,Family.Members[I].Radius(1));
    const float Scale=Extent/Adult,R=Scale*Family.Radius(Index,Matched);
    const auto& M=Family.Members[Index];
    Circle(Centre,Scale*M.Radius(1),EInk::Guide,1.5f,true,Stroke);
    if(Matched)Circle(Centre,Scale*Family.Radius(Index,false),EInk::Prior,2,true,Stroke);
    Circle(Centre,R,EInk::Hand,2.5f,false,Stroke);
    if(M.HasBody&&Family.Rules==LL_RULE_WORKING_SHORE_V1){
        const FPoint End{Centre.X+R*(1.06f+.52f*M.Reach),Centre.Y};
        Stroke(Centre,End,EInk::Hand,2);
        Circle(End,4,EInk::Contact,2,false,Stroke);
    }
}
}
