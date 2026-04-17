using UnrealBuildTool;

public class AcousticPathTracingDemo : ModuleRules
{
    public AcousticPathTracingDemo(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "AcousticPathTracing"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "AudioMixer",
            "PhysicsCore",
            "Water"
        });
    }
}
