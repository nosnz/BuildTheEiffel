using UnrealBuildTool;
public class BuildTheEiffelTarget : TargetRules
{
	public BuildTheEiffelTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Niete");
	}
}
