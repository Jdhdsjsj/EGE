// EGE Bodycam - elektrik devresine bağlı, vurulabilir ışık.

#include "Environment/EGELightFixture.h"

#include "Audio/EGEAudioSubsystem.h"
#include "Ballistics/EGEBallisticsTypes.h"
#include "Core/EGEEngineAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AEGELightFixture::AEGELightFixture()
{
	PrimaryActorTick.bCanEverTick = false;

	Housing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Housing"));
	SetRootComponent(Housing);
	Housing->SetMobility(EComponentMobility::Movable);
	Housing->SetCanEverAffectNavigation(false);
	Housing->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(EGEEngineAssets::CubeMesh);
	if (CubeMesh.Succeeded())
	{
		Housing->SetStaticMesh(CubeMesh.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Housing);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Candelas);

	ApplyLight();
}

void AEGELightFixture::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyLight();
}

void AEGELightFixture::ApplyLight()
{
	Housing->SetRelativeScale3D(HousingSize / EGEEngineAssets::BasicShapeSize);

	// Işık armatürün altındadır; armatürün ölçeği ışığın konumunu bozmasın diye ölçek tersine çevrilir.
	Light->SetUsingAbsoluteScale(true);
	Light->SetRelativeLocation(FVector(0.0, 0.0, -LightDrop / FMath::Max(static_cast<float>(HousingSize.Z) / EGEEngineAssets::BasicShapeSize, UE_KINDA_SMALL_NUMBER)));
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(AttenuationRadius);
	Light->SetLightColor(LightColor);
	Light->SetCastShadows(bCastShadows);
	Light->SetVisibility(IsLit());
}

void AEGELightFixture::SetPowered(const bool bInPowered)
{
	bPowered = bInPowered;
	Light->SetVisibility(IsLit());
}

float AEGELightFixture::ReceiveBulletHit(const FEGEBulletHit& BulletHit)
{
	if (!bBroken)
	{
		bBroken = true;
		Light->SetVisibility(false);

		if (UEGEAudioSubsystem* Audio = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UEGEAudioSubsystem>() : nullptr)
		{
			Audio->PlayAt(EEGESound::LightPop, GetActorLocation(), EEGESoundCategory::Impact, 1.0f, true);
		}
	}

	return FMath::Min(BulletHit.EnergyJoules, BulletEnergyLoss);
}
