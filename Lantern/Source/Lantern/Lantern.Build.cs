using UnrealBuildTool;
public class Lantern : ModuleRules
{
	public Lantern(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "Json", "UMG", "Sockets" });
	}
}
