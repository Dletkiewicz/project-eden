using UnrealBuildTool;

public class ProjectEden : ModuleRules
{
    public ProjectEden(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "AudioMixer", "AudioMixerCore", "SignalProcessing", "NonRealtimeAudioRenderer" });
        PublicDependencyModuleNames.AddRange(new[] { "SlateCore", "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Json", "MeshDescription", "StaticMeshDescription", "MeshConversion" });
    }
}
