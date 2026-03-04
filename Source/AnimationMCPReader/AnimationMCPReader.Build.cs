using UnrealBuildTool;

public class AnimationMCPReader : ModuleRules
{
    public AnimationMCPReader(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "UnrealEd",
            "AnimGraph",
            "AnimGraphRuntime",
            "BlueprintGraph",
            "AnimationBlueprintLibrary",
            "Json",
            "JsonUtilities"
        });
    }
}
