using UnrealBuildTool;
public class GoetterhandTarget : TargetRules
{
	public GoetterhandTarget(TargetInfo Target) : base(Target) { Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest; IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Goetterhand"); }
}
