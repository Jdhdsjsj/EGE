// EGE Bodycam - oyuncu karakteri.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBulletTarget.h"
#include "GameFramework/Character.h"
#include "Health/EGEHealthTypes.h"
#include "EGECharacter.generated.h"

class UCameraComponent;
class UEGEBodycamComponent;
class UEGECameraMotionComponent;
class UEGECharacterMovementComponent;
class UEGEHealthComponent;
class UEGEInteractionComponent;
class UEGELeanComponent;
class UEGEWeaponComponent;
class UInputComponent;
struct FInputActionValue;

/**
 * Oyuncu karakteri.
 *
 *   Faz 1 - yürüme ve bakış (Enhanced Input).
 *   Faz 2 - gövde kamerası: lens, pozlama, prosedürel sarsıntı; gövde mesh'i ayarlardan yüklenir.
 *   Faz 3 - ağırlıklı hareket, çömelme/yatma, kademeli eğilme, etkileşim ve tekme.
 *   Faz 4 - serbest nişan, silah, şarjör, fener ve lazer.
 *   Faz 5 - bölgesel hasar, yelek, kanama, tedavi; mermi isabetini sağlık bileşenine iletir.
 */
UCLASS()
class EGEBODYCAM_API AEGECharacter : public ACharacter, public IEGEBulletTarget
{
	GENERATED_BODY()

public:
	explicit AEGECharacter(const FObjectInitializer& ObjectInitializer);

	virtual void Tick(float DeltaSeconds) override;

	UCameraComponent* GetBodycamCamera() const { return BodycamCamera; }
	UEGEBodycamComponent* GetBodycam() const { return Bodycam; }
	UEGECameraMotionComponent* GetCameraMotion() const { return CameraMotion; }
	UEGELeanComponent* GetLean() const { return Lean; }
	UEGEInteractionComponent* GetInteraction() const { return Interaction; }
	UEGEWeaponComponent* GetWeapon() const { return Weapon; }
	UEGEHealthComponent* GetHealth() const { return Health; }

	// IEGEBulletTarget
	virtual float ReceiveBulletHit(const FEGEBulletHit& BulletHit) override;

	/** Karakterin hareket bileşeni, EGE türüyle. */
	UEGECharacterMovementComponent* GetEGEMovement() const;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Project Settings > Game > EGE Bodycam > Body altında seçilen gövde mesh'ini yükler ve yerleştirir. */
	void ApplyBodyMeshFromSettings();

	/** Duruş değişince kamerayı ve gövde mesh'ini kapsülün yeni yüksekliğine göre yerleştirir. */
	void UpdateStanceVisuals();

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleSprintStarted(const FInputActionValue& Value);
	void HandleSprintCompleted(const FInputActionValue& Value);
	void HandleSlowWalkStarted(const FInputActionValue& Value);
	void HandleSlowWalkCompleted(const FInputActionValue& Value);
	void HandleCrouch(const FInputActionValue& Value);
	void HandleProne(const FInputActionValue& Value);
	void HandleLeanLeftStarted(const FInputActionValue& Value);
	void HandleLeanLeftCompleted(const FInputActionValue& Value);
	void HandleLeanRightStarted(const FInputActionValue& Value);
	void HandleLeanRightCompleted(const FInputActionValue& Value);
	void HandleInteract(const FInputActionValue& Value);
	void HandleKick(const FInputActionValue& Value);
	void HandleAdjust(const FInputActionValue& Value);
	void HandleFireStarted(const FInputActionValue& Value);
	void HandleFireCompleted(const FInputActionValue& Value);
	void HandleAimStarted(const FInputActionValue& Value);
	void HandleAimCompleted(const FInputActionValue& Value);
	void HandleReloadStarted(const FInputActionValue& Value);
	void HandleReloadCompleted(const FInputActionValue& Value);
	void HandleLowReady(const FInputActionValue& Value);
	void HandleFireMode(const FInputActionValue& Value);
	void HandleFlashlight(const FInputActionValue& Value);
	void HandleLaser(const FInputActionValue& Value);
	void HandleBandage(const FInputActionValue& Value);
	void HandleTourniquet(const FInputActionValue& Value);

	/** Bilinç kapandığında ya da ölümde: girdi kesilir, gövde yere yığılır; kamera kayda devam eder. */
	void HandleVitalStateChanged(EEGEVitalState OldState, EEGEVitalState NewState);

	void UpdateLeanInput();

	/** Göğüs hizasındaki kamera. Gövde mesh'i varsa oyun başında bodycam_socket'e taşınır. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UCameraComponent> BodycamCamera;

	/** Adım, nefes, geri tepme ve şok kaynaklı kamera sarsıntısını üretir. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UEGECameraMotionComponent> CameraMotion;

	/** Lens, pozlama ve soket bağlantısı. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UEGEBodycamComponent> Bodycam;

	/** Q/E ile kademeli eğilme. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Movement")
	TObjectPtr<UEGELeanComponent> Lean;

	/** Kapı ve diğer nesnelerle etkileşim, tekme. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Interaction")
	TObjectPtr<UEGEInteractionComponent> Interaction;

	/** Silah: serbest nişan, atış, şarjör, fener, lazer. Gövde kamerasına bağlıdır. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Weapon")
	TObjectPtr<UEGEWeaponComponent> Weapon;

	/** Bölgesel hasar, yelek, kanama, tedavi. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Health")
	TObjectPtr<UEGEHealthComponent> Health;

	/** Yere yığılan gövdenin yana yatma yönü: -1 sol, +1 sağ. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EGE|Health", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float CollapseLeanDirection = 1.0f;

private:
	/** Bilinç kapalı ya da ölü: girdiler yok sayılır. */
	bool bCollapsed = false;

	bool bLeanLeftHeld = false;
	bool bLeanRightHeld = false;

	/** Gövde mesh'inin ayakta duruştaki yerel Z konumu; duruş değişince buna göre kaydırılır. */
	float MeshStandingZ = 0.0f;
};
