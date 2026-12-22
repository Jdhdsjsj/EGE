// EGE Bodycam - hasar ve yaralanma veri yapıları.

#pragma once

#include "CoreMinimal.h"
#include "EGEHealthTypes.generated.h"

class AActor;

/** Hasarın ayrı ayrı izlendiği vücut bölgeleri. */
UENUM(BlueprintType)
enum class EEGEBodyRegion : uint8
{
	Head,
	Chest,
	Abdomen,
	LeftArm,
	RightArm,
	LeftLeg,
	RightLeg
};

/** Bölge sayısı; bölgeye göre dizinlenen diziler bu boyuttadır. */
inline constexpr int32 EGEBodyRegionCount = 7;
static_assert(static_cast<int32>(EEGEBodyRegion::RightLeg) + 1 == EGEBodyRegionCount, "EGEBodyRegionCount, EEGEBodyRegion ile ayni olmali");

UENUM(BlueprintType)
enum class EEGEVitalState : uint8
{
	Healthy,

	/** Yaralı ama işlevsel. Kendiliğinden iyileşme yoktur. */
	Wounded,

	/** Bilinç kapalı ya da hareket edemez durumda; ölmedi. */
	Incapacitated,

	Dead
};

UENUM(BlueprintType)
enum class EEGETreatment : uint8
{
	None,

	/** Bir yaranın kanamasını durdurur. Yavaş. */
	Bandage,

	/** Bir uzuvdaki bütün kanamayı keser. Hızlı; uzvun işlevini düşürür. */
	Tourniquet
};

/** Bir vücut bölgesinin ayarları. */
USTRUCT(BlueprintType)
struct FEGERegionSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	/** Merminin bu bölgede kat ettiği doku kalınlığı (cm). Soğurulan enerji bununla sınırlıdır; fazlası arkadan çıkar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region", meta = (ClampMin = "1.0"))
	float ThicknessCm = 25.0f;

	/** Dokuda soğurulan her joule'ün verdiği hasar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region", meta = (ClampMin = "0.0"))
	float DamagePerJoule = 0.12f;

	/** Her hasar puanının yol açtığı kan kaybı hızı (kan hacmi oranı / saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region", meta = (ClampMin = "0.0"))
	float BleedPerDamage = 0.00009f;

	/** Sağlığı sıfıra inince ölüm (baş, göğüs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region")
	bool bVital = false;

	/** Turnike uygulanabilir (kol, bacak). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Region")
	bool bLimb = false;
};

/** Açık bir yara. */
struct FEGEWound
{
	EEGEBodyRegion Region = EEGEBodyRegion::Chest;

	/** Kan kaybı hızı (kan hacmi oranı / saniye). */
	float BleedRate = 0.0f;

	/** Bandajlandı; artık kanamıyor. */
	bool bBandaged = false;
};

/** Bir hasar olayının duyurusu. */
struct FEGEDamageInfo
{
	EEGEBodyRegion Region = EEGEBodyRegion::Chest;
	float Damage = 0.0f;

	/** Merminin bıraktığı enerji (joule); mermi dışı hasarda sıfır. */
	float EnergyAbsorbed = 0.0f;

	/** Mermi yelekte kaldı; hasar künt travmadır. */
	bool bStoppedByArmor = false;

	FVector HitLocation = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	TWeakObjectPtr<AActor> Instigator;
};
