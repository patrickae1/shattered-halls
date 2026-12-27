using UnrealBuildTool;
using System.Collections.Generic;

public class ShatteredHallsTarget : TargetRules
{
    public ShatteredHallsTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        CppStandard = CppStandardVersion.Cpp20;
        ExtraModuleNames.Add("ShatteredHalls");
    }
}
