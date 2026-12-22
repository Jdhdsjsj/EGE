// EGE Bodycam - ağırlıklı karakter hareketi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EGECharacterMovementComponent.generated.h"

/** Yürüyüş temposu. */
UENUM(BlueprintType)
enum class EEGEGait : uint8
{
	/** Yavaş, sessiz yürüyüş. */
	Slow,
	/** Varsayılan taktik tempo. */
	Tactical,
	/** Kısa mesafe koşu; dayanıklılık tüketir. */
	Sprint
};

/** Duruş. */
UENUM(BlueprintType)
enum class EEGEStance : uint8
{
	Standing,
	Crouched,
	Prone
};

/** Bir temponun hız ve atalet değerleri. */
USTRUCT(BlueprintType)
struct FEGEGaitSettings
{
	GENERATED_BODY()

	/** En yüksek hız (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gait", meta = (ClampMin = "0.0"))
	float MaxSpeed = 220.0f;

	/** Hızlanma (cm/sn²). Düşük değer = ağır, geç hızlanan gövde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gait", meta = (ClampMin = "0.0"))
	float Acceleration = 520.0f;

	/** Girdi bırakıldığında yavaşlama (cm/sn²). Düşük değer = geç duran gövde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gait", meta = (ClampMin = "0.0"))
	float BrakingDeceleration = 700.0f;

	/** Bu tempoda bir adımın gürültüsü (1 = normal konuşma düzeyi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gait", meta = (ClampMin = "0.0"))
	float FootstepLoudness = 0.45f;

	/** Adımın duyulabildiği en uzak mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gait", meta = (ClampMin = "0.0"))
	float FootstepRange = 900.0f;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FEGEOnFootstep, float /*Loudness*/, const FVector& /*Location*/);

/**
 * Ani hızlanma ve durma olmayan, ataletli hareket.
 *
 *   - Üç tempo (yavaş / taktik / sprint), her biri kendi hız, ivme ve fren değeriyle.
 *   - Üç duruş (ayakta / çömelmiş / yüzüstü); kapsül yüksekliği yumuşak değişir, ayağa kalkmadan önce tavan denetlenir.
 *   - Dayanıklılık: sprint tüketir, tükenince sprint kesilir; nefes ve kamera sarsıntısı buna bağlanır.
 *   - Adımlar mesafeyle sayılır ve gürültü olarak bildirilir (yapay zekâ duyar).
 *
 * Motorun yerleşik çömelme mekanizması (bWantsToCrouch) kullanılmaz.
 */
