using UnrealBuildTool;

public class LumenlifeTarget : TargetRules
{
    public LumenlifeTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Lumenlife");
    }
}
