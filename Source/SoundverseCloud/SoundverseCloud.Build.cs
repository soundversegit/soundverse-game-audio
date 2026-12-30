using UnrealBuildTool;

public class SoundverseCloud : ModuleRules
{
	public SoundverseCloud(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "SoundverseAudio" });
		PrivateDependencyModuleNames.AddRange(new string[] { "HTTP" });
	}
}
