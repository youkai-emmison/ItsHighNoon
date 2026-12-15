using UnrealBuildTool;

public class ItsHighNoonTarget : TargetRules
{
    public ItsHighNoonTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("ItsHighNoon");
    }
}
