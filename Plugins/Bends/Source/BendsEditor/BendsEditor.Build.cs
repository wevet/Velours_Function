// Copyright 2022 wevet works All Rights Reserved.

using UnrealBuildTool;

public class BendsEditor : ModuleRules
{
	public BendsEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
			}
			);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"UnrealEd",
				"AssetRegistry",
				"GameplayTags",
				"ToolMenus",
				"Slate",
				"SlateCore",
				"MessageLog",
				"BendsCore",
			}
			);
	}
}

