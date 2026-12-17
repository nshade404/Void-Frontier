using UnrealBuildTool;
using System.Collections.Generic;

public class VoidFrontierTarget : TargetRules
{
	public VoidFrontierTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("VoidFrontier");
	}
}
