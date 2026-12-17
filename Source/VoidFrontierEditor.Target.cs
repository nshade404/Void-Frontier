using UnrealBuildTool;
using System.Collections.Generic;

public class VoidFrontierEditorTarget : TargetRules
{
	public VoidFrontierEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("VoidFrontier");
	}
}
