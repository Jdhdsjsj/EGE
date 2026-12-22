// EGE Bodycam - silah durumları.

#pragma once

#include "CoreMinimal.h"
#include "EGEWeaponTypes.generated.h"

/** Silahın tutuluş biçimi. */
UENUM(BlueprintType)
enum class EEGEWeaponStance : uint8
{
	/** Namlu yere bakar. Koşarken ve güvenli hareket ederken. Ateş etmek için önce silah kaldırılır. */
	LowReady,

	/** Silah göğüs hizasında, ileri bakar. Varsayılan çatışma duruşu. */
	HighReady,

	/** Nişan almadan, silahı ileri uzatarak ateş. Yakın mesafe için; isabet düşük. */
	PointShooting,

	/** Gez-arpacık ya da optikten nişan. Serbest nişan alanı daralır, salınım azalır. */
	ADS
};

/** Atış seçici. */
UENUM(BlueprintType)
enum class EEGEFireMode : uint8
{
	Safe,
	Semi,
	Auto
};

/** Silahla yapılan, ateşi engelleyen süreli iş. */
UENUM(BlueprintType)
enum class EEGEWeaponAction : uint8
{
	None,

	/** Şarjör yeleğe geri konur, en dolu yedek takılır. Yavaş. */
	TacticalReload,

	/** Şarjör yere bırakılır (içindeki mermiler kaybedilir), yedek takılır. Hızlı. */
	FastReload,

	/** Şarjör çıkarılıp ağırlığına bakılır. */
	MagazineCheck
};

/** Şarjör kontrolünde oyuncunun edindiği kaba bilgi. Sayı verilmez. */
UENUM(BlueprintType)
enum class EEGEMagazineEstimate : uint8
{
	Empty,
	NearlyEmpty,
	Low,
	Half,
	NearlyFull,
	Full
};

/** Kameraya göre bir silah pozu. */
USTRUCT(BlueprintType)
struct FEGEWeaponPose
{
	GENERATED_BODY()

	/** Kamera uzayında konum (cm): X ileri, Y sağ, Z yukarı. Gövde kamerası göğüstedir; nişan pozu kameranın üstündedir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pose")
	FVector Location = FVector::ZeroVector;

	/** Kamera uzayında dönüş (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pose")
	FRotator Rotation = FRotator::ZeroRotator;

	/** Bu pozda el titremesi ve yürüyüş salınımının çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pose", meta = (ClampMin = "0.0"))
	float SwayScale = 1.0f;

	/** Bu pozda geri tepmenin çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pose", meta = (ClampMin = "0.0"))
	float RecoilScale = 1.0f;
};
