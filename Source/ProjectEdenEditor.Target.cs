using UnrealBuildTool;

public class ProjectEdenEditorTarget : TargetRules
{
    public ProjectEdenEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("ProjectEden");
    }
}
