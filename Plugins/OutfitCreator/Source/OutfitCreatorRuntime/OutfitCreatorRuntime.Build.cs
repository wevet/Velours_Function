using UnrealBuildTool;

public class OutfitCreatorRuntime : ModuleRules
{
	public OutfitCreatorRuntime(ReadOnlyTargetRules Target) : base(Target)
	{
		bUsePrecompiled = true;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"RenderCore", "RHI"
		});
	}
}
