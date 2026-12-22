// EGE Bodycam - oyuncu karakteri.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EGECharacter.generated.h"

class UCameraComponent;
class UEGEBodycamComponent;
class UEGECameraMotionComponent;
class UInputComponent;
struct FInputActionValue;

/**
 * Oyuncu karakteri.
 *
 *   Faz 1 - yürüme ve bakış (Enhanced Input).
 *   Faz 2 - gövde kamerası: lens, pozlama, prosedürel sarsıntı; gövde mesh'i ayarlardan yüklenir.
 *   Faz 3 - ağırlıklı hareket, çömelme/yatma, kademeli eğilme.
 *   Faz 4 - serbest nişan ve silah.
 */
UCLASS()
class EGEBODYCAM_API AEGECharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEGECharacter();

	UCameraComponent* GetBodycamCamera() const { return BodycamCamera; }
	UEGEBodycamComponent* GetBodycam() const { return Bodycam; }
	UEGECameraMotionComponent* GetCameraMotion() const { return CameraMotion; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Project Settings > Game > EGE Bodycam > Body altında seçilen gövde mesh'ini yükler ve yerleştirir. */
	void ApplyBodyMeshFromSettings();

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);

	/** Göğüs hizasındaki kamera. Gövde mesh'i varsa oyun başında bodycam_socket'e taşınır. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UCameraComponent> BodycamCamera;

	/** Adım, nefes, geri tepme ve şok kaynaklı kamera sarsıntısını üretir. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UEGECameraMotionComponent> CameraMotion;

	/** Lens, pozlama ve soket bağlantısı. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UEGEBodycamComponent> Bodycam;
};
