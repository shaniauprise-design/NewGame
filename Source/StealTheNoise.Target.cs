using UnrealBuildTool;
public class StealTheNoiseTarget : TargetRules
{
    public StealTheNoiseTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
