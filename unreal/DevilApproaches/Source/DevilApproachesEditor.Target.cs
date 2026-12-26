using UnrealBuildTool;

public class DevilApproachesEditorTarget : TargetRules
{
    public DevilApproachesEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.AddRange(new string[] { "DevilCore", "DevilApproaches" });
    }
}
