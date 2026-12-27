using UnrealBuildTool;
using System.Collections.Generic;

public class ShatteredHallsEditorTarget : TargetRules
{
    public ShatteredHallsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.Add("ShatteredHalls");
    }
}
