// EGE Bodycam - rehine.

#include "Mission/EGEHostage.h"

#include "Character/EGEMannequinComponent.h"
#include "Core/EGECollision.h"
#include "Core/EGEEngineAssets.h"
#include "Health/EGEHealthComponent.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName HostageBodyColorParameter(TEXT("Color"));
}

AEGEHostage::AEGEHostage()
{
	PrimaryActorTick.bCanEverTick = false;

	// Rehineyi kimse yönetmez.
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->SetCollisionResponseToChannel(EGECollision::Interaction, ECR_Block);

	Health = CreateDefaultSubobject<UEGEHealthComponent>(TEXT("Health"));
	Health->bHasArmor = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(EGEEngineAssets::CylinderMesh);
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetStaticMesh(CylinderFinder.Object);
	BodyMesh->SetRelativeScale3D(FVector(BodySize.X, BodySize.X, BodySize.Y) / EGEEngineAssets::BasicShapeSize);

	Mannequin = CreateDefaultSubobject<UEGEMannequinComponent>(TEXT("Mannequin"));
	Mannequin->SetupAttachment(GetCapsuleComponent());
	Mannequin->SetRelativeLocation(FVector(0.0, 0.0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	Mannequin->Stance = EEGEMannequinStance::Unarmed;
	Mannequin->bUseAlternateBody = true;
}

void AEGEHostage::BeginPlay()
{
	Mannequin->bApplyPaint = true;
	Mannequin->Paint = MannequinPaint;

	Super::BeginPlay();

	BodyMesh->SetRelativeScale3D(FVector(BodySize.X, BodySize.X, BodySize.Y) / EGEEngineAssets::BasicShapeSize);
	BodyMesh->SetVectorParameterValueOnMaterials(HostageBodyColorParameter, FVector(BodyColor.R, BodyColor.G, BodyColor.B));

	if (Mannequin->IsReady())
	{
		BodyMesh->SetVisibility(false);
	}
	Health->OnVitalStateChanged.AddUObject(this, &AEGEHostage::HandleVitalStateChanged);
}

void AEGEHostage::HandleVitalStateChanged(const EEGEVitalState OldState, const EEGEVitalState NewState)
{
	if (NewState == EEGEVitalState::Incapacitated || NewState == EEGEVitalState::Dead)
	{
		Mannequin->PlayDeath();
	}
}

bool AEGEHostage::IsAlive() const
{
	return Health->IsFunctional();
}

float AEGEHostage::ReceiveBulletHit(const FEGEBulletHit& BulletHit)
{
	return Health->ApplyBulletHit(BulletHit);
}

void AEGEHostage::Interact(AActor* InstigatorActor)
{
	if (IsAlive())
	{
		bSecured = true;
	}
}
