using UnrealBuildTool;
public class Niete : ModuleRules
{
	public Niete(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "RHI", "RenderCore", "InputCore", "Slate", "SlateCore", "AudioMixer", "ApplicationCore", "RHI", "Sockets", "Networking", "NetCore", "ProceduralMeshComponent" });
	}
}
