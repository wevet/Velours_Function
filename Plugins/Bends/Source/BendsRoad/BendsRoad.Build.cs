// Copyright 2022 wevet works All Rights Reserved.

using UnrealBuildTool;

public class BendsRoad : ModuleRules
{
	public BendsRoad(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"ZoneGraph",
			"ProceduralMeshComponent",
		});
	}
}