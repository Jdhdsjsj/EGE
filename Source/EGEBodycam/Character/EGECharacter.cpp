// EGE Bodycam - oyuncu karakteri.

#include "Character/EGECharacter.h"

#include "EGEBodycam.h"
#include "Camera/EGEBodycamComponent.h"
#include "Camera/EGEBodycamSettings.h"
#include "Camera/EGECameraMotionComponent.h"
#include "Health/EGEHealthComponent.h"
#include "Input/EGEInputSubsystem.h"
#include "Interaction/EGEInteractionComponent.h"
#include "Movement/EGECharacterMovementComponent.h"
#include "Movement/EGELeanComponent.h"
#include "Weapons/EGEWeaponComponent.h"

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
	// Z, oyun sırasında hareket bileşenindeki duruş yüksekliklerinden yeniden hesaplanır.
	const FVector DefaultChestCameraOffset(18.0, 0.0, 42.0);
}

AEGECharacter::AEGECharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UEGECharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	BodycamCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("BodycamCamera"));
	BodycamCamera->SetupAttachment(GetCapsuleComponent());
	BodycamCamera->SetRelativeLocation(DefaultChestCameraOffset);
	BodycamCamera->bUsePawnControlRotation = true;

	CameraMotion = CreateDefaultSubobject<UEGECameraMotionComponent>(TEXT("CameraMotion"));
	Bodycam = CreateDefaultSubobject<UEGEBodycamComponent>(TEXT("Bodycam"));
	Lean = CreateDefaultSubobject<UEGELeanComponent>(TEXT("Lean"));
	Interaction = CreateDefaultSubobject<UEGEInteractionComponent>(TEXT("Interaction"));

	Weapon = CreateDefaultSubobject<UEGEWeaponComponent>(TEXT("Weapon"));
	Weapon->SetupAttachment(BodycamCamera);

	Health = CreateDefaultSubobject<UEGEHealthComponent>(TEXT("Health"));

	// Gövde yalnızca yatay bakışı izler; dikey bakış kamerada kalır.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;
}

void AEGECharacter::BeginPlay()
{
	// Bileşenlerin BeginPlay'i Super içinde çalışır; gövde mesh'i kamera sokete bağlanmadan önce hazır olmalı.
	ApplyBodyMeshFromSettings();

	if (const USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		MeshStandingZ = static_cast<float>(BodyMesh->GetRelativeLocation().Z);
	}

	Super::BeginPlay();

	Health->OnVitalStateChanged.AddUObject(this, &AEGECharacter::HandleVitalStateChanged);
}

float AEGECharacter::ReceiveBulletHit(const FEGEBulletHit& BulletHit)
{
	return Health->ApplyBulletHit(BulletHit);
}

void AEGECharacter::HandleVitalStateChanged(const EEGEVitalState OldState, const EEGEVitalState NewState)
{
	if (bCollapsed || (NewState != EEGEVitalState::Incapacitated && NewState != EEGEVitalState::Dead))
	{
		return;
	}

	// Gövde yere yığılır: yüzüstü duruş kamerayı zemine indirir, tam eğilme yana yatırır. Kayıt sürer.
	bCollapsed = true;
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->SetWantsSprint(false);
		Movement->RequestStance(EEGEStance::Prone);
	}
	Lean->SetLeanInput(CollapseLeanDirection);
	Weapon->SetTriggerHeld(false);
	Weapon->SetAimHeld(false);

	// Basılı kalan tuşların "bırakıldı" olayı artık gelmez; durumları yukarıda elle sıfırlandı.
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		DisableInput(PlayerController);
	}

	UE_LOG(LogEGE, Log, TEXT("[Health] Player collapsed (%s)."), NewState == EEGEVitalState::Dead ? TEXT("dead") : TEXT("incapacitated"));
}

UEGECharacterMovementComponent* AEGECharacter::GetEGEMovement() const
{
	return Cast<UEGECharacterMovementComponent>(GetCharacterMovement());
}

