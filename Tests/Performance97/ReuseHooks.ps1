# Isolated experiment only. Both arms run in the same diagnostic executable.
# Convert after all opacity adjustments, with the same linear encoding as
# the procedural mesh wrapper. Change no vertex, layer, index or material.
$shoal="$module/LumeShoal.cpp"
Edit-Once $shoal 'TArray<FLinearColor> Colours;' @'
TArray<FLinearColor> Colours;
        TArray<FColor> Packed;
        const bool bReuse97=FParse::Param(FCommandLine::Get(),TEXT("LumeReuse97"));
'@
Edit-Once $shoal 'check(Tissue.Num()==(bTissue?Points.Num():0));' @'
check(Tissue.Num()==(bTissue?Points.Num():0));
            if(bReuse97){
                Packed.SetNumUninitialized(Colours.Num(),EAllowShrinking::No);
                for(int32 I=0;I<Colours.Num();++I)Packed[I]=Colours[I].ToFColor(false);
            }
'@
Edit-Once $shoal 'Component->CreateMeshSection_LinearColor(' @'
if(bReuse97)Component->CreateMeshSection(0,Points,Indices,Normals,UV,Tissue,Empty,Empty,Packed,Tangents,false);
                else Component->CreateMeshSection_LinearColor(
'@
Edit-Once $shoal 'Component->UpdateMeshSection_LinearColor(' @'
if(bReuse97)Component->UpdateMeshSection(0,Points,Normals,UV,Tissue,Empty,Empty,Packed,Tangents);
                else Component->UpdateMeshSection_LinearColor(
'@
Edit-Once $shoal 'double GDraw97[3]{};' 'double GDraw97[3]{}; bool GReuse97=false;'
Edit-Once $shoal 'B.Skin.Upload();' 'GReuse97=B.Skin.bReuse97; B.Skin.Upload();'
Edit-Once $stage 'extern double GDraw97[3];' 'extern double GDraw97[3]; extern bool GReuse97;'
Edit-Once $stage 'FString Rows=TEXT("frame,build,upload,habitat,works,vertices,rebuilt\n");' @'
FFileHelper::SaveStringToFile(GReuse97?TEXT("1"):TEXT("0"),*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Reuse.txt")));
            FString Rows=TEXT("frame,build,upload,habitat,works,vertices,rebuilt\n");
'@
