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
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Niagara",
			"ChaosClothAssetEngine",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Project_Morden",
			"Project_Morden/Variant_Platforming",
			"Project_Morden/Variant_Platforming/Animation",
			"Project_Morden/Variant_Combat",
			"Project_Morden/Variant_Combat/AI",
			"Project_Morden/Variant_Combat/Animation",
			"Project_Morden/Variant_Combat/Gameplay",
			"Project_Morden/Variant_Combat/Interfaces",
			"Project_Morden/Variant_Combat/UI",
			"Project_Morden/Variant_SideScrolling",
			"Project_Morden/Variant_SideScrolling/AI",
			"Project_Morden/Variant_SideScrolling/Gameplay",
			"Project_Morden/Variant_SideScrolling/Interfaces",
			"Project_Morden/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
