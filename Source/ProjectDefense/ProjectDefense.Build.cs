// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ProjectDefense : ModuleRules
{
    public ProjectDefense(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "UMG",
            "Niagara",
            "ApplicationCore",
            "NavigationSystem"
        });
        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
            }
        );
        PublicDependencyModuleNames.AddRange(new string[] {
            "AdvancedSessions",
            "OnlineSubsystem",
            "OnlineSubsystemUtils"
        });

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "AIModule"
                , "DeveloperSettings"
            });

        if (Target.Platform == UnrealTargetPlatform.Win64 && Target.Type == TargetType.Game)
        {
            RuntimeDependencies.Add(
                "$(TargetOutputDir)/steam_appid.txt",
                "$(ProjectDir)/Config/Steam/steam_appid.txt",
                StagedFileType.NonUFS);
        }

        PublicIncludePaths.Add(ModuleDirectory);

        // Uncomment if you are using Slate UI
        PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

        // Uncomment if you are using online features
        // PrivateDependencyModuleNames.Add("OnlineSubsystem");

        // To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
    }
}
