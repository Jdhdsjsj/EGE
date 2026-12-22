// EGE Bodycam - gövde kamerasının proje genelindeki ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EGEBodycamSettings.generated.h"

/**
 * Asset yolları ve ekran damgası metinleri.
 *
 * Editörde: Project Settings > Game > EGE Bodycam.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEBodycamSettings]
 *
 * Lens, pozlama ve sarsıntı değerleri burada değil, karakterin üzerindeki
 * UEGEBodycamComponent ve UEGECameraMotionComponent bileşenlerindedir.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Bodycam"))
class EGEBODYCAM_API UEGEBodycamSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// --- Lens ---

	/** Lens post-process materyali. Tools/Editor/build_lens_material.py üretir. Boşsa ya da yoksa lens efekti motorun yerleşik ayarlarına düşer. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Lens", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	FSoftObjectPath LensMaterial = FSoftObjectPath(TEXT("/Game/EGE/Camera/M_BodycamLens.M_BodycamLens"));

	// --- Gövde ---

	/** Oyuncunun gövde mesh'i. Boşsa karakter gövdesiz çalışır ve kamera kapsüle bağlı kalır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (AllowedClasses = "/Script/Engine.SkeletalMesh"))
	FSoftObjectPath BodyMesh;

	/** Gövde mesh'inin Animation Blueprint sınıfı (isteğe bağlı). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (MetaClass = "/Script/Engine.AnimInstance"))
	FSoftClassPath BodyAnimClass;

	/** Mesh'in kapsüle göre konumu. Standart manken için ayaklar kapsülün tabanına gelir. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body")
	FVector BodyMeshLocation = FVector(0.0, 0.0, -88.0);

	/** Mesh'in kapsüle göre dönüşü. Standart manken +Y'ye bakar; -90 derece yaw onu ileri çevirir. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body")
	FRotator BodyMeshRotation = FRotator(0.0, -90.0, 0.0);

	/** Kameranın bağlanacağı soket. İskelete editörde eklenir (göğüs kemiğinin önüne). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body")
	FName CameraSocketName = TEXT("bodycam_socket");

	/** Soket yoksa kullanılacak kemik. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body")
	FName CameraFallbackBoneName = TEXT("spine_05");

	/** Kemik yedeğine bağlanıldığında kameranın bileşen uzayındaki ek kayması (cm): göğsün önüne çıkarır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Body")
	FVector CameraFallbackWorldOffset = FVector(14.0, 0.0, 4.0);

	// --- Ekran damgası ---

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FString UnitId = TEXT("TACT-04");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FString CameraId = TEXT("AXON-SIM CAM 02");

	/** Açıkken saat dilimi farkı işletim sisteminden okunur; kapalıyken aşağıdaki değer kullanılır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	bool bUseSystemUtcOffset = true;

	/** UTC farkı (dakika). 180 = +0300. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (EditCondition = "!bUseSystemUtcOffset", ClampMin = "-720", ClampMax = "840"))
	int32 UtcOffsetMinutes = 180;

	/** Görev başındaki pil yüzdesi. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (ClampMin = "1.0", ClampMax = "100.0"))
	float BatteryStartPercent = 87.0f;

	/** Tam dolu pilin dayanma süresi (dakika). Gösterge bu hızla azalır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (ClampMin = "1.0"))
	float BatteryLifeMinutes = 480.0f;

	/** REC ışığının bir yanıp sönme döngüsü (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (ClampMin = "0.1"))
	float RecBlinkPeriod = 1.0f;

	/** Döngünün ne kadarında ışığın yandığı (0-1). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (ClampMin = "0.05", ClampMax = "0.95"))
	float RecBlinkDuty = 0.5f;

	/** Damganın ekranın sağ üst köşesine uzaklığı (piksel, 1080p ölçeğinde). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (ClampMin = "0.0"))
	float OverlayMargin = 36.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay", meta = (ClampMin = "6", ClampMax = "48"))
	int32 OverlayFontSize = 15;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FLinearColor OverlayTextColor = FLinearColor(0.92f, 0.92f, 0.92f, 0.95f);

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Overlay")
	FLinearColor RecColor = FLinearColor(0.95f, 0.04f, 0.04f, 1.0f);
};
