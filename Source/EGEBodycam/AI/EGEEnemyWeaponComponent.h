// EGE Bodycam - düşmanın silahı.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBallisticsTypes.h"
#include "Components/ActorComponent.h"
#include "EGEEnemyWeaponComponent.generated.h"

class UPointLightComponent;

DECLARE_MULTICAST_DELEGATE(FEGEOnEnemyWeaponEvent);

/**
 * Yapay zekânın kullandığı sade silah: kısa seriler, nişan hatası, şarjör, namlu alevi.
 *
 * Oyuncunun silahındaki prosedürel kinematik burada yoktur; mermiler aynı balistik alt sisteminden geçer,
 * yani düşman ateşi de delme, sekme ve baskılanma kurallarına uyar. İsabet oranı bir zar atışı değildir:
 * nişan hatası (koni) hareket, yaralanma, baskılanma ve kör ateşle büyür.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGEEnemyWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEGEEnemyWeaponComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Hedefe ateş etmeye başlar ya da hedefi günceller.
	 * @param ErrorScale   Nişan hatasının çarpanı (1 = sakin, durarak).
	 * @param MuzzleOffset Namlunun gövdeye göre ek kayması (dünya uzayı); siperin kenarından kör ateş için.
	 */
	void FireAt(const FVector& TargetLocation, float ErrorScale, const FVector& MuzzleOffset);

	void StopFiring();
	void StartReload();

	bool IsFiring() const { return bFiring; }
	bool IsReloading() const { return ReloadTimeRemaining > 0.0f; }
	bool IsEmpty() const { return RoundsInMagazine <= 0; }
	int32 GetRoundsInMagazine() const { return RoundsInMagazine; }

	/** Namlunun dünya konumu (ek kayma hariç). */
	FVector GetMuzzleLocation() const;

	FEGEOnEnemyWeaponEvent OnFired;
	FEGEOnEnemyWeaponEvent OnReloadStarted;

	/** Fişek. Varsayılan: 9 mm tabanca. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FEGEAmmoSpec Ammo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "30.0"))
	float RoundsPerMinute = 380.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "1"))
	int32 MagazineCapacity = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.1"))
	float ReloadTime = 2.6f;

	/** Bir serideki en az ve en çok atış. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "1"))
	int32 BurstMin = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "1"))
	int32 BurstMax = 3;

	/** Seriler arasındaki en kısa ve en uzun bekleme (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float BurstPauseMin = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float BurstPauseMax = 1.3f;

	/** Sakin ve durarak yapılan atışın nişan hatası (derece, koni yarı açısı). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float BaseAimError = 2.0f;

	/** Namlunun gövde merkezine göre konumu (cm): X ileri, Y sağ, Z yukarı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FVector MuzzleOffset = FVector(55.0, 12.0, 45.0);

	/** Silah sesinin gürültüsü. Ses sistemi 5'in altını tabanca, üstünü tüfek sesiyle çalar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float GunshotLoudness = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float GunshotRange = 9000.0f;

	/** Namlu alevinin ışık şiddeti (kandela), yarıçapı (cm) ve süresi (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.0"))
	float MuzzleFlashIntensity = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "1.0"))
	float MuzzleFlashRadius = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon", meta = (ClampMin = "0.005"))
	float MuzzleFlashDuration = 0.035f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FLinearColor MuzzleFlashColor = FLinearColor(1.0f, 0.72f, 0.38f);

protected:
	virtual void BeginPlay() override;

private:
	void FireShot();

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> MuzzleFlash;

	FVector Target = FVector::ZeroVector;
	FVector ExtraMuzzleOffset = FVector::ZeroVector;
	float AimErrorScale = 1.0f;

	bool bFiring = false;
	int32 RoundsInMagazine = 0;
	int32 ShotsLeftInBurst = 0;
	float TimeUntilNextShot = 0.0f;
	float ReloadTimeRemaining = 0.0f;
	float MuzzleFlashTimeRemaining = 0.0f;
};