void AEGECharacter::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (const UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		// Yorgunluk nefesi ve kamera salınımını büyütür.
		CameraMotion->SetExertion(Movement->GetExertion());
	}

	UpdateStanceVisuals();
}

void AEGECharacter::UpdateStanceVisuals()
{
	const UEGECharacterMovementComponent* Movement = GetEGEMovement();
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (Movement == nullptr || Capsule == nullptr)
	{
		return;
	}

	const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();

	// Gövde mesh'i yokken kamera kapsüle bağlıdır: yüksekliğini duruş belirler.
	// Mesh varken kamera sokettedir ve animasyon taşır; burada dokunulmaz.
	if (BodycamCamera->GetAttachParent() == Capsule)
	{
		FVector CameraLocation = BodycamCamera->GetRelativeLocation();
		CameraLocation.Z = Movement->GetCameraHeightAboveFloor() - HalfHeight;
		BodycamCamera->SetRelativeLocation(CameraLocation);
	}

	// Kapsül kısalınca merkezi alçalır; mesh aynı miktarda yukarı kaydırılır ki ayaklar yerde kalsın.
	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		FVector MeshLocation = BodyMesh->GetRelativeLocation();
		MeshLocation.Z = MeshStandingZ + (Movement->StandingHalfHeight - HalfHeight);
		BodyMesh->SetRelativeLocation(MeshLocation);
	}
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

	// Basılı tutulan eylemler: basınca başlar, bırakınca biter.
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Sprint), ETriggerEvent::Started, this, &AEGECharacter::HandleSprintStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Sprint), ETriggerEvent::Completed, this, &AEGECharacter::HandleSprintCompleted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::SlowWalk), ETriggerEvent::Started, this, &AEGECharacter::HandleSlowWalkStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::SlowWalk), ETriggerEvent::Completed, this, &AEGECharacter::HandleSlowWalkCompleted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::LeanLeft), ETriggerEvent::Started, this, &AEGECharacter::HandleLeanLeftStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::LeanLeft), ETriggerEvent::Completed, this, &AEGECharacter::HandleLeanLeftCompleted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::LeanRight), ETriggerEvent::Started, this, &AEGECharacter::HandleLeanRightStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::LeanRight), ETriggerEvent::Completed, this, &AEGECharacter::HandleLeanRightCompleted);

	// Tek basışlık eylemler.
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Crouch), ETriggerEvent::Started, this, &AEGECharacter::HandleCrouch);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Prone), ETriggerEvent::Started, this, &AEGECharacter::HandleProne);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Interact), ETriggerEvent::Started, this, &AEGECharacter::HandleInteract);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Kick), ETriggerEvent::Started, this, &AEGECharacter::HandleKick);

	// Fare tekerleği: her çentikte bir değer gelir.
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Adjust), ETriggerEvent::Triggered, this, &AEGECharacter::HandleAdjust);

	// Silah.
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Fire), ETriggerEvent::Started, this, &AEGECharacter::HandleFireStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Fire), ETriggerEvent::Completed, this, &AEGECharacter::HandleFireCompleted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Aim), ETriggerEvent::Started, this, &AEGECharacter::HandleAimStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Aim), ETriggerEvent::Completed, this, &AEGECharacter::HandleAimCompleted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Reload), ETriggerEvent::Started, this, &AEGECharacter::HandleReloadStarted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Reload), ETriggerEvent::Completed, this, &AEGECharacter::HandleReloadCompleted);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::LowReady), ETriggerEvent::Started, this, &AEGECharacter::HandleLowReady);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::FireMode), ETriggerEvent::Started, this, &AEGECharacter::HandleFireMode);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Flashlight), ETriggerEvent::Started, this, &AEGECharacter::HandleFlashlight);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Laser), ETriggerEvent::Started, this, &AEGECharacter::HandleLaser);

	// Tedavi.
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Bandage), ETriggerEvent::Started, this, &AEGECharacter::HandleBandage);
	EnhancedInput->BindAction(InputSet->GetAction(EGEInputActions::Tourniquet), ETriggerEvent::Started, this, &AEGECharacter::HandleTourniquet);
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
	// Bakış önce silahı döndürür (serbest nişan); serbest alanın dışına taşan bölüm kamerayı döndürür.
	const FVector2D Axis = Weapon->ConsumeLookInput(Value.Get<FVector2D>());

	AddControllerYawInput(static_cast<float>(Axis.X));
	AddControllerPitchInput(static_cast<float>(Axis.Y));
}

