// EGE Bodycam - rehine.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBulletTarget.h"
#include "GameFramework/Character.h"
#include "Health/EGEHealthTypes.h"
#include "Interaction/EGEInteractable.h"
#include "EGEHostage.generated.h"

class UEGEHealthComponent;
class UEGEMannequinComponent;
class UStaticMeshComponent;

/**
 * Kurtarılacak sivil. Yerinde bekler; oyuncu etkileşim tuşuyla güvene alır. Vurulabilir: ölürse görev başarısız olur.
 * Gövde yer tutucudur (silindir); düşmandan rengiyle ayrılır.
 */
UCLASS()
class EGEBODYCAM_API AEGEHostage : public ACharacter, public IEGEBulletTarget, public IEGEInteractable
{
	GENERATED_BODY()

public:
	AEGEHostage();

	// IEGEBulletTarget
	virtual float ReceiveBulletHit(const FEGEBulletHit& BulletHit) override;

	// IEGEInteractable
	virtual void Interact(AActor* InstigatorActor) override;

	UFUNCTION(BlueprintPure, Category = "EGE|Hostage")
	bool IsSecured() const { return bSecured; }

	UFUNCTION(BlueprintPure, Category = "EGE|Hostage")
	bool IsAlive() const;

	/** Yer tutucu gövdenin çapı ve boyu (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hostage|Placeholder")
	FVector2D BodySize = FVector2D(40.0, 150.0);

	/** Yer tutucu gövdenin rengi. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hostage|Placeholder")
	FLinearColor BodyColor = FLinearColor(0.1f, 0.3f, 0.6f);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hostage")
	TObjectPtr<UEGEHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hostage")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Rehinenin kıyafet rengi: düşmanlardan ayırt edilsin diye turuncu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hostage")
	FLinearColor MannequinPaint = FLinearColor(0.60f, 0.22f, 0.03f);

	/** Silahsız insan figürü; manken paketi yoksa silindir görünmeyi sürdürür. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hostage")
	TObjectPtr<UEGEMannequinComponent> Mannequin;

	void HandleVitalStateChanged(EEGEVitalState OldState, EEGEVitalState NewState);

private:
	bool bSecured = false;
};
