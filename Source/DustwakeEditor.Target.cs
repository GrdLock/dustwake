using UnrealBuildTool;
public class DustwakeEditorTarget : TargetRules
{
    public DustwakeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Dustwake");
    }
}
