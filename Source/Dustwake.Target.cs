using UnrealBuildTool;
public class DustwakeTarget : TargetRules
{
    public DustwakeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Dustwake");
    }
}
