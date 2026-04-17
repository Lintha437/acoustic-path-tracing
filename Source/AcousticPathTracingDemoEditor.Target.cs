using UnrealBuildTool;

public class AcousticPathTracingDemoEditorTarget : TargetRules
{
    public AcousticPathTracingDemoEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("AcousticPathTracingDemo");
    }
}
