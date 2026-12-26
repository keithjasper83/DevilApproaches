using UnrealBuildTool;

public class DevilCore : ModuleRules
{
    public DevilCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;

        // Pure engine-independent C++20 simulation module.
        // Do NOT add Unreal Engine presentation dependencies here.
        PublicDependencyModuleNames.AddRange(new string[] { "Core" });
    }
}
