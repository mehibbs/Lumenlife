# Timing-only stage breakdown in a second scratch Shipping build. Slots 0–2
# are process-local to the synchronous game thread, outside native state.
Edit-Once "$module/LumeShoal.cpp" 'namespace LumeAnatomy' @'
double GDraw97[3]{};
namespace LumeAnatomy
'@
Edit-Once "$module/LumeShoal.cpp" 'int32 Count=0;' '++GDraw97[2]; int32 Count=0;'
Edit-Once "$module/LumeShoal.cpp" 'B.Skin.Upload();' @'
GDraw97[0]=FPlatformTime::Seconds();
    GDraw97[1]=B.Skin.Points.Num()+B.Glass.Points.Num()+B.Glow.Points.Num()+B.Eye.Points.Num();
    B.Skin.Upload();
'@
Edit-Once $stage 'Shoal.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),QualityTier);' @'
extern double GDraw97[3];
    const double Start97=FPlatformTime::Seconds();
    GDraw97[0]=Start97;GDraw97[1]=GDraw97[2]=0.;
    Shoal.Draw(Simulation.Frame,Eye,Lens->GetForwardVector(),QualityTier);
    const double Shoal97=FPlatformTime::Seconds();
'@
$last='Works.Draw(Simulation.Frame,Eye,QualityTier,Featured,Wild.Playback?&Wild.Choices[Wild.Index]:nullptr);'
Edit-Once $stage $last @'
const double Sea97=FPlatformTime::Seconds();
    Works.Draw(Simulation.Frame,Eye,QualityTier,Featured,Wild.Playback?&Wild.Choices[Wild.Index]:nullptr);
    const double Stop97=FPlatformTime::Seconds();
    // Interval zero in Performance.csv spans draw 90. The engine writes
    // the interval file at draw 810, before this final untimed export.
    if(bLiveTrial&&Draws>=90){
        struct FDrawRow97 {double Generate,Upload,Habitat,Works;int32 Vertices,Rebuilt;};
        static FDrawRow97 Data[720];
        if(Draws<810){
            Data[Draws-90]={(GDraw97[0]-Start97)*1000.,(Shoal97-GDraw97[0])*1000.,
                (Sea97-Shoal97)*1000.,(Stop97-Sea97)*1000.,int32(GDraw97[1]),int32(GDraw97[2])};
        }else if(Draws==810){
            FString Rows=TEXT("frame,build,upload,habitat,works,vertices,rebuilt\n");
            for(int32 I=0;I<720;++I){
                const auto& R=Data[I];
                Rows+=FString::Printf(TEXT("%d,%.4f,%.4f,%.4f,%.4f,%d,%d\n"),
                    I,R.Generate,R.Upload,R.Habitat,R.Works,R.Vertices,R.Rebuilt);
            }
            FFileHelper::SaveStringToFile(Rows,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Draw.csv")));
        }
    }
'@
