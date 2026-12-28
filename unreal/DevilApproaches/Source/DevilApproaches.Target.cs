using UnrealBuildTool;

public class DevilApproachesTarget : TargetRules
{
    public DevilApproachesTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.AddRange(new string[] { "DevilCore", "DevilApproaches" });
    }
}
