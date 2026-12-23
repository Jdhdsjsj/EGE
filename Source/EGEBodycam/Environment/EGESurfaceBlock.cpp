// EGE Bodycam - yüzey türü taşıyan yapı bloğu.

#include "Environment/EGESurfaceBlock.h"

#include "Ballistics/EGEProjectileSubsystem.h"
#include "Core/EGEEngineAssets.h"
#include "Environment/EGEEnvironmentSettings.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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

	ApplySurfaceLook();
}

void AEGESurfaceBlock::ApplySurfaceLook()
{
	// M_Surface materyalinin parametre adları (Tools/Editor/build_materials.py ile aynı olmalı).
	static const FName TintParameter(TEXT("Tint"));
	static const FName RoughnessMinParameter(TEXT("RoughnessMin"));
	static const FName RoughnessMaxParameter(TEXT("RoughnessMax"));
	static const FName MetallicParameter(TEXT("Metallic"));
	static const FName MacroScaleParameter(TEXT("MacroScale"));
	static const FName FineScaleParameter(TEXT("FineScale"));
	static const FName MacroContrastParameter(TEXT("MacroContrast"));
	static const FName FineContrastParameter(TEXT("FineContrast"));

	const UEGEEnvironmentSettings* Settings = GetDefault<UEGEEnvironmentSettings>();
	UMaterialInterface* Master = Cast<UMaterialInterface>(Settings->SurfaceMaterial.TryLoad());
	if (Master == nullptr)
	{
		return;
	}

	UMaterialInstanceDynamic* Instance = Block->CreateDynamicMaterialInstance(0, Master);
	if (Instance == nullptr)
	{
		return;
	}

	const FEGESurfaceLook& Look = Settings->GetLook(Surface.GetValue());
	Instance->SetVectorParameterValue(TintParameter, bOverrideTint ? TintOverride : Look.Tint);
	Instance->SetScalarParameterValue(RoughnessMinParameter, Look.RoughnessMin);
	Instance->SetScalarParameterValue(RoughnessMaxParameter, Look.RoughnessMax);
	Instance->SetScalarParameterValue(MetallicParameter, Look.Metallic);
	Instance->SetScalarParameterValue(MacroScaleParameter, Look.MacroScale);
	Instance->SetScalarParameterValue(FineScaleParameter, Look.FineScale);
	Instance->SetScalarParameterValue(MacroContrastParameter, Look.MacroContrast);
	Instance->SetScalarParameterValue(FineContrastParameter, Look.FineContrast);
}
