// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Project_Morden : ModuleRules
{
	public Project_Morden(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"UMG",
			"Niagara",
			"LevelSequence",
			"MovieScene",
			"ChaosClothAssetEngine",
			"Slate",
			"SlateCore"
		});

		PublicIncludePaths.Add("Project_Morden");
	}
}
