using UnrealBuildTool;
using System.Collections.Generic;

public class GreenPigTarget : TargetRules
{
	public GreenPigTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GreenPig");
	}
}
