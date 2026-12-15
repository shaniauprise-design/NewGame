using UnrealBuildTool;
public class StealTheNoiseEditorTarget : TargetRules
{
    public StealTheNoiseEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
