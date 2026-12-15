using UnrealBuildTool;
public class Apex27EditorTarget : TargetRules
{
    public Apex27EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Apex27");
    }
}
