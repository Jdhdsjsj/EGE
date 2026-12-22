// EGE Bodycam - haritanın ortam ayarları.

#include "Environment/EGEAmbienceActor.h"

#include "Audio/EGEAudioSubsystem.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"

AEGEAmbienceActor::AEGEAmbienceActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AEGEAmbienceActor::BeginPlay()
{
	Super::BeginPlay();

	if (UEGEAudioSubsystem* Audio = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UEGEAudioSubsystem>() : nullptr)
	{
		Audio->SetRainIntensity(RainIntensity);
	}
}
