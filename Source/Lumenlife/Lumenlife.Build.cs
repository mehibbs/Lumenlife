using System.IO;
using UnrealBuildTool;

public class Lumenlife : ModuleRules
{
    public Lumenlife(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] { "Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","SlateCore","Slate","RenderCore" });
        string root = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "ThirdParty", "Lumen"));
        PrivateIncludePaths.Add(root);
        if (target.Platform != UnrealTargetPlatform.Win64)
            throw new BuildException("This study links the x64 Windows version of the native simulation.");
        PublicAdditionalLibraries.Add(Path.Combine(root,"LumenCore.lib"));
    }
}
