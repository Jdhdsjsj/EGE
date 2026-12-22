// EGE Bodycam - oyun içi gürültü olayları.

#include "Core/EGENoiseSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Perception/AISense_Hearing.h"

FName UEGENoiseSubsystem::GetNoiseTag(const EEGENoiseType Type)
{
	switch (Type)
	{
	case EEGENoiseType::Footstep:
		return FName(TEXT("Noise.Footstep"));
	case EEGENoiseType::DoorCreak:
		return FName(TEXT("Noise.DoorCreak"));
	case EEGENoiseType::DoorSlam:
		return FName(TEXT("Noise.DoorSlam"));
	case EEGENoiseType::DoorRattle:
		return FName(TEXT("Noise.DoorRattle"));
	case EEGENoiseType::DoorBreach:
		return FName(TEXT("Noise.DoorBreach"));
	case EEGENoiseType::Gunshot:
		return FName(TEXT("Noise.Gunshot"));
	case EEGENoiseType::BulletImpact:
		return FName(TEXT("Noise.BulletImpact"));
	case EEGENoiseType::ShellCasing:
		return FName(TEXT("Noise.ShellCasing"));
	case EEGENoiseType::Voice:
		return FName(TEXT("Noise.Voice"));
	case EEGENoiseType::Equipment:
		return FName(TEXT("Noise.Equipment"));
	}

	return NAME_None;
}

void UEGENoiseSubsystem::Report(const UObject* WorldContextObject, const EEGENoiseType Type, const FVector& Location, const float Loudness, const float MaxRange, AActor* Instigator)
{
	if (Loudness <= 0.0f || GEngine == nullptr)
	{
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	if (World == nullptr)
	{
		return;
	}

	UAISense_Hearing::ReportNoiseEvent(World, Location, Loudness, Instigator, MaxRange, GetNoiseTag(Type));

	if (UEGENoiseSubsystem* Subsystem = World->GetSubsystem<UEGENoiseSubsystem>())
	{
		FEGENoiseEvent Event;
		Event.Type = Type;
		Event.Location = Location;
		Event.Loudness = Loudness;
		Event.MaxRange = MaxRange;
		Event.Instigator = Instigator;
		Subsystem->OnNoise.Broadcast(Event);
	}
}
