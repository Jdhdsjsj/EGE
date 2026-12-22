// EGE Bodycam - Unreal Editor hedefi.

using UnrealBuildTool;

public class EGEBodycamEditorTarget : TargetRules
{
	public EGEBodycamEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;

		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;

		ExtraModuleNames.Add("EGEBodycam");
	}
}
