// EGE Bodycam - kırılabilir cam.

#include "Environment/EGEGlassPane.h"

#include "Audio/EGEAudioSubsystem.h"
#include "Ballistics/EGEBallisticsSettings.h"
#include "Ballistics/EGEBallisticsTypes.h"
#include "Core/EGENoiseSubsystem.h"
#include "Environment/EGEEnvironmentSettings.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

AEGEGlassPane::AEGEGlassPane()
{
	Surface = EGESurface::Glass;
	BlockSize = FVector(2.0, 100.0, 120.0);

	// Cam görüşü kesmez: yapay zekâ arkasını görür, ses tıkanmaz.
	Block->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Block->SetMobility(EComponentMobility::Movable);
	Block->SetCanEverAffectNavigation(false);
}

void AEGEGlassPane::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInterface* Glass = Cast<UMaterialInterface>(GetDefault<UEGEEnvironmentSettings>()->GlassMaterial.TryLoad()))
	{
		Block->SetMaterial(0, Glass);
	}
}

float AEGEGlassPane::ReceiveBulletHit(const FEGEBulletHit& BulletHit)
{
	const FEGESurfaceBallistics& Glass = GetDefault<UEGEBallisticsSettings>()->GetSurface(EGESurface::Glass);
	// Camın kalınlığı, levhanın en ince yatay kenarıdır (pencere hangi duvardaysa).
	const float Thickness = static_cast<float>(FMath::Min(BlockSize.X, BlockSize.Y));
	const float Absorbed = FMath::Min(BulletHit.EnergyJoules, Glass.EntryEnergyLoss + Thickness * Glass.EnergyLossPerCm);

	if (!bBroken)
	{
		bBroken = true;
		Block->SetVisibility(false);
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		const FVector Location = GetActorLocation();
		UEGENoiseSubsystem::Report(this, EEGENoiseType::BulletImpact, Location, BreakLoudness, BreakNoiseRange, BulletHit.Instigator.Get());
		if (UEGEAudioSubsystem* Audio = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UEGEAudioSubsystem>() : nullptr)
		{
			Audio->PlayAt(EEGESound::GlassBreak, Location, EEGESoundCategory::Impact, 1.0f, true);
		}
	}

	return Absorbed;
}
