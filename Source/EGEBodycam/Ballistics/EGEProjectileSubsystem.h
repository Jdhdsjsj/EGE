// EGE Bodycam - fiziksel mermi benzetimi.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBallisticsTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "EGEProjectileSubsystem.generated.h"

class UEGEBallisticsSettings;
class UPhysicalMaterial;
class UPrimitiveComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnBulletImpact, const FEGEBulletImpact&);
DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnBulletFlyby, const FEGEBulletFlyby&);

/**
 * Oyundaki bütün mermileri benzeten alt sistem. Anlık isabet (hitscan) yoktur.
 *
 * Her mermi bir aktör değil, küçük bir kayıttır: konum, hız, fişek verisi. Her karede yerçekimi ve hava direnci
 * uygulanır, kat edilen yol Projectile kanalında taranır. Çarpmada:
 *   - hedef IEGEBulletTarget ise soğurulan enerjiyi hedef söyler (canlılar, cam);
 *   - değilse yüzey tablosuna bakılır: dar açıda sekme, yeterli enerji varsa kalınlık ölçülüp delme, yoksa durma.
 * Delip geçen mermi kalan enerjisiyle ve küçük bir sapmayla yoluna devam eder.
 *
 * Ayarlar: Project Settings > Game > EGE Ballistics.
 */
UCLASS()
class EGEBODYCAM_API UEGEProjectileSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/** Bir mermi ateşler. Yön birim vektör olmak zorunda değildir. */
	void FireBullet(const FEGEAmmoSpec& Ammo, const FVector& Origin, const FVector& Direction, AActor* Instigator);

	/** Yakınından mermi geçtiğinde OnBulletFlyby ile haber verilecek aktörü kaydeder (oyuncu, yapay zekâ). */
	void RegisterFlybyListener(AActor* Listener);
	void UnregisterFlybyListener(AActor* Listener);

	/**
	 * Verilen yüzey türünü taşıyan, çalışma anında üretilmiş bir fiziksel materyal döndürür.
	 * Asset'i olmayan kod tabanlı nesneler (kapı, kırılabilir cam) bunu çarpışma bileşenlerine atar.
	 */
	UPhysicalMaterial* GetSurfaceMaterial(EPhysicalSurface Surface);

	int32 GetActiveBulletCount() const { return Bullets.Num() + PendingBullets.Num(); }

	/** Her çarpmada (durma, delme, sekme) yayınlanır. */
	FEGEOnBulletImpact OnBulletImpact;

	/** Bir mermi kayıtlı bir dinleyicinin yakınından geçtiğinde, mermi başına dinleyici başına bir kez yayınlanır. */
	FEGEOnBulletFlyby OnBulletFlyby;

private:
	struct FBullet
	{
		FVector Position = FVector::ZeroVector;

		/** Hız (cm/sn). */
		FVector Velocity = FVector::ZeroVector;

		FEGEAmmoSpec Ammo;
		TWeakObjectPtr<AActor> Instigator;

		float Age = 0.0f;
		float Distance = 0.0f;
		int32 Penetrations = 0;
		int32 Ricochets = 0;

		/** Bu merminin yakın geçişi zaten bildirilen dinleyiciler. */
		TArray<TWeakObjectPtr<AActor>> NotifiedListeners;
	};

	/** Mermiyi bir adım ilerletir. Mermi bittiyse false döndürür. */
	bool StepBullet(FBullet& Bullet, float DeltaTime, const UEGEBallisticsSettings& Settings);

	/**
	 * Çarpmayı çözer ve mermiyi günceller.
	 * @param OutResumePoint Mermi devam ediyorsa yoluna başlayacağı nokta.
	 * @return Mermi devam ediyorsa true.
	 */
	bool ResolveImpact(FBullet& Bullet, const FHitResult& Hit, const UEGEBallisticsSettings& Settings, FVector& OutResumePoint);

	/** Girilen bileşenin arka yüzünü arar. Engel MaxDepth'ten kalınsa false döndürür. */
	bool FindExitPoint(UPrimitiveComponent* Component, const FVector& EntryPoint, const FVector& Direction, float MaxDepth, const UEGEBallisticsSettings& Settings, FVector& OutExitPoint) const;

	void CheckFlybys(FBullet& Bullet, const FVector& SegmentStart, const FVector& SegmentEnd, const UEGEBallisticsSettings& Settings);

	TArray<FBullet> Bullets;

	/** Benzetim sürerken ateşlenen mermiler; bir sonraki karenin başında listeye katılır. */
	TArray<FBullet> PendingBullets;

	TArray<TWeakObjectPtr<AActor>> FlybyListeners;

	UPROPERTY(Transient)
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<UPhysicalMaterial>> SurfaceMaterials;
};
