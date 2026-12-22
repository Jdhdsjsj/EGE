// EGE Bodycam - ses ayarları.

#include "Audio/EGEAudioSettings.h"

namespace
{
	FSoftObjectPath SoundPath(const TCHAR* AssetName)
	{
		return FSoftObjectPath(FString::Printf(TEXT("/Game/EGE/Audio/%s.%s"), AssetName, AssetName));
	}

	FEGESoundCategorySettings MakeCategory(const float Volume, const float InnerRadius, const float FalloffDistance)
	{
		FEGESoundCategorySettings Settings;
		Settings.Volume = Volume;
		Settings.InnerRadius = InnerRadius;
		Settings.FalloffDistance = FalloffDistance;
		return Settings;
	}
}

UEGEAudioSettings::UEGEAudioSettings()
{
	// Adlar Tools/Editor/ege_synth.py içindeki SOUNDS listesiyle aynıdır.
	Sounds.Add(EEGESound::GunshotRifleClose, SoundPath(TEXT("SW_Gunshot_Rifle_Close")));
	Sounds.Add(EEGESound::GunshotRifleDistant, SoundPath(TEXT("SW_Gunshot_Rifle_Distant")));
	Sounds.Add(EEGESound::GunshotPistolClose, SoundPath(TEXT("SW_Gunshot_Pistol_Close")));
	Sounds.Add(EEGESound::GunshotPistolDistant, SoundPath(TEXT("SW_Gunshot_Pistol_Distant")));
	Sounds.Add(EEGESound::BulletCrack, SoundPath(TEXT("SW_BulletCrack")));
	Sounds.Add(EEGESound::ImpactHard, SoundPath(TEXT("SW_Impact_Hard")));
	Sounds.Add(EEGESound::ImpactMetal, SoundPath(TEXT("SW_Impact_Metal")));
	Sounds.Add(EEGESound::ImpactSoft, SoundPath(TEXT("SW_Impact_Soft")));
	Sounds.Add(EEGESound::Ricochet, SoundPath(TEXT("SW_Ricochet")));
	Sounds.Add(EEGESound::FootstepHard, SoundPath(TEXT("SW_Footstep_Hard")));
	Sounds.Add(EEGESound::FootstepMetal, SoundPath(TEXT("SW_Footstep_Metal")));
	Sounds.Add(EEGESound::FootstepSoft, SoundPath(TEXT("SW_Footstep_Soft")));
	Sounds.Add(EEGESound::FootstepDebris, SoundPath(TEXT("SW_Footstep_Debris")));
	Sounds.Add(EEGESound::FootstepWater, SoundPath(TEXT("SW_Footstep_Water")));
	Sounds.Add(EEGESound::DoorCreak, SoundPath(TEXT("SW_Door_Creak")));
	Sounds.Add(EEGESound::DoorSlam, SoundPath(TEXT("SW_Door_Slam")));
	Sounds.Add(EEGESound::DoorBreach, SoundPath(TEXT("SW_Door_Breach")));
	Sounds.Add(EEGESound::DoorRattle, SoundPath(TEXT("SW_Door_Rattle")));
	Sounds.Add(EEGESound::Casing, SoundPath(TEXT("SW_Casing")));
	Sounds.Add(EEGESound::Equipment, SoundPath(TEXT("SW_Equipment")));
	Sounds.Add(EEGESound::Heartbeat, SoundPath(TEXT("SW_Heartbeat")));
	Sounds.Add(EEGESound::TinnitusLoop, SoundPath(TEXT("SW_Tinnitus_Loop")));
	Sounds.Add(EEGESound::RadioSquelch, SoundPath(TEXT("SW_Radio_Squelch")));
	Sounds.Add(EEGESound::VoiceShoutA, SoundPath(TEXT("SW_Voice_Shout_A")));
	Sounds.Add(EEGESound::VoiceShoutB, SoundPath(TEXT("SW_Voice_Shout_B")));
	Sounds.Add(EEGESound::GlassBreak, SoundPath(TEXT("SW_Glass_Break")));
	Sounds.Add(EEGESound::BreakerClunk, SoundPath(TEXT("SW_Breaker_Clunk")));
	Sounds.Add(EEGESound::LightPop, SoundPath(TEXT("SW_Light_Pop")));
	Sounds.Add(EEGESound::RainLoop, SoundPath(TEXT("SW_Rain_Loop")));

	// Sütunlar: ses düzeyi, iç yarıçap (cm), azalma mesafesi (cm).
	Categories.Add(EEGESoundCategory::Gunshot, MakeCategory(1.0f, 400.0f, 16000.0f));
	Categories.Add(EEGESoundCategory::Crack, MakeCategory(0.9f, 100.0f, 2500.0f));
	Categories.Add(EEGESoundCategory::Impact, MakeCategory(0.8f, 100.0f, 4500.0f));
	Categories.Add(EEGESoundCategory::Footstep, MakeCategory(0.55f, 80.0f, 1800.0f));
	Categories.Add(EEGESoundCategory::Door, MakeCategory(0.85f, 150.0f, 3500.0f));
	Categories.Add(EEGESoundCategory::Small, MakeCategory(0.5f, 60.0f, 1200.0f));
	Categories.Add(EEGESoundCategory::Voice, MakeCategory(0.8f, 150.0f, 4000.0f));
}
