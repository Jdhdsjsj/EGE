// EGE Bodycam - elektrik panosu.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/EGEInteractable.h"
#include "EGEBreakerPanel.generated.h"

class UStaticMeshComponent;

/**
 * Bir devrenin şalteri. Etkileşimle açılır / kapanır; aynı devredeki bütün lambalar (AEGELightFixture) söner ya da yanar.
 * Şalterin sesi duyulur: yakındaki düşmanlar bakmaya gelir.
 */
UCLASS()
class EGEBODYCAM_API AEGEBreakerPanel : public AActor, public IEGEInteractable
{
	GENERATED_BODY()

public:
	AEGEBreakerPanel();

	virtual void OnConstruction(const FTransform& Transform) override;

	// IEGEInteractable
	virtual void Interact(AActor* InstigatorActor) override;

	UFUNCTION(BlueprintCallable, Category = "EGE|Breaker")
	void SetPower(bool bOn, AActor* InstigatorActor);

	UFUNCTION(BlueprintPure, Category = "EGE|Breaker")
	bool IsPowerOn() const { return bPowerOn; }

	/** Kontrol ettiği devre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breaker")
	FName Circuit = TEXT("Main");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breaker")
	bool bPowerOn = true;

	/** Panonun ölçüleri (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breaker")
	FVector PanelSize = FVector(14.0, 50.0, 70.0);

	/** Şalter sesinin gürültüsü ve duyulduğu mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breaker", meta = (ClampMin = "0.0"))
	float SwitchLoudness = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Breaker", meta = (ClampMin = "0.0"))
	float SwitchNoiseRange = 1800.0f;

protected:
	virtual void BeginPlay() override;

	void ApplyToFixtures() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Breaker")
	TObjectPtr<UStaticMeshComponent> Panel;
};
