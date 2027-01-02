using UnrealBuildTool;
public class Goetterhand : ModuleRules
{
	public Goetterhand(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Off;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription" });
		PrivateDependencyModuleNames.Add("UMG"); // zeichnet die Schrift für den Trailer
		bUseUnity = false; // Video.cpp holt Windows-Kopfdateien herein, die sich mit anderen Dateien nicht vertragen
		if (Target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.AddRange(new string[] { "mfplat.lib", "mfreadwrite.lib", "mfuuid.lib" });
		if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetRegistry" });
	}
}
