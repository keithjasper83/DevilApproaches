using UnrealBuildTool;

public class DevilApproaches : ModuleRules
{
    public DevilApproaches(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "Slate",
            "SlateCore",
            "UMG",
            "DevilCore"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "HTTPServer",
            "Json",
            "JsonUtilities",
            "RHI"
        });
    }
}