void AEGECharacter::HandleSprintStarted(const FInputActionValue& Value)
{
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->SetWantsSprint(true);
	}
}

void AEGECharacter::HandleSprintCompleted(const FInputActionValue& Value)
{
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->SetWantsSprint(false);
	}
}

void AEGECharacter::HandleSlowWalkStarted(const FInputActionValue& Value)
{
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->SetWantsSlowWalk(true);
	}
}

void AEGECharacter::HandleSlowWalkCompleted(const FInputActionValue& Value)
{
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->SetWantsSlowWalk(false);
	}
}

void AEGECharacter::HandleCrouch(const FInputActionValue& Value)
{
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->ToggleCrouch();
	}
}

void AEGECharacter::HandleProne(const FInputActionValue& Value)
{
	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->ToggleProne();
	}
}

void AEGECharacter::UpdateLeanInput()
{
	// İki tuş birden basılıysa eğilme yok.
	Lean->SetLeanInput((bLeanRightHeld ? 1.0f : 0.0f) - (bLeanLeftHeld ? 1.0f : 0.0f));
}

void AEGECharacter::HandleLeanLeftStarted(const FInputActionValue& Value)
{
	bLeanLeftHeld = true;
	UpdateLeanInput();
}

void AEGECharacter::HandleLeanLeftCompleted(const FInputActionValue& Value)
{
	bLeanLeftHeld = false;
	UpdateLeanInput();
}

void AEGECharacter::HandleLeanRightStarted(const FInputActionValue& Value)
{
	bLeanRightHeld = true;
	UpdateLeanInput();
}

void AEGECharacter::HandleLeanRightCompleted(const FInputActionValue& Value)
{
	bLeanRightHeld = false;
	UpdateLeanInput();
}

void AEGECharacter::HandleInteract(const FInputActionValue& Value)
{
	Interaction->Interact();
}

void AEGECharacter::HandleKick(const FInputActionValue& Value)
{
	Interaction->Kick();
}

void AEGECharacter::HandleAdjust(const FInputActionValue& Value)
{
	Interaction->Adjust(Value.Get<float>());
}

void AEGECharacter::HandleFireStarted(const FInputActionValue& Value)
{
	Weapon->SetTriggerHeld(true);
}

void AEGECharacter::HandleFireCompleted(const FInputActionValue& Value)
{
	Weapon->SetTriggerHeld(false);
}

void AEGECharacter::HandleAimStarted(const FInputActionValue& Value)
{
	Weapon->SetAimHeld(true);
}

void AEGECharacter::HandleAimCompleted(const FInputActionValue& Value)
{
	Weapon->SetAimHeld(false);
}

void AEGECharacter::HandleReloadStarted(const FInputActionValue& Value)
{
	Weapon->ReloadPressed();
}

void AEGECharacter::HandleReloadCompleted(const FInputActionValue& Value)
{
	Weapon->ReloadReleased();
}

void AEGECharacter::HandleLowReady(const FInputActionValue& Value)
{
	Weapon->ToggleLowReady();
}

void AEGECharacter::HandleFireMode(const FInputActionValue& Value)
{
	Weapon->CycleFireMode();
}

void AEGECharacter::HandleFlashlight(const FInputActionValue& Value)
{
	Weapon->ToggleFlashlight();
}

void AEGECharacter::HandleLaser(const FInputActionValue& Value)
{
	Weapon->ToggleLaser();
}

void AEGECharacter::HandleBandage(const FInputActionValue& Value)
{
	Health->StartTreatment(EEGETreatment::Bandage);
}

void AEGECharacter::HandleTourniquet(const FInputActionValue& Value)
{
	Health->StartTreatment(EEGETreatment::Tourniquet);
}
