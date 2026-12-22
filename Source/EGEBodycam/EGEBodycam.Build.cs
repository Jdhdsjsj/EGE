// EGE Bodycam - ana oyun modülünün derleme kuralları.
//
// Tek runtime modül bilinçli bir tercihtir: karakter, silah, hasar ve yapay zekâ birbirini
// karşılıklı olarak tanımak zorunda; bunları ayrı modüllere bölmek bu ölçekte yalnızca döngüsel
// bağımlılık üretir. Sınırlar klasörlerle çizilir (Core/, Input/, Camera/, Weapons/ ...).

using UnrealBuildTool;

public class EGEBodycam : ModuleRules
{
	public EGEBodycam(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Modül kökü include yoluna eklenir; her dosya "Core/EGEGameMode.h" biçiminde çağrılır.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",       // Faz 1: C++ içinde tanımlı Input Action + Mapping Context
			"DeveloperSettings",   // Faz 1: Project Settings'e açılan ayar sınıfları
			"PhysicsCore",         // Faz 1: EPhysicalSurface; Faz 4: balistik ve delme
			"GameplayTags"         // Faz 3+: duruş, etkileşim ve AI durum etiketleri
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",               // Faz 2: diegetik REC arayüzü
			"SlateCore",
			"UMG",
			"AnimGraphRuntime",    // İskeletli gövde ve silah mesh'leri eklendiğinde: AnimInstance düğümleri (şimdilik kullanılmıyor)
			"Niagara",             // Efekt asset'leri eklendiğinde: namlu alevi, isabet, sekme (şimdilik kullanılmıyor)
			"AIModule",            // Faz 6: Behavior Tree, Blackboard, EQS, AI Perception
			"GameplayTasks",       // Faz 6: BT görevlerinin altyapısı
			"NavigationSystem",    // Faz 6: yol bulma
			"AudioMixer",          // Faz 6: submix ve akustik
			"MetasoundEngine"      // Faz 6: MetaSound kaynakları
		});

		// Faz 6-7'de eklenecekler (ilk kullanıldıkları fazda bu listeye girer):
		//   "AudioModulation"                  - bastırılma / tinnitus için Control Bus karışımları
		//   "GeometryCollectionEngine"         - kırılabilir cam (Chaos Destruction)
	}
}
