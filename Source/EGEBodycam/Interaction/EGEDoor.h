// EGE Bodycam - fiziksel kapı.

#pragma once

#include "CoreMinimal.h"
#include "Core/EGECollision.h"
#include "Core/EGENoiseSubsystem.h"
#include "GameFramework/Actor.h"
#include "Interaction/EGEInteractable.h"
#include "EGEDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * Tek tuşla açılıp kapanmayan, menteşesi etrafında ataletle dönen kapı.
 *
 *   - Etkileşim (tek basış): kanadı iter; kapı hız kazanır, sürtünmeyle yavaşlar, sınıra çarparsa geri seker.
 *   - Fare tekerleği: kapıyı küçük adımlarla, gıcırtı eşiğinin altında bir hızla aralar ya da geri çeker (sessiz gözetleme).
 *   - Tekme: kilidi zorlar, kırılınca kapı savrulur; çok gürültülüdür ve yakındaki kameraları sarsar.
 *
 * İtme her zaman itenden uzağa doğrudur ve kanadın o anki konumuna göre hesaplanır: kapı her iki yöne açılabilir,
 * sana doğru açılmış bir kanadı itersen kapanır, senden uzağa açılmış kanadı itersen daha çok açılır.
 * Senden uzağa açılmış bir kapıyı kapatmak için tekerlek kullanılır (kanadı kendine çekmek).
 * Ürettiği her ses UEGENoiseSubsystem üzerinden yapay zekâya bildirilir.
 *
 * Yerleşim: aktörün kökü menteşenin zemindeki noktasıdır; kapalı kapı kökten +Y yönüne uzanır.
 * Mesh atanmazsa motorun küp mesh'i kapı ölçülerine ölçeklenerek kullanılır.
 */
UCLASS()
class EGEBODYCAM_API AEGEDoor : public AActor, public IEGEInteractable
{
	GENERATED_BODY()

public:
	AEGEDoor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:

	// IEGEInteractable
	virtual void Interact(AActor* InstigatorActor) override;
	virtual void AdjustInteraction(AActor* InstigatorActor, float Steps) override;
	virtual bool ForceInteract(AActor* InstigatorActor) override;

