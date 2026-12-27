using UnrealBuildTool;
public class BuildTheEiffelEditorTarget : TargetRules
{
	public BuildTheEiffelEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Niete");
	}
}
