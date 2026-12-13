using UnrealBuildTool;

public class LumenlifeEditorTarget : TargetRules
{
    public LumenlifeEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Lumenlife");
    }
}