	/** Yapay zekâ ve görev betikleri için: kapıyı verilen aktörden uzağa doğru iter. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Door")
	void PushOpen(AActor* InstigatorActor);

	UFUNCTION(BlueprintPure, Category = "EGE|Door")
	float GetOpenAngle() const { return Angle; }

	UFUNCTION(BlueprintPure, Category = "EGE|Door")
	bool IsClosed() const;

	UFUNCTION(BlueprintPure, Category = "EGE|Door")
	bool IsLocked() const { return bLocked; }

	// --- Ölçüler ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Size", meta = (ClampMin = "10.0", Units = "cm"))
	float DoorWidth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Size", meta = (ClampMin = "10.0", Units = "cm"))
	float DoorHeight = 205.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Size", meta = (ClampMin = "1.0", Units = "cm"))
	float DoorThickness = 5.0f;

	/** Kanadın balistik yüzey türü: mermi bu türün delme ve sekme değerleriyle karşılaşır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Size")
	TEnumAsByte<EPhysicalSurface> PanelSurface = EGESurface::Wood;

	// --- Hareket ---

	/** Her iki yönde en fazla açılma açısı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "10.0", ClampMax = "175.0", Units = "deg"))
	float MaxOpenAngle = 105.0f;

	/** Sürtünme: açısal hızın saniyede sönme oranı (1/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "0.0"))
	float AngularDamping = 1.7f;

	/** Bir itişin kazandırdığı açısal hız (derece/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "0.0"))
	float PushSpeed = 150.0f;

	/** Bir tekerlek adımının açısı (derece). 100 cm'lik kapıda 2.5 derece, kenarda yaklaşık 4 cm eder. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "0.1", Units = "deg"))
	float WheelStepDegrees = 2.5f;

	/** Tekerlekle aralarken kapının hızı (derece/saniye). Gıcırtı eşiğinin altında tutulmalı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "1.0"))
	float WheelSpeed = 22.0f;

	/** Kırılan kapının savrulma hızı (derece/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "0.0"))
	float BreachSpeed = 560.0f;

	/** Sınıra çarpınca geri sekme oranı (0 = durur, 1 = aynı hızla döner). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LimitRestitution = 0.25f;

	/** Kapı bu açının altındayken kapalı sayılır (kilit ve mandal bu aralıkta tutar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Motion", meta = (ClampMin = "0.0", Units = "deg"))
	float LatchAngle = 1.5f;

	// --- Kilit ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock")
	bool bLocked = false;

	/** Kilidin dayanıklılığı. Her tekme KickLockDamage kadar düşürür; sıfırda kilit kırılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (ClampMin = "0.0"))
	float LockIntegrity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Lock", meta = (ClampMin = "0.0"))
	float KickLockDamage = 0.5f;

	// --- Ses ---

	/** Kapı bu açısal hızın üstünde dönerken gıcırdar (derece/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float CreakSpeedThreshold = 35.0f;

	/** Eşiğin üstündeki her derece/saniye için gıcırtı gürültüsü. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float CreakLoudnessPerSpeed = 0.004f;

	/** İki gıcırtı bildirimi arasındaki en kısa süre (sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.05"))
	float CreakInterval = 0.35f;

	/** Açılma sınırına ya da kasaya çarpma gürültüsü, çarpma hızının her derece/saniyesi için. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float SlamLoudnessPerSpeed = 0.006f;

	/** Bu hızın altındaki çarpmalar ses çıkarmaz; kapı kasaya bundan yavaş gelirse mandal sessizce tutar (derece/saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float SlamSpeedThreshold = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float RattleLoudness = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float BreachLoudness = 3.0f;

	/** Kilidi kıramayan tekmenin gürültüsü, BreachLoudness'ın oranı olarak. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FailedKickLoudnessScale = 0.6f;

	/** Kapı seslerinin duyulabildiği en uzak mesafe, gürültünün 1.0'ı başına (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Noise", meta = (ClampMin = "0.0"))
	float NoiseRangePerLoudness = 1200.0f;

	// --- Şok ---

	/** Kırılma anında bu yarıçaptaki oyuncuların kamerası sarsılır (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Shock", meta = (ClampMin = "0.0", Units = "cm"))
	float BreachShockRadius = 450.0f;

	/** Kapının dibindeki bir kameraya uygulanan şok şiddeti (0-1); mesafeyle azalır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Shock", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreachShockStrength = 0.6f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<USceneComponent> HingeRoot;

	/** Menteşe ekseni; kapı kanadı bunun etrafında döner. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Panel;

private:
	/** Aktörün, kanadın o anki düzleminin hangi tarafında durduğuna göre itme yönü: +1 ya da -1. */
	float GetPushSign(const AActor* InstigatorActor) const;

	/** Kanat verilen açıdayken bir piyonla çakışıyor mu? */
	bool IsBlockedAtAngle(float TestAngle) const;

	void ApplyAngle();
	void ApplyPanelSize();
	void ReportNoise(EEGENoiseType Type, float Loudness, AActor* InstigatorActor) const;
	void ShockNearbyCameras() const;
	FVector GetPanelCenter() const;

	/** Açılma açısı (derece). 0 = kapalı; işaret yönü gösterir. */
	float Angle = 0.0f;

	/** Açısal hız (derece/saniye). */
	float AngularVelocity = 0.0f;

	/** Tekerlekle verilen hedef açı; bHasWheelTarget açıkken kapı WheelSpeed ile buna yürür. */
	float WheelTargetAngle = 0.0f;
	bool bHasWheelTarget = false;

	float TimeSinceCreak = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<AActor> LastInstigator;
};
