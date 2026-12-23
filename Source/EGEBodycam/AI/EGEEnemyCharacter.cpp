// EGE Bodycam - düşman karakteri.

#include "AI/EGEEnemyCharacter.h"

#include "AI/EGEEnemyController.h"
#include "AI/EGEEnemyWeaponComponent.h"
#include "Character/EGECharacterVisualSettings.h"
#include "Character/EGEMannequinComponent.h"
#include "Core/EGECollision.h"
#include "Core/EGEEngineAssets.h"
#include "Health/EGEHealthComponent.h"
#include "Movement/EGECharacterMovementComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Motorun temel şekil materyalindeki renk parametresi.
	const FName EnemyBodyColorParameter(TEXT("Color"));
}

AEGEEnemyCharacter::AEGEEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UEGECharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = false;

	AIControllerClass = AEGEEnemyController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Gövde, denetleyicinin baktığı yöne döner.
	bUseControllerRotationYaw = true;

	// Teslim olan düşman etkileşimle kelepçelenir: kapsül etkileşim taramasına yanıt verir.
	GetCapsuleComponent()->SetCollisionResponseToChannel(EGECollision::Interaction, ECR_Block);

	Health = CreateDefaultSubobject<UEGEHealthComponent>(TEXT("Health"));
	EnemyWeapon = CreateDefaultSubobject<UEGEEnemyWeaponComponent>(TEXT("EnemyWeapon"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(EGEEngineAssets::CylinderMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(EGEEngineAssets::CubeMesh);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetStaticMesh(CylinderFinder.Object);

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(GetCapsuleComponent());
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetStaticMesh(CubeFinder.Object);

	Mannequin = CreateDefaultSubobject<UEGEMannequinComponent>(TEXT("Mannequin"));
	Mannequin->SetupAttachment(GetCapsuleComponent());
	Mannequin->SetRelativeLocation(FVector(0.0, 0.0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));

	ApplyPlaceholderSize();
}

void AEGEEnemyCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyPlaceholderSize();
}

void AEGEEnemyCharacter::ApplyPlaceholderSize()
{
	BodyMesh->SetRelativeScale3D(FVector(BodySize.X, BodySize.X, BodySize.Y) / EGEEngineAssets::BasicShapeSize);
	WeaponMesh->SetRelativeLocation(WeaponOffset);
	WeaponMesh->SetRelativeScale3D(WeaponSize / EGEEngineAssets::BasicShapeSize);
}

void AEGEEnemyCharacter::BeginPlay()
{
	// Görünüş, bileşenlerin BeginPlay'inden önce seçilir: her düşman adına göre bir kıyafet rengi ve gövde alır.
	const UEGECharacterVisualSettings* VisualSettings = GetDefault<UEGECharacterVisualSettings>();
	if (VisualSettings->EnemyPaints.Num() > 0)
	{
		const uint32 Seed = GetTypeHash(GetFName());
		const uint32 PaintCount = static_cast<uint32>(VisualSettings->EnemyPaints.Num());
		Mannequin->bApplyPaint = true;
		Mannequin->Paint = VisualSettings->EnemyPaints[Seed % PaintCount];
		Mannequin->bUseAlternateBody = ((Seed / PaintCount) % 2u) == 1u;
	}

	Super::BeginPlay();

	BodyMesh->SetVectorParameterValueOnMaterials(EnemyBodyColorParameter, FVector(BodyColor.R, BodyColor.G, BodyColor.B));

	if (Mannequin->IsReady())
	{
		// İnsan figürü yüklendi: silindir gizlenir, silah kutusu ele bağlanır.
		const UEGECharacterVisualSettings* Visuals = GetDefault<UEGECharacterVisualSettings>();
		BodyMesh->SetVisibility(false);
		WeaponMesh->AttachToComponent(Mannequin, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Visuals->WeaponBone);
		WeaponMesh->SetRelativeLocationAndRotation(Visuals->WeaponHandOffset, Visuals->WeaponHandRotation);
		WeaponMesh->SetRelativeScale3D(Visuals->HeldWeaponSize / EGEEngineAssets::BasicShapeSize);
		WeaponMesh->SetVectorParameterValueOnMaterials(EnemyBodyColorParameter, FVector(WeaponColor.R, WeaponColor.G, WeaponColor.B));
	}
	Health->OnVitalStateChanged.AddUObject(this, &AEGEEnemyCharacter::HandleVitalStateChanged);
}

UEGECharacterMovementComponent* AEGEEnemyCharacter::GetEGEMovement() const
{
	return Cast<UEGECharacterMovementComponent>(GetCharacterMovement());
}

AEGEEnemyController* AEGEEnemyCharacter::GetEnemyController() const
{
	return Cast<AEGEEnemyController>(GetController());
}

bool AEGEEnemyCharacter::IsNeutralized() const
{
	if (!Health->IsFunctional())
	{
		return true;
	}

	const AEGEEnemyController* EnemyController = GetEnemyController();
	return EnemyController != nullptr && EnemyController->GetState() == EEGEEnemyState::Arrested;
}

void AEGEEnemyCharacter::SetWeaponVisible(const bool bVisible)
{
	WeaponMesh->SetVisibility(bVisible);
}

float AEGEEnemyCharacter::ReceiveBulletHit(const FEGEBulletHit& BulletHit)
{
	return Health->ApplyBulletHit(BulletHit);
}

void AEGEEnemyCharacter::Interact(AActor* InstigatorActor)
{
	if (AEGEEnemyController* EnemyController = GetEnemyController())
	{
		EnemyController->TryArrest(InstigatorActor);
	}
}

void AEGEEnemyCharacter::HandleVitalStateChanged(const EEGEVitalState OldState, const EEGEVitalState NewState)
{
	if (NewState != EEGEVitalState::Incapacitated && NewState != EEGEVitalState::Dead)
	{
		return;
	}

	// Yere yığılır: gövde yatar, silah düşer, artık kimsenin yolunu kesmez. Mermiler gövdeye çarpmayı sürdürür.
	EnemyWeapon->StopFiring();
	SetWeaponVisible(false);
	if (Mannequin->IsReady())
	{
		Mannequin->PlayDeath();
	}
	else
	{
		BodyMesh->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -CollapsedDrop), FRotator(CollapsedPitch, 0.0, 0.0));
	}
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(EGECollision::Interaction, ECR_Ignore);

	if (UEGECharacterMovementComponent* Movement = GetEGEMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
}
