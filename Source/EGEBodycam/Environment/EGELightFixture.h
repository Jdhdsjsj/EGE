// EGE Bodycam - elektrik devresine bağlı, vurulabilir ışık.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBulletTarget.h"
#include "GameFramework/Actor.h"
#include "EGELightFixture.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Tavan ya da duvar lambası.
 *
 *   - Bir devreye (Circuit) bağlıdır: aynı devredeki elektrik panosu kapatılınca söner.
 *   - Vurulunca patlar ve bir daha yanmaz.
 *
 * Karanlık bir araçtır: iç mekânda, yanan bir lambanın ışığında olmayan hedefi düşman ancak çok yakından,
 * hedefin feneri yanıyorsa ya da hedef az önce ateş ettiyse görür (AEGEEnemyController::IsIlluminated).
 */
UCLASS()
class EGEBODYCAM_API AEGELightFixture : public AActor, public IEGEBulletTarget
{
	GENERATED_BODY()

public:
	AEGELightFixture();

	virtual void OnConstruction(const FTransform& Transform) override;

	// IEGEBulletTarget
	virtual float ReceiveBulletHit(const FEGEBulletHit& BulletHit) override;

	/** Devrenin gücünü açar / kapatır. Kırık lamba yanmaz. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Light")
	void SetPowered(bool bInPowered);

	UFUNCTION(BlueprintPure, Category = "EGE|Light")
	bool IsLit() const { return bPowered && !bBroken; }

	/** Bağlı olduğu devre. Aynı adlı panodan kontrol edilir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	FName Circuit = TEXT("Main");

	/** Işık şiddeti (kandela). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light", meta = (ClampMin = "0.0"))
	float Intensity = 700.0f;

	/** Işığın etki yarıçapı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light", meta = (ClampMin = "1.0"))
	float AttenuationRadius = 1100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	FLinearColor LightColor = FLinearColor(1.0f, 0.93f, 0.8f);

	/** Gölge düşürür. Gölgeli ışık pahalıdır; her odada bir tane yeterlidir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	bool bCastShadows = true;

	/** Armatürün ölçüleri (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	FVector HousingSize = FVector(60.0, 16.0, 8.0);

	/** Işık kaynağının armatürün altına uzaklığı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light", meta = (ClampMin = "0.0"))
	float LightDrop = 14.0f;

	/** Merminin lambada kaybettiği enerji (joule). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light", meta = (ClampMin = "0.0"))
	float BulletEnergyLoss = 40.0f;

protected:
	void ApplyLight();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<UStaticMeshComponent> Housing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Light")
	TObjectPtr<UPointLightComponent> Light;

private:
	bool bPowered = true;
	bool bBroken = false;
};
