using UnrealBuildTool;

public class ProjectEden : ModuleRules
{
    public ProjectEden(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Json", "MeshDescription", "StaticMeshDescription", "MeshConversion" });
    }
}
