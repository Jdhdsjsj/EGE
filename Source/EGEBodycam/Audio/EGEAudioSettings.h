// EGE Bodycam - ses ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EGEAudioSettings.generated.h"

/** Oyunun ses kaynakları. Her biri Content/EGE/Audio altında aynı adlı bir SoundWave'dir (SW_...). */
UENUM(BlueprintType)
enum class EEGESound : uint8
{
	GunshotRifleClose,
	GunshotRifleDistant,
	GunshotPistolClose,
	GunshotPistolDistant,
	BulletCrack,
	ImpactHard,
	ImpactMetal,
	ImpactSoft,
	Ricochet,
	FootstepHard,
	FootstepMetal,
	FootstepSoft,
	FootstepDebris,
	FootstepWater,
	DoorCreak,
	DoorSlam,
	DoorBreach,
	DoorRattle,
	Casing,
	Equipment,
	Heartbeat,
	TinnitusLoop,
	RadioSquelch,
	VoiceShoutA,
	VoiceShoutB,
	GlassBreak,
	BreakerClunk,
	LightPop,
	RainLoop
};

/** Mesafeyle azalma ve ses düzeyi bu sınıflara göre ayarlanır. */
UENUM(BlueprintType)
enum class EEGESoundCategory : uint8
{
	Gunshot,
	Crack,
	Impact,
	Footstep,
	Door,
	Small,
	Voice
};

USTRUCT(BlueprintType)
struct FEGESoundCategorySettings
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Category", meta = (ClampMin = "0.0"))
	float Volume = 1.0f;

	/** Bu mesafeye kadar ses tam düzeydedir (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Category", meta = (ClampMin = "0.0"))
	float InnerRadius = 100.0f;

	/** İç yarıçaptan sonra sesin duyulmaz olduğu mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Category", meta = (ClampMin = "1.0"))
	float FalloffDistance = 3000.0f;
};

/**
 * Editörde: Project Settings > Game > EGE Audio.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEAudioSettings]
 *
 * Ses dosyaları Tools/Editor/build_audio.py ile sentezlenip içe aktarılır (yer tutucu). Gerçek kayıtlar
 * aynı adla Content/EGE/Audio altına konur ya da aşağıdaki yollar değiştirilir.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Audio"))
class EGEBODYCAM_API UEGEAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UEGEAudioSettings();

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (AllowedClasses = "/Script/Engine.SoundBase"))
	TMap<EEGESound, FSoftObjectPath> Sounds;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mix")
	TMap<EEGESoundCategory, FEGESoundCategorySettings> Categories;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mix", meta = (ClampMin = "0.0"))
	float MasterVolume = 1.0f;

	/** Her çalışta perdenin rastgele oynama oranı; aynı ses art arda aynı duyulmaz. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mix", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float PitchVariation = 0.06f;

	// --- Yayılma ---

	/** Sesler dinleyiciye ses hızıyla ulaşır (Project Settings > EGE Ballistics > Speed Of Sound). Bundan kısa gecikmeler uygulanmaz (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Propagation", meta = (ClampMin = "0.0"))
	float MinPropagationDelay = 0.02f;

	/** Bu mesafeden uzaktaki silah sesi boğuk, uzun kuyruklu kayıtla çalınır (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Propagation", meta = (ClampMin = "0.0"))
	float DistantGunshotDistance = 4000.0f;

	/** Gürültüsü bundan büyük silah sesleri tüfek, küçükleri tabanca kaydıyla çalınır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Propagation", meta = (ClampMin = "0.0"))
	float RifleLoudnessThreshold = 5.0f;

	/** Duvar arkasındaki sesler: alçak geçiren süzgecin kesim frekansı (Hz) ve ses düzeyi çarpanı. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Propagation", meta = (ClampMin = "20.0"))
	float OcclusionLowPassFrequency = 1400.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Propagation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OcclusionVolume = 0.55f;

	// --- İç / dış mekân akustiği ---

	/** Dinleyicinin üstünde bu yüksekliğe kadar tavan varsa iç mekândadır (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "10.0"))
	float CeilingProbeHeight = 1500.0f;

	/** İç / dış mekân denetiminin aralığı (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "0.05"))
	float AcousticsInterval = 0.3f;

	/** İç mekân: kısa, yoğun yansıma. Dış mekân: uzun, seyrek kuyruk. Sönüm süresi saniyedir. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "0.1"))
	float InteriorDecayTime = 0.9f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InteriorReverbVolume = 0.6f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "0.1"))
	float ExteriorDecayTime = 2.8f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExteriorReverbVolume = 0.3f;

	/** İç ve dış mekân arasında geçiş süresi (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Acoustics", meta = (ClampMin = "0.0"))
	float ReverbFadeTime = 0.6f;

	// --- Beden ---

	/** Nabız bunun üstündeyken kalp atışı duyulur (atım/dakika). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "30.0"))
	float HeartbeatAudibleRate = 95.0f;

	/** Kalp atışının tam duyulduğu nabız (atım/dakika). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "30.0"))
	float HeartbeatFullRate = 150.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "0.0"))
	float HeartbeatVolume = 0.9f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "0.0"))
	float TinnitusVolume = 0.5f;

	// --- Ortam ---

	/** Gövde kamerasının telsizinden ara sıra gelen cızırtı. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience")
	bool bRadioChatter = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience", meta = (ClampMin = "1.0"))
	float RadioIntervalMin = 18.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience", meta = (ClampMin = "1.0"))
	float RadioIntervalMax = 55.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience", meta = (ClampMin = "0.0"))
	float RadioVolume = 0.25f;

	/** Yağmurun dışarıda ve içeride ses düzeyi; geçiş hızı (1/saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience", meta = (ClampMin = "0.0"))
	float RainExteriorVolume = 0.8f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience", meta = (ClampMin = "0.0"))
	float RainInteriorVolume = 0.2f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ambience", meta = (ClampMin = "0.1"))
	float RainFadeSpeed = 1.5f;

	// --- Sesin şiddeti ---

	/** Mermi isabetinde tam ses düzeyine karşılık gelen enerji (joule). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mix", meta = (ClampMin = "1.0"))
	float ImpactReferenceEnergy = 1500.0f;

	/** İsabet ve adım seslerinin en düşük ses düzeyi çarpanı. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mix", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinEventVolume = 0.3f;

	/** Adım zemini aranırken aşağı doğru bakılan mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mix", meta = (ClampMin = "1.0"))
	float FootstepSurfaceProbe = 80.0f;
};
