// EGE Bodycam - prosedürel kamera hareketi.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Camera/EGESpring.h"
#include "EGECameraMotionComponent.generated.h"

class ACharacter;
struct FHitResult;

/**
 * Göğüs kamerasının fiziksel sarsıntısını üretir. Hazır animasyon ya da CameraShake asset'i kullanmaz;
 * her şey iki yay-sönümleyici ve bir titreşim (trauma) değeri üzerinden hesaplanır:
 *
 *   - Adım temposu: hıza bağlı düşük frekanslı salınım (roll / yaw / dikey ve yanal kayma)
 *   - Ayak basışı: her adımda yaya pitch darbesi + kısa yüksek frekanslı titreşim
 *   - Nefes: yorgunlukla hızlanan ve büyüyen sinüs
 *   - Yere iniş, geri tepme, patlama / kapı kırma şoku: dışarıdan verilen darbeler
 *
 * Çıktıyı (GetRotationOffset / GetLocationOffset) UEGEBodycamComponent kameraya uygular.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGECameraMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEGECameraMotionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Kameraya anlık açısal hız darbesi verir (derece/saniye). Geri tepme bunu kullanır. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Camera Motion")
	void AddRotationImpulse(FRotator DegreesPerSecond);

	/** Yüksek frekanslı titreşim ekler (0-1). Zamanla kendiliğinden söner. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Camera Motion")
	void AddTrauma(float Amount);

	/** Yakın patlama ya da kapı kırma şoku: kaynaktan uzağa doğru bir savrulma + titreşim. Strength 1 = tam şiddet. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Camera Motion")
	void AddShock(float Strength, FVector WorldOrigin);

	/** Yorgunluk (0 = dinlenmiş, 1 = nefes nefese). Faz 3'teki dayanıklılık sistemi besler. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Camera Motion")
	void SetExertion(float Normalized);

	UFUNCTION(BlueprintPure, Category = "EGE|Camera Motion")
	FRotator GetRotationOffset() const { return RotationOffset; }

	UFUNCTION(BlueprintPure, Category = "EGE|Camera Motion")
	FVector GetLocationOffset() const { return LocationOffset; }

	// --- Yaylar ---

	/** Açısal sarsıntının yayı. Düşük sönüm = darbe sonrası birkaç kez sallanır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Springs")
	FEGESpringSettings RotationSpringSettings;

	/** Konumsal kaymanın yayı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Springs")
	FEGESpringSettings LocationSpringSettings;

	// --- Adım ---

	/** Bir tam adım döngüsünde (sol + sağ) kat edilen mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "30.0"))
	float StrideLength = 150.0f;

	/** Bu hızın altında adım salınımı üretilmez (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0"))
	float MinStepSpeed = 15.0f;

	/** Salınım ve darbe genliklerinin 1x olduğu hız (cm/sn). Daha hızlı = daha sert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "1.0"))
	float ReferenceSpeed = 300.0f;

	/** Hız / ReferenceSpeed oranının üst sınırı (sprintte sarsıntının sınırsız büyümemesi için). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "1.0"))
	float MaxSpeedScale = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0", Units = "deg"))
	float SwayRollDegrees = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0", Units = "deg"))
	float SwayYawDegrees = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0", Units = "cm"))
	float BobVerticalCm = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0", Units = "cm"))
	float BobLateralCm = 0.7f;

	/** Her ayak basışında yaya verilen pitch darbesi (derece/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0"))
	float FootfallPitchImpulse = 10.0f;

	/** Her ayak basışında eklenen titreşim (hızın karesiyle ölçeklenir; yürürken neredeyse yok, sprintte belirgin). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Steps", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FootfallTrauma = 0.05f;

	// --- Nefes ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breathing", meta = (ClampMin = "1.0"))
	float RestBreathsPerMinute = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breathing", meta = (ClampMin = "1.0"))
	float ExertedBreathsPerMinute = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breathing", meta = (ClampMin = "0.0", Units = "deg"))
	float RestBreathPitchDegrees = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breathing", meta = (ClampMin = "0.0", Units = "deg"))
	float ExertedBreathPitchDegrees = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breathing", meta = (ClampMin = "0.0", Units = "cm"))
	float BreathVerticalCm = 0.3f;

	// --- Titreşim (trauma) ---

	/** Titreşimin frekansı (Hz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "1.0"))
	float JitterFrequency = 24.0f;

	/** Titreşim tam şiddetteyken eksen başına en büyük sapma (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma")
	FRotator JitterMaxDegrees = FRotator(1.6, 1.6, 0.9);

	/** Titreşimin saniyede sönme miktarı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.1"))
	float TraumaDecayPerSecond = 1.6f;

	/** Titreşim değerinin üssü. 2 = küçük değerler neredeyse hissedilmez, büyükler sert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "1.0", ClampMax = "4.0"))
	float TraumaExponent = 2.0f;

	// --- Yere iniş ---

	/** Düşüş hızı başına pitch darbesi ((derece/saniye) / (cm/sn)). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landing", meta = (ClampMin = "0.0"))
	float LandingImpulsePerSpeed = 0.035f;

	/** Düşüş hızı başına titreşim (1 / (cm/sn)). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Landing", meta = (ClampMin = "0.0"))
	float LandingTraumaPerSpeed = 0.0007f;

	// --- Şok ---

	/** Strength = 1 şokta verilen açısal darbe (derece/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shock", meta = (ClampMin = "0.0"))
	float ShockRotationImpulse = 70.0f;

	/** Strength = 1 şokta verilen konumsal darbe (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shock", meta = (ClampMin = "0.0"))
	float ShockLocationImpulse = 40.0f;

	/** Strength = 1 şokta eklenen titreşim. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shock", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ShockTrauma = 0.7f;

	// --- Sınırlar ---

	/** Toplam açısal sapmanın eksen başına üst sınırı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits", meta = (ClampMin = "0.0", Units = "deg"))
	float MaxRotationOffsetDegrees = 14.0f;

	/** Toplam konumsal sapmanın üst sınırı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Limits", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxLocationOffsetCm = 7.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

private:
	void UpdateSteps(float DeltaTime, FVector& OutRotationTarget, FVector& OutLocationTarget);
	void UpdateBreathing(float DeltaTime, FVector& OutRotationTarget, FVector& OutLocationTarget);

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter;

	/** Bileşenler (X, Y, Z) = (pitch, yaw, roll) derece. */
	FEGEVectorSpring RotationSpring;

	/** Kamera yerel uzayında (X ileri, Y sağ, Z yukarı) cm. */
	FEGEVectorSpring LocationSpring;

	FRotator RotationOffset = FRotator::ZeroRotator;
	FVector LocationOffset = FVector::ZeroVector;

	float StepPhase = 0.0f;
	float BreathPhase = 0.0f;
	float NoiseTime = 0.0f;
	float Trauma = 0.0f;
	float Exertion = 0.0f;
};
