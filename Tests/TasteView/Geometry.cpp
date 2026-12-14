#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#undef TEXT
#pragma warning(push)
#pragma warning(disable:4505) // Limb primitives are unused in this vector adapter.
#include "../GrowthView/Primitives.h"
#pragma warning(pop)
#include "Contract.h"
#ifdef TASTE_FRAME
#include "Live.h"
#endif

namespace TasteFixture
{
// Supply the two billboard operations absent from the limb test adapter.
struct FVector: ::FVector
{
    using ::FVector::FVector;
    FVector(const ::FVector& Other): ::FVector(Other){}
    bool IsNearlyZero() const {return Size()<.0001;}
    static const FVector RightVector;
};
const FVector FVector::RightVector{0,1,0};
const FVector Up{0,0,1};

#ifndef TASTE_FRAME
struct FLumeFood
{
    FVector Position;
    int Type=1,Profile=0,SourceId=0,PartA=0;
};
struct FLumeFrame
{
    unsigned Rules=LL_RULE_UNKNOWN;
    int Level=0;
    float Time=0,Daylight=0;
    bool bWild=true;
    TArray<FLumeFood> Food;
    float Elevation(double,double) const {return 0;}
};
#endif

struct FPatch
{
    TArray<FVector> P,N;
    TArray<FLinearColor> Colours;
    TArray<int> Tri;
    void Reset(){P.clear();N.clear();Colours.clear();Tri.clear();}
    int V(FVector Point,FVector Normal,FLinearColor Tint)
    {
        P.push_back(Point);N.push_back(Normal);Colours.push_back(Tint);
        return P.Num()-1;
    }
    void Face(int A,int B,int C){Tri.push_back(A);Tri.push_back(B);Tri.push_back(C);}
};
float Fade(float Low,float High,float X){return FMath::SmoothStep(Low,High,X);}
FVector Azimuth(float A){return {std::cos(A),std::sin(A),0};}
FLinearColor Mix(FLinearColor A,FLinearColor B,float T){return A+(B-A)*T;}

#include "Drift.inl"
#ifdef TASTE_ARCHIVE
#include "Archive.inl"
#endif

void SameShape(const FPatch& A,const FPatch& B)
{
    assert(A.Tri==B.Tri&&A.P.size()==B.P.size()&&A.N.size()==B.N.size());
    for(int I=0;I<A.P.Num();++I){
        assert((A.P[I]-B.P[I]).Size()==0&&(A.N[I]-B.N[I]).Size()==0);
    }
}
void Same(const FPatch& A,const FPatch& B)
{
    SameShape(A,B);
    assert(A.Colours.size()==B.Colours.size());
    for(size_t I=0;I<A.Colours.size();++I)
        assert(std::memcmp(&A.Colours[I],&B.Colours[I],sizeof(FLinearColor))==0);
}
double Luma(FLinearColor C){return .2126*C.R+.7152*C.G+.0722*C.B;}
double Brightness(const FPatch& Patch,bool Packed)
{
    // Integrate emissive luminance times opacity over each triangle.
    // The mean of a squared barycentric coordinate is 1/6. The mean
    // product of two distinct coordinates is 1/12.
    double Sum=0;
    for(int I=0;I<Patch.Tri.Num();I+=3){
        const int* Id=Patch.Tri.data()+I;
        double Y=0,Alpha=0,Product=0;
        for(int J=0;J<3;++J){
            assert(Patch.P.IsValidIndex(Id[J]));
            auto C=Patch.Colours[Id[J]];
            for(float* V:{&C.R,&C.G,&C.B,&C.A}){
                assert(*V>=0&&*V<=1);
                if(Packed)*V=std::round(*V*255.f)/255.f;
            }
            Y+=Luma(C);
            Alpha+=C.A;
            Product+=C.A*Luma(C);
        }
        const auto U=Patch.P[Id[1]]-Patch.P[Id[0]],V=Patch.P[Id[2]]-Patch.P[Id[0]];
        const auto Cross=FVector::CrossProduct(U,V);
        assert((Cross|Patch.N[Id[0]])<0);
        Sum+=Cross.Size()*.5*(Y*Alpha+Product)/12.;
    }
    return Sum;
}

void Compare()
{
    FLumeFrame F;
    F.bWild=true;
    F.Food.resize(1);
    auto& Food=F.Food.front();
    Food.Position=FVector(7200,4960,100);
    double MaxError=0,MaxPacked=0;
    int Cases=0;
    FPatch Original,Fleck,Grain,Control;
    for(float Time:{0.f,1.375f,60.f,4894.f/16,7200.f}){
        F.Time=Time;
        for(int Depth:{0,128})for(float Day:{0.f,.5f,1.f})for(const FVector& Eye:{
            FVector(7200,4960,456),FVector(9440,4360,1420),FVector(15250,8400,2300),FVector(18000,11700,4300)}){
            F.Level=Depth;
            F.Daylight=Day;
            F.Rules=LL_RULE_BLUEPRINT;
            Food.Type=1;
            Food.Profile=0;
            assert(Drift(Original,F,Eye)==21&&Original.Tri.Num()==90);
            for(unsigned Rule:{1u,2u,3u,4u,100u,101u,103u,104u,105u,110u}){
                F.Rules=Rule;
                Food.Profile=LL_TASTE_GRAIN;
                Drift(Control,F,Eye);
                Same(Original,Control);
#ifdef TASTE_ARCHIVE
                ArchivedDrift(Control,F,Eye);
                Same(Original,Control);
#endif
            }
            F.Rules=LL_RULE_TASTE;
            for(int Unknown:{0,2909,49157}){
                Food.Profile=Unknown;
                Drift(Control,F,Eye);
                Same(Original,Control);
            }
            Food.Profile=LL_TASTE_FLECK;
            Drift(Fleck,F,Eye);
            Food.Profile=LL_TASTE_GRAIN;
            Drift(Grain,F,Eye);
            SameShape(Original,Fleck);
            SameShape(Original,Grain);
            assert(Fleck.Colours[0].A==Grain.Colours[0].A);
            for(int K=0;K<10;++K){
                const int Mid=1+K*2;
                assert(Fleck.Colours[Mid+1].A==0&&Grain.Colours[Mid+1].A==0);
                assert(Fleck.Colours[Mid].A==Original.Colours[Mid].A);
                const float Contrast=(Grain.Colours[Mid].A-Fleck.Colours[Mid].A)/Grain.Colours[0].A;
                assert(K%2?Contrast<-.35:Contrast>.35);
            }
            for(bool Packed:{false,true}){
                const double Target=Brightness(Original,Packed);
                assert(Target>0);
                for(const auto* Pattern:{&Fleck,&Grain}){
                    const double Error=std::abs(Brightness(*Pattern,Packed)/Target-1);
                    double& Worst=Packed?MaxPacked:MaxError;
                    Worst=std::max(Worst,Error);
                }
            }
            Food.Type=2;
            assert(Drift(Control,F,Eye)==63&&Control.Tri.Num()==270);
            F.Rules=LL_RULE_BLUEPRINT;
            Drift(Original,F,Eye);
            Same(Original,Control);
#ifdef TASTE_ARCHIVE
            ArchivedDrift(Original,F,Eye);
            Same(Original,Control);
#endif
            ++Cases;
        }
    }
    std::printf("PASS %d pose, depth, day and view cases, max integrated relative error %.9f linear, %.6f byte-rounded\n",
        Cases,MaxError,MaxPacked);
    assert(MaxError<.00001&&MaxPacked<.01);
#ifdef TASTE_ARCHIVE
    std::puts("PASS old singles and orbiting pearls equal the supplied archive");
#endif
}

void Crowd()
{
    FLumeFrame F;
    F.Rules=LL_RULE_TASTE;
    F.Food.resize(320);
    FPatch First,Second;
    const FVector Eye(0,0,4000);
    for(int I=0;I<320;++I){
        F.Food[I].Profile=I%2?LL_TASTE_GRAIN:LL_TASTE_FLECK;
        F.Food[I].Position=FVector(125,345,12);
    }
    assert(Drift(First,F,Eye)==6720&&First.Tri.Num()==28800);
    for(auto& Food:F.Food)Food.Profile=Food.Profile==LL_TASTE_FLECK?LL_TASTE_GRAIN:LL_TASTE_FLECK;
    Drift(Second,F,Eye);
    SameShape(First,Second);
    assert(First.Colours[1].A!=Second.Colours[1].A);
    for(auto& Food:F.Food)Food.Type=2;
    assert(Drift(Second,F,Eye)==20160&&Second.Tri.Num()==86400);
    std::puts("PASS 320 coincident singles, profile exchange, fixed topology and pearl bounds");
}

#ifdef TASTE_FRAME
void Live()
{
    std::vector<uint8> World(ll_size());
    assert(ll_init_rules(World.data(),71038,LL_RULE_TASTE));
    ll_step(World.data(),1001);
    auto Frame=ReadFrame(World);
    LLTasteFrame Record{};
    assert(ll_taste_frame(World.data(),&Record)&&Record.numFood==Frame.Food.Num());
    FPatch Actual,Plain;
    const FVector Camera(8900,6200,1300);
    const int Count=Drift(Actual,Frame,Camera);
    Frame.Rules=LL_RULE_BLUEPRINT;
    assert(Drift(Plain,Frame,Camera)==Count);
    SameShape(Actual,Plain);
    int Start=0,Flecks=0,Grains=0,Pearls=0;
    for(int I=0;I<Frame.Food.Num();++I){
        const auto& Item=Frame.Food[I];
        const auto& Reading=Record.food[I];
        assert(Item.Profile==Reading.profile&&Item.SourceId==Reading.source&&Item.PartA==Reading.partA);
        if(Item.Type==2){
            ++Pearls;
            assert(!Item.Profile&&!std::memcmp(&Actual.Colours[Start],&Plain.Colours[Start],63*sizeof(FLinearColor)));
            Start+=63;
        }else{
            const auto& C=Actual.Colours[Start+1];
            if(Item.Profile==LL_TASTE_FLECK){
                ++Flecks;
                assert(C.R<C.G&&C.A==Plain.Colours[Start+1].A);
            }else{
                ++Grains;
                assert(Item.Profile==LL_TASTE_GRAIN&&C.R>C.G&&C.A>Plain.Colours[Start+1].A);
            }
            Start+=21;
        }
    }
    assert(Flecks&&Grains&&Start==Count);
    std::printf("PASS rule 112 projected mesh through tick 1001, %d flecks, %d grains, %d pearls\n",Flecks,Grains,Pearls);
}
#endif

// Software inspection of the same triangles, facing the camera head on.
// The lower row uses only linear luminance to expose the two rim patterns.
FLinearColor Pixel(const FPatch& Patch,double X,double Y)
{
    for(int I=0;I<Patch.Tri.Num();I+=3){
        const int* Index=Patch.Tri.data()+I;
        const auto& P=Patch.P[Index[0]];
        const auto U=Patch.P[Index[1]]-P,V=Patch.P[Index[2]]-P;
        const double D=U.X*V.Y-U.Y*V.X;
        const double A=((X-P.X)*V.Y-(Y-P.Y)*V.X)/D;
        const double B=((Y-P.Y)*U.X-(X-P.X)*U.Y)/D;
        if(A<0||B<0||A+B>1)continue;
        const auto& C=Patch.Colours;
        return C[Index[0]]*float(1-A-B)+C[Index[1]]*float(A)+C[Index[2]]*float(B);
    }
    return {0,0,0,0};
}

void Preview()
{
    FLumeFrame F;
    F.Rules=LL_RULE_TASTE;
    F.Time=1.75f;
    F.Food.resize(1);
    FPatch Patch;
    constexpr int Tile=240;
    Gdiplus::Bitmap Image(2*Tile,2*Tile,PixelFormat32bppARGB);
    for(int Kind=0;Kind<2;++Kind){
        F.Food[0].Profile=Kind?LL_TASTE_GRAIN:LL_TASTE_FLECK;
        Drift(Patch,F,{0,0,512});
        for(int Y=0;Y<Tile;++Y)for(int X=0;X<Tile;++X){
            const auto C=Pixel(Patch,(X-Tile/2)*.185,(Tile/2-Y)*.185);
            const auto Channel=[&](double Value){
                const double Energy=3.05*Value*C.A;
                return BYTE(std::round(255*std::sqrt(Energy/(1+Energy))));
            };
            const BYTE Gray=Channel(Luma(C));
            Image.SetPixel(Kind*Tile+X,Y,Gdiplus::Color(Channel(C.R),Channel(C.G),Channel(C.B)));
            Image.SetPixel(Kind*Tile+X,Y+Tile,Gdiplus::Color(Gray,Gray,Gray));
        }
    }
    constexpr CLSID Png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    assert(Image.Save(L"Patterns.png",&Png)==Gdiplus::Ok);
}
}

int main()
{
    TasteFixture::Compare();
    TasteFixture::Crowd();
#ifdef TASTE_FRAME
    TasteFixture::Live();
#endif
    Gdiplus::GdiplusStartupInput Setup;
    ULONG_PTR Token=0;
    assert(Gdiplus::GdiplusStartup(&Token,&Setup,nullptr)==Gdiplus::Ok);
    TasteFixture::Preview();
    Gdiplus::GdiplusShutdown(Token);
}
