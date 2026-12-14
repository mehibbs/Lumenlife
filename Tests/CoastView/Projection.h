#pragma once

// Fixed 16:9 horizontal 57 degree lens. Positive X is forward at zero yaw.
// Keep the same transform across event and re-entry samples.
struct FLens
{
    FVector Eye,Forward,Right,UpAxis;

    FLens(FVector Target,double Range,double Pitch,double Yaw)
    {
        const double Elevation=Pitch*Tau/360.;
        const double Bearing=Yaw*Tau/360.;
        Right=FVector(-std::sin(Bearing),std::cos(Bearing),0);
        Forward=FVector(Right.Y*std::cos(Elevation),-Right.X*std::cos(Elevation),-std::sin(Elevation));
        UpAxis=FVector::CrossProduct(Forward,Right);
        Eye=Target-Forward*Range;
    }

    FVector Pixel(FVector Point,int Height=1080) const
    {
        const FVector Offset=Point-Eye;
        const double Depth=Offset|Forward;
        assert(Depth>0);
        const double HalfWidth=Height*8./9.;
        const double FocalLength=HalfWidth/std::tan(57.*Tau/720.);
        return {HalfWidth+FocalLength*(Offset|Right)/Depth,Height*.5-FocalLength*(Offset|UpAxis)/Depth,0};
    }
};
