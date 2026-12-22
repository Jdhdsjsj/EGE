// EGE Bodycam - balistik veri yapıları.

#pragma once

#include "CoreMinimal.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Engine/HitResult.h"
#include "EGEBallisticsTypes.generated.h"

class AActor;

/** Bir fişek türünün dış balistiği ve delme gücü. */
USTRUCT(BlueprintType)
struct FEGEAmmoSpec
{
	GENERATED_BODY()

	/** Kayıt ve hata ayıklama için ad. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo")
	FName Caliber = TEXT("5.56x45");

	/** Çekirdek kütlesi (gram). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "0.1"))
	float MassGrams = 4.0f;

	/** Çekirdek çapı (milimetre). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "1.0"))
	float DiameterMm = 5.7f;

	/** Namlu çıkış hızı (metre/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "10.0"))
	float MuzzleVelocityMps = 910.0f;

	/** Hava direnci katsayısı (Cd). Sivri tüfek çekirdeği 0.3, küt tabanca çekirdeği 0.45 dolayındadır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "0.01"))
	float DragCoefficient = 0.3f;

	/**
	 * Delme gücü çarpanı. Yüzey tablosundaki enerji kayıpları 1.0 için yazılmıştır (5.56 tam metal gömlek);
	 * küçük değer aynı malzemede daha çok enerji kaybettirir (9 mm için 0.6 dolayı).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo", meta = (ClampMin = "0.05"))
	float PenetrationFactor = 1.0f;

	/** Çekirdeğin kinetik enerjisi (joule), verilen hızda (metre/saniye). */
	float GetEnergyJoules(const float SpeedMps) const
	{
		return 0.5f * (MassGrams / 1000.0f) * SpeedMps * SpeedMps;
	}
};

/** Bir yüzey türünün mermiye tepkisi. */
USTRUCT(BlueprintType)
struct FEGESurfaceBallistics
{
	GENERATED_BODY()

	/** Hiçbir mermi geçemez (kalın çelik, zemin). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface")
	bool bStopsAll = false;

	/** Yüzeye girerken kalınlıktan bağımsız kaybedilen enerji (joule). Sac ve yelek gibi ince, sert katmanlar için. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0.0"))
	float EntryEnergyLoss = 0.0f;

	/** Malzemenin her santimetresinde kaybedilen enerji (joule/cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0.0"))
	float EnergyLossPerCm = 400.0f;

	/** Mermi yüzeye bundan dar bir açıyla (yüzey düzleminden ölçülür, derece) gelirse sekebilir. 0 = hiç sekmez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float RicochetMaxAngle = 12.0f;

	/** Tam sıyırma açısında sekme olasılığı (0-1); açı büyüdükçe sıfıra iner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RicochetChance = 0.7f;

	/** Seken merminin koruduğu enerji oranı (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RicochetEnergyRetention = 0.4f;

	/** Delip geçen ya da seken merminin yönündeki rastgele sapma (derece, koni yarı açısı). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Surface", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float DeviationDegrees = 2.0f;
};

/** Merminin bir hedefe çarptığı an. IEGEBulletTarget::ReceiveBulletHit'e verilir. */
struct FEGEBulletHit
{
	FHitResult Hit;

	/** Merminin çarpma anındaki yönü (birim vektör). */
	FVector Direction = FVector::ForwardVector;

	/** Çarpma anındaki kinetik enerji (joule). */
	float EnergyJoules = 0.0f;

	/** Çarpma anındaki hız (metre/saniye). */
	float SpeedMps = 0.0f;

	FEGEAmmoSpec Ammo;

	/** Mermiyi atan aktör. */
	TWeakObjectPtr<AActor> Instigator;
};

/** Bir çarpmanın sonucu. */
enum class EEGEImpactResult : uint8
{
	/** Mermi durdu. */
	Stopped,

	/** Mermi delip geçti, yoluna devam ediyor. */
	Penetrated,

	/** Mermi sekti. */
	Ricocheted
};

/** Bir çarpmanın duyurusu: isabet efekti, ses, kırılabilir nesneler bunu dinler. */
struct FEGEBulletImpact
{
	FHitResult Hit;
	FVector Direction = FVector::ForwardVector;
	EPhysicalSurface Surface = SurfaceType_Default;
	EEGEImpactResult Result = EEGEImpactResult::Stopped;

	/** Çarpma anındaki enerji (joule). */
	float EnergyJoules = 0.0f;

	/** Çarpmada kaybedilen enerji (joule). */
	float EnergyLostJoules = 0.0f;

	/** Delip geçtiyse çıkış noktası. */
	FVector ExitPoint = FVector::ZeroVector;

	TWeakObjectPtr<AActor> Instigator;
};

/** Bir merminin kayıtlı bir dinleyicinin yakınından geçişi: baskılanma ve mermi ıslığı bunu dinler. */
struct FEGEBulletFlyby
{
	TWeakObjectPtr<AActor> Listener;

	/** Mermi yolunun dinleyiciye en yakın noktası. */
	FVector ClosestPoint = FVector::ZeroVector;

	/** Dinleyiciye en yakın mesafe (cm). */
	float Distance = 0.0f;

	/** Geçiş anındaki hız (metre/saniye). */
	float SpeedMps = 0.0f;

	/** Mermi ses hızından hızlıysa şok dalgası (çatlama) duyulur. */
	bool bSupersonic = false;

	TWeakObjectPtr<AActor> Instigator;
};
