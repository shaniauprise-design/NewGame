using UnrealBuildTool;
public class StealTheNoiseClientTarget : TargetRules
{
    public StealTheNoiseClientTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Client;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
