using UnrealBuildTool;
public class StealTheNoiseTarget : TargetRules
{
    public StealTheNoiseTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
