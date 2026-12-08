using UnrealBuildTool;

public class SpaceGodTarget : TargetRules
{
	public SpaceGodTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("SpaceGod");
		// US-T1172: no bUseLoggingInShipping here. The installed engine shares its build environment with UnrealGame, so
		// UBT refuses the changed property and the Shipping build fails; sg.LaunchTest writes its lines to
		// Saved/Profiling/LaunchTest.txt instead, in every configuration.
	}
}
