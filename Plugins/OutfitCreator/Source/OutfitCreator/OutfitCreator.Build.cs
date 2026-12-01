using System;
using UnrealBuildTool;

public class OutfitCreator : ModuleRules
{
	public OutfitCreator(ReadOnlyTargetRules Target) : base(Target)
	{
		bUsePrecompiled = true;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine",
			"GeometryCore", "GeometryFramework", "DynamicMesh", "GeometryScriptingCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate", "SlateCore", "InputCore", "RenderCore", "RHI",
			"UnrealEd", "EditorSubsystem", "EditorFramework", "ToolMenus", "WorkspaceMenuStructure",
			"ContentBrowser", "Projects", "Json", "AssetRegistry", "DeveloperSettings",
			"DataflowCore", "DataflowEngine", "DataflowEditor", "ChaosClothAsset", "ChaosClothAssetEngine", "Chaos",
			"ImageCore", "EditorScriptingUtilities", "MeshDescription", "StaticMeshDescription",
			"GeometryScriptingEditor", "SkeletalMeshDescription", "OutfitCreatorRuntime",
			"MaterialUtilities", "MaterialBaking", "AppFramework",
			"ClothingSystemRuntimeInterface", "ClothingSystemRuntimeCommon", "ClothingSystemEditorInterface",
			"AssetTools", "MetaHumanCharacter", "MetaHumanCharacterPalette", "MetaHumanCharacterEditor",
			"AssetDefinition", "Settings", "DesktopPlatform",
			"LevelEditor",
			"MetaHumanSDKEditor", "MetaHumanSDKRuntime",
			"MeshConversion", "MeshBoneReduction",
			"HTTP",
			"StatusBar",
			"MainFrame"
		});

		AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL");
		AddEngineThirdPartyPrivateStaticDependencies(Target, "FBX");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.Add("crypt32.lib");
			PublicSystemLibraries.Add("ole32.lib");
			PublicSystemLibraries.Add("shell32.lib");
		}
		PrivateDefinitions.Add("OC_STAGING=" + (Environment.GetEnvironmentVariable("OC_STAGING") == "1" ? "1" : "0"));
		PrivateDefinitions.Add("OC_RELEASE=" + (Environment.GetEnvironmentVariable("OC_RELEASE") == "1" ? "1" : "0"));
	}
}
