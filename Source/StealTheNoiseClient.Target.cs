using UnrealBuildTool;
public class StealTheNoiseClientTarget : TargetRules
{
    public StealTheNoiseClientTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Client;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
