using UnrealBuildTool;
public class StealTheNoiseServerTarget : TargetRules
{
    public StealTheNoiseServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("StealTheNoise");
    }
}
