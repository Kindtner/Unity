using UnrealBuildTool;
public class GoetterhandEditorTarget : TargetRules
{
	public GoetterhandEditorTarget(TargetInfo Target) : base(Target) { Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest; IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Goetterhand"); }
}
