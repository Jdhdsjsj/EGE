// EGE Bodycam - yapay zekâ için konum sorguları.

#pragma once

#include "CoreMinimal.h"
#include "EGETacticalQuery.generated.h"

class AActor;
class UWorld;

/** Siper ve kuşatma aramasının ayarları. */
USTRUCT(BlueprintType)
struct FEGETacticalQuerySettings
{
	GENERATED_BODY()

	/** Aday noktaların dizildiği halkaların en küçük ve en büyük yarıçapı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "50.0"))
	float MinRadius = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "50.0"))
	float MaxRadius = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "1"))
	int32 RingCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "4"))
	int32 PointsPerRing = 12;

	/** Görüş denetiminde kullanılan göğüs yüksekliği (cm, zeminden). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "10.0"))
	float ChestHeight = 120.0f;

	/** Siperin kenarından bakmak için yana atılan adım (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "10.0"))
	float PeekOffset = 75.0f;

	/** Siper tehdide bundan yakın olamaz (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "0.0"))
	float MinThreatDistance = 350.0f;

	/** Puanlama: uzaklığın her metresi için ceza. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "0.0"))
	float DistancePenaltyPerMeter = 1.0f;

	/** Puanlama: kenarından ateş edilebilen sipere verilen ödül. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "0.0"))
	float PeekBonus = 6.0f;

	/** Kuşatma noktasının hedefe uzaklığı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "100.0"))
	float FlankRadius = 800.0f;

	/** Kuşatma noktasının, hedefe giden doğrultudan sapma açısı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query", meta = (ClampMin = "10.0", ClampMax = "170.0"))
	float FlankAngle = 80.0f;

	/** Aday noktanın yürünebilir zemine oturtulurken aranan kutunun yarı boyutu (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Query")
	FVector NavProjectionExtent = FVector(80.0, 80.0, 150.0);
};

/**
 * Davranış kodunun kullandığı uzamsal sorgular: görüş hattı, siper, kenardan bakma noktası, kuşatma noktası.
 * Hepsi durumsuzdur; adaylar yürünebilir zemine (NavMesh) oturtulur.
 */
namespace EGETacticalQuery
{
	/** İki nokta arasında görüş engeli yoksa true. İki aktör taramadan hariç tutulur. */
	EGEBODYCAM_API bool HasLineOfSight(const UWorld* World, const FVector& From, const FVector& To, const AActor* IgnoreA, const AActor* IgnoreB);

	/** Tehditten görünmeyen, en yakın ve tercihen kenarından ateş edilebilen noktayı bulur. */
	EGEBODYCAM_API bool FindCover(const UWorld* World, const AActor* Querier, const AActor* Threat, const FVector& ThreatLocation, const FEGETacticalQuerySettings& Settings, FVector& OutLocation);

	/** Verilen noktanın sağında ya da solunda, tehdidi gören bir kenar noktası bulur. */
	EGEBODYCAM_API bool FindPeekPoint(const UWorld* World, const AActor* Querier, const AActor* Threat, const FVector& CoverLocation, const FVector& ThreatLocation, const FEGETacticalQuerySettings& Settings, FVector& OutLocation);

	/** Tehdidin yanında, yürünebilir bir kuşatma noktası bulur. bPreferRight yan tercihini belirler; olmazsa öbür yan denenir. */
	EGEBODYCAM_API bool FindFlankPoint(const UWorld* World, const FVector& Origin, const FVector& ThreatLocation, bool bPreferRight, const FEGETacticalQuerySettings& Settings, FVector& OutLocation);
}
