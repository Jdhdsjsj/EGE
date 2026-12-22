// EGE Bodycam - silahtan atılan fiziksel parça (boş kovan, bırakılan şarjör).

#include "Weapons/EGEEjectedProp.h"

#include "Core/EGECollision.h"
#include "Core/EGEEngineAssets.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AEGEEjectedProp::AEGEEjectedProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);

	// Küçük parçalar karakteri itmemeli, mermiyi ve namlu taramasını kesmemeli, kamerayı engellememelidir.
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(EGECollision::Projectile, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(EGECollision::WeaponClearance, ECR_Ignore);
	Mesh->SetNotifyRigidBodyCollision(true);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetUseCCD(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(EGEEngineAssets::CubeMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(EGEEngineAssets::CylinderMesh);
	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
}

void AEGEEjectedProp::Launch(const FVector& SizeCm, const bool bCylinder, const FVector& LinearVelocity, const FVector& AngularVelocity, const EEGENoiseType InNoiseType)
{
	NoiseType = InNoiseType;
	NoisyBounces = 0;

	Mesh->SetStaticMesh(bCylinder ? CylinderMesh.Get() : CubeMesh.Get());
	SetActorScale3D(SizeCm / EGEEngineAssets::BasicShapeSize);

	Mesh->SetSimulatePhysics(true);
	Mesh->SetMassOverrideInKg(NAME_None, MassKg, true);
	Mesh->SetPhysicsLinearVelocity(LinearVelocity);
	Mesh->SetPhysicsAngularVelocityInDegrees(AngularVelocity);
	Mesh->OnComponentHit.AddUniqueDynamic(this, &AEGEEjectedProp::HandleHit);

	SetLifeSpan(Lifetime);
}

void AEGEEjectedProp::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, const FVector NormalImpulse, const FHitResult& Hit)
{
	if (NoisyBounces >= MaxNoisyBounces || NormalImpulse.Size() < MinNoiseImpulse)
	{
		return;
	}

	++NoisyBounces;
	UEGENoiseSubsystem::Report(this, NoiseType, Hit.ImpactPoint, NoiseLoudness, NoiseRange, GetInstigator());
}
