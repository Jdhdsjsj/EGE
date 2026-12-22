// EGE Bodycam - oyun (paketlenen .exe) hedefi.

using UnrealBuildTool;

public class EGEBodycamTarget : TargetRules
{
	public EGEBodycamTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;

		// "Latest" kullanmak, 5.4 - 5.9 arasında motor sürümü değişse de bu dosyaya dokunmamayı sağlar.
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;

		ExtraModuleNames.Add("EGEBodycam");
	}
}