UCLASS()
class EGEBODYCAM_API UEGECharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UEGECharacterMovementComponent();

	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	virtual float GetMaxBrakingDeceleration() const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- İstekler (girdi buraya bağlanır) ---

	UFUNCTION(BlueprintCallable, Category = "EGE|Movement")
	void SetWantsSprint(bool bWants);

	UFUNCTION(BlueprintCallable, Category = "EGE|Movement")
	void SetWantsSlowWalk(bool bWants);

	/** Ayakta <-> çömelmiş. Yüzüstüyken çömelmeye geçirir. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Movement")
	void ToggleCrouch();

	/** Yüzüstü <-> ayakta. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Movement")
	void ToggleProne();

	UFUNCTION(BlueprintCallable, Category = "EGE|Movement")
	void RequestStance(EEGEStance NewStance);

	/** Dışarıdan dayanıklılık harcatır (ör. kapı tekmeleme). */
	UFUNCTION(BlueprintCallable, Category = "EGE|Movement")
	void ConsumeStamina(float Amount);

	/** Yaralanmanın hıza etkisi (0-1). Sağlık bileşeni her karede günceller. */
	void SetInjurySpeedScale(float Scale);

	/** Koşmayı engeller (bacak yarası, tedavi). */
	void SetSprintBlocked(bool bBlocked);

	// --- Durum ---

	UFUNCTION(BlueprintPure, Category = "EGE|Movement")
	EEGEGait GetGait() const;

	UFUNCTION(BlueprintPure, Category = "EGE|Movement")
	EEGEStance GetStance() const { return Stance; }

	/** Dayanıklılık (1 = dinlenmiş, 0 = tükenmiş). */
	UFUNCTION(BlueprintPure, Category = "EGE|Movement")
	float GetStamina() const { return Stamina; }

	/** Yorgunluk (0 = dinlenmiş, 1 = nefes nefese). Kamera sarsıntısı ve nefes bunu kullanır. */
	UFUNCTION(BlueprintPure, Category = "EGE|Movement")
	float GetExertion() const { return 1.0f - Stamina; }

	/** Kameranın zeminden yüksekliği (cm); duruş değişiminde yumuşak geçer. Gövde mesh'i yokken kullanılır. */
	UFUNCTION(BlueprintPure, Category = "EGE|Movement")
	float GetCameraHeightAboveFloor() const { return CameraHeight; }

	/** Her adımda yayınlanır. */
	FEGEOnFootstep OnFootstep;

	// --- Tempolar ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Gaits")
	FEGEGaitSettings SlowGait;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Gaits")
	FEGEGaitSettings TacticalGait;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Gaits")
	FEGEGaitSettings SprintGait;

	/** Sprint yalnızca bakış yönüne bu açıdan daha yakın hareket ederken yapılabilir (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Gaits", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float SprintMaxAngleFromForward = 50.0f;

	// --- Duruşlar ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "10.0", Units = "cm"))
	float StandingHalfHeight = 88.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "10.0", Units = "cm"))
	float CrouchedCapsuleHalfHeight = 60.0f;

	/** Kapsül yarıçapından küçük olamaz; küçükse yarıçapa yuvarlanır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "10.0", Units = "cm"))
	float ProneHalfHeight = 34.0f;

	/** Çömelmişken hız çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CrouchedSpeedScale = 0.55f;

	/** Yüzüstüyken hız çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProneSpeedScale = 0.2f;

	/** Çömelmişken ve yüzüstüyken adım gürültüsü çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowStanceNoiseScale = 0.6f;

	/** Kapsül yüksekliğinin değişme hızı (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "10.0"))
	float StanceChangeSpeed = 170.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.0", Units = "cm"))
	float StandingCameraHeight = 130.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.0", Units = "cm"))
	float CrouchedCameraHeight = 86.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.0", Units = "cm"))
	float ProneCameraHeight = 26.0f;

	/** Kamera yüksekliğinin hedefe yaklaşma hızı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stances", meta = (ClampMin = "0.1"))
	float CameraHeightInterpSpeed = 7.0f;

	// --- Dayanıklılık ---

	/** Sprintte saniyede harcanan dayanıklılık (0.11 = yaklaşık 9 saniyelik sprint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stamina", meta = (ClampMin = "0.0"))
	float SprintDrainPerSecond = 0.11f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stamina", meta = (ClampMin = "0.0"))
	float RegenPerSecond = 0.07f;

	/** Sprint bittikten sonra toparlanmanın başlaması için geçen süre (sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stamina", meta = (ClampMin = "0.0"))
	float RegenDelay = 1.5f;

	/** Tükendikten sonra yeniden sprint atabilmek için gereken dayanıklılık. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Stamina", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ExhaustionRecoverThreshold = 0.35f;

	// --- Adımlar ---

	/** İki adım arasındaki mesafe (cm). Kamera salınımındaki StrideLength'in yarısı olmalı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Footsteps", meta = (ClampMin = "10.0", Units = "cm"))
	float StepDistance = 75.0f;

protected:
	virtual void BeginPlay() override;

private:
	const FEGEGaitSettings& GetActiveGaitSettings() const;
	float GetStanceSpeedScale() const;
	float GetHalfHeightForStance(EEGEStance InStance) const;
	float GetCameraHeightForStance(EEGEStance InStance) const;
	bool CanSprint() const;
	bool HasRoomForHalfHeight(float NewHalfHeight) const;
	void UpdateStance(float DeltaTime);
	void UpdateStamina(float DeltaTime);
	void UpdateFootsteps(float DeltaTime);

	EEGEStance Stance = EEGEStance::Standing;
	bool bWantsSprint = false;
	bool bWantsSlowWalk = false;
	bool bExhausted = false;
	bool bSprintBlocked = false;
	float InjurySpeedScale = 1.0f;
	float Stamina = 1.0f;
	float TimeSinceSprint = 0.0f;
	float CameraHeight = 0.0f;
	float DistanceSinceStep = 0.0f;
};
