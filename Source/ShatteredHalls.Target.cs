using UnrealBuildTool;
using System.Collections.Generic;

public class ShatteredHallsTarget : TargetRules
{
    public ShatteredHallsTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.Add("ShatteredHalls");
    }
}
