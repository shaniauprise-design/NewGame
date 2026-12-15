using UnrealBuildTool;
public class StealTheNoiseEditorTarget : TargetRules
{
    public StealTheNoiseEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
