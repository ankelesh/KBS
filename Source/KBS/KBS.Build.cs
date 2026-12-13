// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class KBS : ModuleRules
{
	public KBS(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG",
			"Slate", "SlateCore", "EnhancedInput", "Niagara", "ProceduralMeshComponent", "GameplayTags", "StructUtils",
			"ModelViewViewModel", "FieldNotification", "DeveloperSettings", "AudioModulation"});

		PrivateDependencyModuleNames.AddRange(new string[] {  });

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
