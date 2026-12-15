using UnrealBuildTool;

public class ItsHighNoonEditorTarget : TargetRules
{
    public ItsHighNoonEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("ItsHighNoon");
    }
}
