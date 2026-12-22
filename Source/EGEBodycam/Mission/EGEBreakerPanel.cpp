// EGE Bodycam - elektrik panosu.

#include "Mission/EGEBreakerPanel.h"

#include "Audio/EGEAudioSubsystem.h"
#include "Core/EGECollision.h"
#include "Core/EGEEngineAssets.h"
#include "Core/EGENoiseSubsystem.h"
#include "Environment/EGELightFixture.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

AEGEBreakerPanel::AEGEBreakerPanel()
{
	PrimaryActorTick.bCanEverTick = false;

	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	SetRootComponent(Panel);
	Panel->SetCollisionResponseToChannel(EGECollision::Interaction, ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(EGEEngineAssets::CubeMesh);
	if (CubeMesh.Succeeded())
	{
		Panel->SetStaticMesh(CubeMesh.Object);
	}
	Panel->SetRelativeScale3D(PanelSize / EGEEngineAssets::BasicShapeSize);
}

void AEGEBreakerPanel::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Panel->SetRelativeScale3D(PanelSize / EGEEngineAssets::BasicShapeSize);
}

void AEGEBreakerPanel::BeginPlay()
{
	Super::BeginPlay();

	// Harita, şalter kapalı olarak kurulmuş olabilir.
	ApplyToFixtures();
}

void AEGEBreakerPanel::ApplyToFixtures() const
{
	for (TActorIterator<AEGELightFixture> It(GetWorld()); It; ++It)
	{
		if (It->Circuit == Circuit)
		{
			It->SetPowered(bPowerOn);
		}
	}
}

void AEGEBreakerPanel::Interact(AActor* InstigatorActor)
{
	SetPower(!bPowerOn, InstigatorActor);
}

void AEGEBreakerPanel::SetPower(const bool bOn, AActor* InstigatorActor)
{
	if (bPowerOn == bOn)
	{
		return;
	}

	bPowerOn = bOn;
	ApplyToFixtures();

	const FVector Location = GetActorLocation();
	UEGENoiseSubsystem::Report(this, EEGENoiseType::Equipment, Location, SwitchLoudness, SwitchNoiseRange, InstigatorActor);
	if (UEGEAudioSubsystem* Audio = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UEGEAudioSubsystem>() : nullptr)
	{
		Audio->PlayAt(EEGESound::BreakerClunk, Location, EEGESoundCategory::Door, 1.0f, true);
	}
}
