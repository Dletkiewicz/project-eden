using UnrealBuildTool;

public class ProjectEdenTarget : TargetRules
{
    public ProjectEdenTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ProjectEden");
    }
}
