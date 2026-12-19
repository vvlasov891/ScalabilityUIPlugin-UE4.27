using UnrealBuildTool;

public class ScalabilityUIPlugin : ModuleRules
{
	public ScalabilityUIPlugin(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"InputCore",
				"Slate",
				"SlateCore",
				"Projects"
			}
		);
	}
}
