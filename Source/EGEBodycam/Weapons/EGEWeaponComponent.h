// EGE Bodycam - silah bileşeni.

#pragma once

#include "CoreMinimal.h"
#include "Camera/EGESpring.h"
#include "Components/SceneComponent.h"
#include "Weapons/EGEWeaponTypes.h"
#include "EGEWeaponComponent.generated.h"

class UEGEBodycamComponent;
class UEGECameraMotionComponent;
class UEGECharacterMovementComponent;
class UEGEWeaponData;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
struct FEGEWeaponPose;

DECLARE_MULTICAST_DELEGATE_TwoParams(FEGEOnWeaponFired, const FVector& /*MuzzleLocation*/, const FVector& /*Direction*/);
DECLARE_MULTICAST_DELEGATE(FEGEOnWeaponDryFire);
DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnWeaponAction, EEGEWeaponAction);
DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnMagazineChecked, EEGEMagazineEstimate);

/**
 * Oyuncunun silahı: serbest nişan, prosedürel kinematik, atış, şarjör, fener ve lazer.
 *
 * Bileşen silahın köküdür ve gövde kamerasına bağlıdır; her karede kameraya göre konumunu kendisi hesaplar:
 *
 *   - Serbest nişan: bakış girdisi önce silahı döndürür. Silah, ekranın ortasındaki serbest alanın kenarına
 *     gelince artan girdi kamerayı (gövdeyi) döndürür. Nişanda serbest alan daralır.
 *   - Kinematik: hedef poz (duruşa göre) iki yay-sönümleyiciyle izlenir; silah ağırdır, girdinin gerisinde kalır.
 *     El titremesi, yürüyüş salınımı ve yorgunluk hedefe eklenir.
 *   - Duvar: namlunun önü kapalıysa silah geri çekilir ve yukarı döner; fazla çekilmişse ateş edilemez.
 *   - Atış: mermi, ekranın ortasından değil namlunun baktığı yönden çıkar. Nişangâh yoktur.
 *     Her atış namluyu kalıcı olarak kaldırır; oyuncu fareyle dengeler.
 *   - Şarjör: sayaç yoktur. Kısa basış taktik değişim, çift basış hızlı değişim, basılı tutma şarjör kontrolü.
 *
 * Bütün sayılar UEGEWeaponData içindedir.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGEWeaponComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UEGEWeaponComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Girdi ---

	/**
	 * Bakış girdisini önce serbest nişana uygular.
	 * @return Serbest alanın dışına taşan, denetleyiciye (kameraya) verilmesi gereken girdi.
	 */
	FVector2D ConsumeLookInput(const FVector2D& LookAxis);

	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void SetTriggerHeld(bool bHeld);

	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void SetAimHeld(bool bHeld);

	/** Alçak hazır <-> yüksek hazır. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void ToggleLowReady();

	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void CycleFireMode();

	/** Şarjör tuşuna basıldı / bırakıldı. Kısa basış, çift basış ve basılı tutma burada ayrılır. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void ReloadPressed();

	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void ReloadReleased();

	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void ToggleFlashlight();

	UFUNCTION(BlueprintCallable, Category = "EGE|Weapon")
	void ToggleLaser();

	/** Yaralanma, acı ve baskılanmanın nişana etkisi: salınım bu sayıyla çarpılır (1 = etkisiz). */
	void SetSwayMultiplier(float Multiplier);

	/** Eller başka işte (tedavi) ya da karakter işlevsiz: silah iner, ateş edilemez. */
	void SetHandsBusy(bool bBusy);

	// --- Durum ---

	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	EEGEWeaponStance GetStance() const { return Stance; }

	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	EEGEFireMode GetFireMode() const { return FireMode; }

	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	EEGEWeaponAction GetAction() const { return Action; }

	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	bool IsFlashlightOn() const { return bFlashlightOn; }

	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	bool IsLaserOn() const { return bLaserOn; }

	/** Silahın kameraya göre nişan kayması (derece): X = sağa, Y = yukarı. */
	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	FVector2D GetAimOffset() const { return AimOffset; }

	/** Namlu ağzının dünya konumu ve yönü. */
	UFUNCTION(BlueprintPure, Category = "EGE|Weapon")
	FTransform GetMuzzleTransform() const;

	/** Şarjördeki mermi sayısı. Oyuncuya gösterilmez; yapay zekâ ve sınamalar içindir. */
	int32 GetRoundsInMagazine() const { return MagazineRounds; }
	bool HasRoundChambered() const { return bRoundChambered; }
	int32 GetSpareMagazineCount() const { return SpareMagazines.Num(); }

	/** Son atıştan bu yana geçen süre (saniye). Namlu alevi karanlıkta yer belli eder. */
	float GetTimeSinceShot() const { return TimeSinceShot; }

	/** Son şarjör kontrolünün sonucu ve zamanı (dünya saniyesi); hiç yapılmadıysa zaman negatiftir. */
	EEGEMagazineEstimate GetLastMagazineEstimate() const { return LastMagazineEstimate; }
	double GetLastMagazineCheckTime() const { return LastMagazineCheckTime; }

	const UEGEWeaponData& GetData() const;

	// --- Olaylar (ses, efekt ve animasyon için) ---

	FEGEOnWeaponFired OnFired;
	FEGEOnWeaponDryFire OnDryFire;
	FEGEOnWeaponAction OnActionStarted;
	FEGEOnWeaponAction OnActionFinished;
	FEGEOnMagazineChecked OnMagazineChecked;

	/** Silah verisi. Boşsa Project Settings > Game > EGE Weapons altındaki veri, o da boşsa sınıf varsayılanları kullanılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TObjectPtr<UEGEWeaponData> WeaponData;

protected:
	virtual void BeginPlay() override;

private:
	void CreateVisuals();
	void ResolveData();

	const FEGEWeaponPose& GetTargetPose() const;
	FVector2D GetDeadzone() const;
	bool IsSprinting() const;
	bool CanFire() const;

	void UpdateReloadInput(float DeltaTime);
	void UpdateAction(float DeltaTime);
	void UpdateStance(float DeltaTime);
	void UpdateDeadzone();
	void UpdateClearance(float DeltaTime);
	void UpdateTransform(float DeltaTime);
	void UpdateFiring(float DeltaTime);
	void UpdateMuzzleFlash(float DeltaTime);

	void StartAction(EEGEWeaponAction NewAction);
	void FinishAction();
	void FireShot();
	void DryFire();
	void EjectCasing();
	void DropMagazine();
	void ReportHandlingNoise() const;

	/** Yedekler arasındaki en dolu şarjörün dizini; yedek yoksa INDEX_NONE. */
	int32 FindFullestSpare() const;
	EEGEMagazineEstimate EstimateMagazine() const;

	// --- Veri ve sahip ---

	UPROPERTY(Transient)
	TObjectPtr<const UEGEWeaponData> ActiveData;

	UPROPERTY(Transient)
	TObjectPtr<UEGECharacterMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UEGECameraMotionComponent> CameraMotion;

	UPROPERTY(Transient)
	TObjectPtr<UEGEBodycamComponent> Bodycam;

	// --- Görsel bileşenler (BeginPlay'de üretilir) ---

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Flashlight;

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Laser;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> MuzzleFlash;

	// --- Nişan ve poz ---

	/** Silahın kameraya göre nişan kayması (derece): X = sağa, Y = yukarı. */
	FVector2D AimOffset = FVector2D::ZeroVector;

	EEGEWeaponStance Stance = EEGEWeaponStance::HighReady;

	/** 0 = silah inik ya da meşgul, 1 = ateş pozunda. */
	float RaiseAlpha = 0.0f;

	/** 0 = nişansız, 1 = nişanda. */
	float AdsAlpha = 0.0f;

	/** Duvar nedeniyle geri çekilme (cm). */
	float Retraction = 0.0f;

	FEGEVectorSpring LocationSpring;

	/** Dönüş yayı: X = pitch, Y = yaw, Z = roll (derece). */
	FEGEVectorSpring RotationSpring;

	float SwayMultiplier = 1.0f;
	bool bHandsBusy = false;

	float IdleSwayTime = 0.0f;
	float MoveSwayPhase = 0.0f;

	// --- Girdi durumu ---

	bool bTriggerHeld = false;
	bool bAimHeld = false;
	bool bLowReadyRequested = false;
	bool bShotThisPull = false;

	bool bReloadHeld = false;
	bool bReloadHoldConsumed = false;
	bool bReloadTapPending = false;
	float ReloadHoldTime = 0.0f;
	float ReloadTapTime = 0.0f;

	// --- Atış ve şarjör ---

	EEGEFireMode FireMode = EEGEFireMode::Semi;
	int32 FireModeIndex = 0;

	/** Son atıştan bu yana geçen süre (saniye). */
	float TimeSinceShot = 0.0f;

	int32 MagazineRounds = 0;
	bool bMagazineInserted = true;
	bool bRoundChambered = false;

	/** Yelekteki şarjörlerin mermi sayıları. */
	TArray<int32> SpareMagazines;

	EEGEWeaponAction Action = EEGEWeaponAction::None;
	float ActionTimeRemaining = 0.0f;

	EEGEMagazineEstimate LastMagazineEstimate = EEGEMagazineEstimate::Full;
	double LastMagazineCheckTime = -1.0;

	// --- Aksesuar ---

	bool bFlashlightOn = false;
	bool bLaserOn = false;
	float MuzzleFlashTimeRemaining = 0.0f;
};
