// EGE Bodycam - oyuncunun etkileşim bileşeni.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EGEInteractionComponent.generated.h"

class IEGEInteractable;
class UCameraComponent;

/**
 * Kameranın baktığı yerdeki etkileşilebilir nesneyi bulur ve üç eylemi ona iletir:
 * etkileşim (tek basış), ince ayar (fare tekerleği) ve zor kullanma (tekme).
 *
 * Ekranda etkileşim ipucu gösterilmez; oyunda arayüz yoktur.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGEInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEGEInteractionComponent();

	UFUNCTION(BlueprintCallable, Category = "EGE|Interaction")
	void Interact();

	UFUNCTION(BlueprintCallable, Category = "EGE|Interaction")
	void Adjust(float WheelSteps);

	UFUNCTION(BlueprintCallable, Category = "EGE|Interaction")
	void Kick();

	/** Elle uzanılabilen mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "10.0", Units = "cm"))
	float ReachDistance = 150.0f;

	/** Tekmenin ulaştığı mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "10.0", Units = "cm"))
	float KickDistance = 170.0f;

	/** İki tekme arasındaki en kısa süre (sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0"))
	float KickCooldown = 1.1f;

	/** Bir tekmenin harcadığı dayanıklılık (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float KickStaminaCost = 0.12f;

	/** Tekme atan oyuncunun kendi kamerasına verilen darbe (derece/saniye, pitch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0"))
	float KickCameraImpulse = 45.0f;

	/** Tekme atan oyuncunun kamerasına eklenen titreşim (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float KickCameraTrauma = 0.3f;

protected:
	virtual void BeginPlay() override;

private:
	/** Bakılan yerde, verilen mesafe içinde ve arada engel olmayan etkileşilebilir nesneyi bulur. */
	IEGEInteractable* FindTarget(float Distance) const;

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camera;

	double LastKickTime = 0.0;
	bool bHasKicked = false;
};
