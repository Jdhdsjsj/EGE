// EGE Bodycam - oyuncu karakteri.

#include "Character/EGECharacter.h"

#include "EGEBodycam.h"
#include "Camera/EGEBodycamComponent.h"
#include "Camera/EGEBodycamSettings.h"
#include "Camera/EGECameraMotionComponent.h"
#include "Input/EGEInputSubsystem.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"

namespace
{
	// Kameranın kapsül merkezine göre varsayılan konumu (cm): göz değil, göğüs hizası.
	// Gövde mesh'i atanıp kamera bodycam_socket'e bağlandığında bu değer devreden çıkar.
	const FVector DefaultChestCameraOffset(18.0, 0.0, 42.0);
}

AEGECharacter::AEGECharacter()
{
	BodycamCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("BodycamCamera"));
	BodycamCamera->SetupAttachment(GetCapsuleComponent());
	BodycamCamera->SetRelativeLocation(DefaultChestCameraOffset);
	BodycamCamera->bUsePawnControlRotation = true;

	CameraMotion = CreateDefaultSubobject<UEGECameraMotionComponent>(TEXT("CameraMotion"));
	Bodycam = CreateDefaultSubobject<UEGEBodycamComponent>(TEXT("Bodycam"));

	// Gövde yalnızca yatay bakışı izler; dikey bakış kamerada kalır.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;
}

void AEGECharacter::BeginPlay()
{
	// Bileşenlerin BeginPlay'i Super içinde çalışır; gövde mesh'i kamera sokete bağlanmadan önce hazır olmalı.
	ApplyBodyMeshFromSettings();

	Super::BeginPlay();
}

void AEGECharacter::ApplyBodyMeshFromSettings()
{
	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();
	USkeletalMeshComponent* BodyMesh = GetMesh();
	if (BodyMesh == nullptr || BodyMesh->GetSkeletalMeshAsset() != nullptr || Settings->BodyMesh.IsNull())
	{
		return;
	}

	USkeletalMesh* MeshAsset = Cast<USkeletalMesh>(Settings->BodyMesh.TryLoad());
	if (MeshAsset == nullptr)
	{
		UE_LOG(LogEGE, Warning, TEXT("[Bodycam] Body mesh '%s' could not be loaded. Check Project Settings > Game > EGE Bodycam > Body."), *Settings->BodyMesh.ToString());
		return;
	}

	BodyMesh->SetSkeletalMeshAsset(MeshAsset);
	BodyMesh->SetRelativeLocationAndRotation(Settings->BodyMeshLocation, Settings->BodyMeshRotation);

	if (UClass* AnimClass = Settings->BodyAnimClass.TryLoadClass<UAnimInstance>())
	{
		BodyMesh->SetAnimInstanceClass(AnimClass);
	}

	UE_LOG(LogEGE, Log, TEXT("[Bodycam] Body mesh applied: %s"), *MeshAsset->GetName());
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
