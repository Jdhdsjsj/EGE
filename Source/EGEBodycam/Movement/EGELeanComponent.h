// EGE Bodycam - kademeli eğilme.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EGELeanComponent.generated.h"

class UCameraComponent;
class UEGEBodycamComponent;

/**
 * Köşelerden kademeli bakış (peek).
 *
 * Tuş basılı tutuldukça eğilme yavaşça artar; kısa basış az, uzun basış tam eğilme verir.
 * Bırakınca gövde merkeze döner. Eğilme yönünde duvar varsa eğilme duvara kadar sınırlanır,
 * kamera duvarın içine girmez.
 *
 * Çıktı, gövde kamerasına duruş kayması (yanal kayma + yatma + hafif alçalma) olarak verilir;
 * Faz 4'te silah da aynı kaymayı izler.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGELeanComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEGELeanComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** -1 = sola, 0 = yok, +1 = sağa. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Lean")
	void SetLeanInput(float Direction);

	/** Anlık eğilme (-1 tam sol, +1 tam sağ). */
	UFUNCTION(BlueprintPure, Category = "EGE|Lean")
	float GetLeanAlpha() const { return LeanAlpha; }

	/** Tuş basılıyken eğilmenin artma hızı (1/sn). 1.2 = tam eğilme yaklaşık 0.8 saniyede. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lean", meta = (ClampMin = "0.1"))
	float LeanRate = 1.2f;

	/** Tuş bırakılınca merkeze dönme hızı (1/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lean", meta = (ClampMin = "0.1"))
	float ReturnRate = 2.6f;

	/** Tam eğilmede kameranın yana kayması (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lean", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxLateralCm = 30.0f;

	/** Tam eğilmede kameranın yatması (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lean", meta = (ClampMin = "0.0", Units = "deg"))
	float MaxRollDegrees = 14.0f;

	/** Tam eğilmede kameranın alçalması (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lean", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxDropCm = 5.0f;

	/** Duvar denetiminde kullanılan kürenin yarıçapı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lean", meta = (ClampMin = "1.0", Units = "cm"))
	float WallProbeRadius = 9.0f;

protected:
	virtual void BeginPlay() override;

private:
	/** Eğilme yönünde, duvara çarpmadan gidilebilecek yanal mesafeyi (cm) döndürür. */
	float GetClearLateralDistance(float DesiredLateral) const;

	UPROPERTY(Transient)
	TObjectPtr<UEGEBodycamComponent> Bodycam;

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camera;

	float LeanInput = 0.0f;
	float LeanAlpha = 0.0f;
};
