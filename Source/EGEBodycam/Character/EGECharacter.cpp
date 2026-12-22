// EGE Bodycam - oyuncu karakteri.

#include "Character/EGECharacter.h"

#include "EGEBodycam.h"
#include "Input/EGEInputSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"

namespace
{
	// Kameranın kapsül merkezine göre varsayılan konumu (cm): göz değil, göğüs hizası.
	// Faz 2'de kamera iskeletteki bodycam_socket'e bağlanınca bu değer devreden çıkar.
	const FVector DefaultChestCameraOffset(18.0, 0.0, 42.0);
}

AEGECharacter::AEGECharacter()
{
	BodycamCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("BodycamCamera"));
	BodycamCamera->SetupAttachment(GetCapsuleComponent());
	BodycamCamera->SetRelativeLocation(DefaultChestCameraOffset);
	BodycamCamera->bUsePawnControlRotation = true;

	// Gövde yalnızca yatay bakışı izler; dikey bakış kamerada kalır.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;
}

void AEGECharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController != nullptr ? PlayerController->GetLocalPlayer() : nullptr;
	const UEGEInputSubsystem* InputSet = LocalPlayer != nullptr ? LocalPlayer->GetSubsystem<UEGEInputSubsystem>() : nullptr;
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);

	if (InputSet == nullptr || EnhancedInput == nullptr)
	{
		UE_LOG(LogEGE, Error, TEXT("[Input] Could not bind character input. Check Config/DefaultInput.ini (DefaultInputComponentClass must be EnhancedInputComponent)."));
		return;
	}

	EnhancedInput->BindAction(InputSet->GetMoveAction(), ETriggerEvent::Triggered, this, &AEGECharacter::HandleMove);
	EnhancedInput->BindAction(InputSet->GetLookAction(), ETriggerEvent::Triggered, this, &AEGECharacter::HandleLook);
}

void AEGECharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (GetController() == nullptr || Axis.IsNearlyZero())
	{
		return;
	}

	// Hareket yönü yalnızca yatay bakışa göre hesaplanır; yukarı/aşağı bakmak yürüme hızını değiştirmez.
	const FRotator YawRotation(0.0, GetController()->GetControlRotation().Yaw, 0.0);
	const FRotationMatrix YawMatrix(YawRotation);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AEGECharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();

	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}
