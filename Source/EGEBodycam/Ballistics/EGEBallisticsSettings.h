// EGE Bodycam - balistik ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBallisticsTypes.h"
#include "Engine/DeveloperSettings.h"
#include "EGEBallisticsSettings.generated.h"

/**
 * Mermi benzetiminin ortam sabitleri ve yüzey tablosu.
 *
 * Editörde: Project Settings > Game > EGE Ballistics.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEBallisticsSettings]
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Ballistics"))
class EGEBODYCAM_API UEGEBallisticsSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UEGEBallisticsSettings();

	/** Yüzey türünün tepkisini döndürür; tabloda yoksa DefaultSurface. */
	const FEGESurfaceBallistics& GetSurface(EPhysicalSurface Surface) const;

	// --- Ortam ---

	/** Yerçekimi ivmesi (cm/sn²). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Environment", meta = (ClampMin = "0.0"))
	float Gravity = 981.0f;

	/** Hava yoğunluğu (kg/m³). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Environment", meta = (ClampMin = "0.0"))
	float AirDensity = 1.225f;

	/** Ses hızı (metre/saniye). Bundan hızlı mermiler çatlama sesi üretir. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Environment", meta = (ClampMin = "1.0"))
	float SpeedOfSound = 343.0f;

	// --- Benzetim ---

	/** Bir benzetim adımının en uzun süresi (saniye). Kare süresi bundan uzunsa adım bölünür. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0.001"))
	float MaxStepSeconds = 0.0083f;

	/** Merminin en uzun ömrü (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0.1"))
	float MaxLifetime = 4.0f;

	/** Merminin en uzun yolu (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "100.0"))
	float MaxDistance = 100000.0f;

	/** Bu hızın altına düşen mermi benzetimden çıkarılır (metre/saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "1.0"))
	float MinSpeed = 40.0f;

	/** Bu enerjinin altına düşen mermi benzetimden çıkarılır (joule). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0.0"))
	float MinEnergy = 15.0f;

	/** Bir merminin bir karede işleyebileceği en çok çarpma (delme + sekme zinciri). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "1"))
	int32 MaxImpactsPerStep = 6;

	/** Mermi, atan kişiye ancak bu mesafeyi geçtikten sonra çarpabilir (cm). Seken mermi geri dönebilir. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation", meta = (ClampMin = "0.0"))
	float SelfIgnoreDistance = 150.0f;

	/** Basit çarpışma yerine üçgen düzeyinde tarama. Kalınlık ölçümü basit çarpışmada daha tutarlıdır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Simulation")
	bool bTraceComplex = false;

	// --- Delme ve sekme ---

	/** Bir merminin delebileceği en çok engel. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration", meta = (ClampMin = "0"))
	int32 MaxPenetrations = 4;

	/** Bir merminin en çok sekme sayısı. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration", meta = (ClampMin = "0"))
	int32 MaxRicochets = 2;

	/** Çıkış noktası aranırken bakılan en büyük kalınlık (cm). Bundan kalın engeller delinmez. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration", meta = (ClampMin = "1.0"))
	float MaxPenetrationDepth = 120.0f;

	/** Arka yüzü bulunamayan (tek yüzlü ya da basit çarpışması olmayan) engeller için varsayılan kalınlık (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration", meta = (ClampMin = "0.0"))
	float UnknownThickness = 5.0f;

	/** Delen ya da seken mermi yüzeyden bu kadar uzakta yoluna devam eder (cm); aynı yüzeye yeniden çarpmasın. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration", meta = (ClampMin = "0.01"))
	float SurfaceOffset = 0.5f;

	/** Fizik benzetimli nesnelere aktarılan momentumun çarpanı. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration", meta = (ClampMin = "0.0"))
	float ImpulseScale = 1.0f;

	/** Yüzey türüne göre tepki tablosu. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration")
	TMap<TEnumAsByte<EPhysicalSurface>, FEGESurfaceBallistics> Surfaces;

	/** Fiziksel materyali olmayan ya da tabloda bulunmayan yüzeyler. Varsayılan: beton gibi davranır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Penetration")
	FEGESurfaceBallistics DefaultSurface;

	// --- Yakın geçiş ve ses ---

	/** Mermi kayıtlı bir dinleyicinin bu kadar yakınından geçerse yakın geçiş olayı üretilir (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Flyby", meta = (ClampMin = "0.0"))
	float FlybyRadius = 250.0f;

	/** Mermi isabetinin gürültüsü (yapay zekâ işitmesi). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0.0"))
	float ImpactNoiseLoudness = 0.8f;

	/** Mermi isabetinin duyulabildiği en uzak mesafe (cm). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Noise", meta = (ClampMin = "0.0"))
	float ImpactNoiseRange = 2000.0f;

	// --- Hata ayıklama ---

	/** Mermi yollarını ve çarpma noktalarını çizer (Shipping derlemesinde etkisizdir). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug")
	bool bDebugDraw = false;

	/** Hata ayıklama çizgilerinin ekranda kalma süresi (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Debug", meta = (ClampMin = "0.0"))
	float DebugDrawDuration = 6.0f;
};
