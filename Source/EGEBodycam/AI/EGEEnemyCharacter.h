// EGE Bodycam - düşman karakteri.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBulletTarget.h"
#include "GameFramework/Character.h"
#include "Health/EGEHealthTypes.h"
#include "Interaction/EGEInteractable.h"
#include "EGEEnemyCharacter.generated.h"

class AEGEEnemyController;
class UEGECharacterMovementComponent;
class UEGEEnemyWeaponComponent;
class UEGEHealthComponent;
class UEGEMannequinComponent;
class UStaticMeshComponent;

/**
 * Yapay zekânın yönettiği silahlı şüpheli.
 *
 * Oyuncuyla aynı hareket bileşenini (yürüyüşler, adım gürültüsü) ve aynı sağlık bileşenini (bölgesel hasar,
 * kanama) kullanır; kamera ve prosedürel silah yoktur. Kararları AEGEEnemyController verir.
 *
 * Teslim olan düşman etkileşim tuşuyla kelepçelenir.
 *
 * Gövde: motorun manken paketi kuruluysa (bkz. UEGECharacterVisualSettings) animasyonlu insan figürü; değilse
 * yer tutucu olarak motorun silindiri kullanılır. Silah her iki durumda da yer tutucu bir kutudur.
 */
UCLASS()
class EGEBODYCAM_API AEGEEnemyCharacter : public ACharacter, public IEGEBulletTarget, public IEGEInteractable
{
	GENERATED_BODY()

public:
	explicit AEGEEnemyCharacter(const FObjectInitializer& ObjectInitializer);

	UEGEHealthComponent* GetHealth() const { return Health; }
	UEGEEnemyWeaponComponent* GetEnemyWeapon() const { return EnemyWeapon; }
	UEGECharacterMovementComponent* GetEGEMovement() const;
	AEGEEnemyController* GetEnemyController() const;

	/** Etkisiz hale getirildi: yerde, ölü ya da kelepçeli. Görev akışı bunu sayar. */
	UFUNCTION(BlueprintPure, Category = "EGE|Enemy")
	bool IsNeutralized() const;

	/** Silahın görünürlüğü: teslim olan düşman silahını bırakır. */
	void SetWeaponVisible(bool bVisible);

	// IEGEBulletTarget
	virtual float ReceiveBulletHit(const FEGEBulletHit& BulletHit) override;

	// IEGEInteractable
	virtual void Interact(AActor* InstigatorActor) override;

	/** Yer tutucu gövdenin çapı ve boyu (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	FVector2D BodySize = FVector2D(44.0, 172.0);

	/** Yer tutucu silahın ölçüleri (cm) ve gövde merkezine göre konumu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	FVector WeaponSize = FVector(28.0, 4.0, 12.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	FVector WeaponOffset = FVector(40.0, 12.0, 42.0);

	/** Yer tutucu gövdenin rengi (motorun temel şekil materyalindeki Color parametresi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	FLinearColor BodyColor = FLinearColor(0.35f, 0.07f, 0.05f);

	/** Elde tutulan yer tutucu silahın rengi. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	FLinearColor WeaponColor = FLinearColor(0.02f, 0.02f, 0.02f);

	/** Yere yığılan gövdenin yattığı açı (derece) ve zemine inme miktarı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	float CollapsedPitch = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Placeholder")
	float CollapsedDrop = 62.0f;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	void ApplyPlaceholderSize();
	void HandleVitalStateChanged(EEGEVitalState OldState, EEGEVitalState NewState);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UEGEHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UEGEEnemyWeaponComponent> EnemyWeapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UEGEMannequinComponent> Mannequin;
};
