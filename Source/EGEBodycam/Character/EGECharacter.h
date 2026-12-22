// EGE Bodycam - oyuncu karakteri.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EGECharacter.generated.h"

class UCameraComponent;
class UInputComponent;
struct FInputActionValue;

/**
 * Faz 1: yürüyen ve bakan çıplak karakter; amacı girdi ve render ayarlarını uçtan uca sınamaktır.
 *
 * Sonraki fazlarda büyür:
 *   Faz 2 - kamera iskeletteki bodycam_socket'e taşınır, lens ve sarsıntı bileşenleri eklenir.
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

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);

	/** Göğüs hizasındaki kamera. Konumu Blueprint alt sınıfında bileşen üzerinden değiştirilebilir. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EGE|Camera")
	TObjectPtr<UCameraComponent> BodycamCamera;
};
