using UnrealBuildTool;

public class AcousticPathTracingDemoTarget : TargetRules
{
    public AcousticPathTracingDemoTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("AcousticPathTracingDemo");
    }
}
