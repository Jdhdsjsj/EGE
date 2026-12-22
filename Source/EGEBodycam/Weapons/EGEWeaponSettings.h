// EGE Bodycam - silah ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EGEWeaponSettings.generated.h"

/**
 * Editörde: Project Settings > Game > EGE Weapons.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEWeaponSettings]
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Weapons"))
class EGEBODYCAM_API UEGEWeaponSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/**
	 * Oyuncunun silah verisi (UEGEWeaponData türünde bir Data Asset). Boşsa sınıf varsayılanları kullanılır
	 * (5.56 mm karabina).
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Player", meta = (AllowedClasses = "/Script/EGEBodycam.EGEWeaponData"))
	FSoftObjectPath PlayerWeaponData;

	/**
	 * Şarjör kontrolünün sonucu kısa bir süre yazıyla gösterilir ("MAG: ABOUT HALF").
	 * Oyundaki tek kurgu dışı gösterge budur; şarjörü gösteren bir animasyon eklendiğinde kapatılabilir.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Magazine Check")
	bool bShowMagazineCheckText = true;

	/** Yazının ekranda kalma süresi (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Magazine Check", meta = (ClampMin = "0.1"))
	float MagazineCheckTextDuration = 2.5f;
};
