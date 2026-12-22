// EGE Bodycam - yüzey türü taşıyan yapı bloğu.

#include "Environment/EGESurfaceBlock.h"

#include "Ballistics/EGEProjectileSubsystem.h"
#include "Core/EGEEngineAssets.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AEGESurfaceBlock::AEGESurfaceBlock()
{
	PrimaryActorTick.bCanEverTick = false;

	Block = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Block"));
	SetRootComponent(Block);
	Block->SetMobility(EComponentMobility::Static);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(EGEEngineAssets::CubeMesh);
	if (CubeMesh.Succeeded())
	{
		Block->SetStaticMesh(CubeMesh.Object);
	}
}

void AEGESurfaceBlock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Block->SetRelativeScale3D(BlockSize / EGEEngineAssets::BasicShapeSize);
}

void AEGESurfaceBlock::BeginPlay()
{
	Super::BeginPlay();

	const UWorld* World = GetWorld();
	if (UEGEProjectileSubsystem* Projectiles = World != nullptr ? World->GetSubsystem<UEGEProjectileSubsystem>() : nullptr)
	{
		Block->SetPhysMaterialOverride(Projectiles->GetSurfaceMaterial(Surface.GetValue()));
	}
}
