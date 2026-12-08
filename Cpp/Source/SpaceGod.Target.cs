using UnrealBuildTool;

public class SpaceGodTarget : TargetRules
{
	public SpaceGodTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("SpaceGod");
		// US-T1170: Shipping compiles UE_LOG out; this keeps it (and -log) so a packaged Shipping build can be measured.
		bUseLoggingInShipping = true;
	}
}
