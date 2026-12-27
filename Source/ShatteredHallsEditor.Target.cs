using UnrealBuildTool;
using System.Collections.Generic;

public class ShatteredHallsEditorTarget : TargetRules
{
    public ShatteredHallsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.Add("ShatteredHalls");
    }
}
