// EGE Bodycam - ses alt sistemi.

#include "Audio/EGEAudioSubsystem.h"

#include "EGEBodycam.h"
#include "Ballistics/EGEBallisticsSettings.h"
#include "Ballistics/EGEProjectileSubsystem.h"
#include "Core/EGECollision.h"
#include "Core/EGENoiseSubsystem.h"
#include "Health/EGEHealthComponent.h"

#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float CmPerMeter = 100.0f;
	constexpr float SecondsPerMinute = 60.0f;

	// Yankı etkinleştirilirken kullanılan etiket ve öncelik.
	const FName AcousticsReverbTag(TEXT("EGEAcoustics"));
	constexpr float AcousticsReverbPriority = 1.0f;

	// Döngülü sesler bu düzeyin altında durdurulur.
	constexpr float SilentVolume = 0.01f;

	// Adım zemini aranırken taramanın ayak hizasının üstünden başladığı yükseklik (cm).
	constexpr float FootstepProbeLift = 20.0f;

	EEGESound GetImpactSound(const EPhysicalSurface Surface)
	{
		if (Surface == EGESurface::MetalThin || Surface == EGESurface::MetalThick || Surface == EGESurface::MetalGrate)
		{
			return EEGESound::ImpactMetal;
		}
		if (Surface == EGESurface::Wood || Surface == EGESurface::WoodDebris || Surface == EGESurface::Drywall
			|| Surface == EGESurface::Flesh || Surface == EGESurface::Mud || Surface == EGESurface::Water || Surface == EGESurface::BodyArmor)
		{
			return EEGESound::ImpactSoft;
		}
		return EEGESound::ImpactHard;
	}
}

TStatId UEGEAudioSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEGEAudioSubsystem, STATGROUP_Tickables);
}

bool UEGEAudioSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UEGEAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UEGENoiseSubsystem* Noises = InWorld.GetSubsystem<UEGENoiseSubsystem>())
	{
		Noises->OnNoise.AddUObject(this, &UEGEAudioSubsystem::HandleNoise);
	}
	if (UEGEProjectileSubsystem* Projectiles = InWorld.GetSubsystem<UEGEProjectileSubsystem>())
	{
		Projectiles->OnBulletImpact.AddUObject(this, &UEGEAudioSubsystem::HandleBulletImpact);
		Projectiles->OnBulletFlyby.AddUObject(this, &UEGEAudioSubsystem::HandleBulletFlyby);
	}

	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();
	RadioTimer = FMath::FRandRange(Settings->RadioIntervalMin, FMath::Max(Settings->RadioIntervalMin, Settings->RadioIntervalMax));

	// İç ve dış mekân yankıları asset olmadan, çalışma anında tanımlanır.
	InteriorReverb = NewObject<UReverbEffect>(this);
	InteriorReverb->DecayTime = Settings->InteriorDecayTime;
	ExteriorReverb = NewObject<UReverbEffect>(this);
	ExteriorReverb->DecayTime = Settings->ExteriorDecayTime;
}

void UEGEAudioSubsystem::Deinitialize()
{
	if (const UWorld* World = GetWorld())
	{
		if (UEGENoiseSubsystem* Noises = World->GetSubsystem<UEGENoiseSubsystem>())
		{
			Noises->OnNoise.RemoveAll(this);
		}
		if (UEGEProjectileSubsystem* Projectiles = World->GetSubsystem<UEGEProjectileSubsystem>())
		{
			Projectiles->OnBulletImpact.RemoveAll(this);
			Projectiles->OnBulletFlyby.RemoveAll(this);
		}
	}

	Super::Deinitialize();
}

// =============================================================================
// Kaynaklar
// =============================================================================

USoundBase* UEGEAudioSubsystem::GetSound(const EEGESound Sound)
{
	if (const TObjectPtr<USoundBase>* Loaded = LoadedSounds.Find(Sound))
	{
		return Loaded->Get();
	}
	if (MissingSounds.Contains(Sound))
	{
		return nullptr;
	}

	const FSoftObjectPath* Path = GetDefault<UEGEAudioSettings>()->Sounds.Find(Sound);
	USoundBase* Asset = Path != nullptr ? Cast<USoundBase>(Path->TryLoad()) : nullptr;
	if (Asset == nullptr)
	{
		MissingSounds.Add(Sound);
		UE_LOG(LogEGE, Warning, TEXT("[Audio] Sound %d is missing (%s). Run Tools\\Bootstrap.ps1 to generate the placeholder sounds."),
			static_cast<int32>(Sound), Path != nullptr ? *Path->ToString() : TEXT("no path"));
		return nullptr;
	}

	LoadedSounds.Add(Sound, Asset);
	return Asset;
}

USoundAttenuation* UEGEAudioSubsystem::GetAttenuation(const EEGESoundCategory Category)
{
	if (const TObjectPtr<USoundAttenuation>* Existing = Attenuations.Find(Category))
	{
		return Existing->Get();
	}

	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();
	const FEGESoundCategorySettings* CategorySettings = Settings->Categories.Find(Category);
	const float InnerRadius = CategorySettings != nullptr ? CategorySettings->InnerRadius : 0.0f;
	const float FalloffDistance = CategorySettings != nullptr ? CategorySettings->FalloffDistance : 0.0f;

	USoundAttenuation* Asset = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& Attenuation = Asset->Attenuation;
	Attenuation.bAttenuate = true;
	Attenuation.bSpatialize = true;
	Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Attenuation.AttenuationShapeExtents = FVector(InnerRadius, 0.0, 0.0);
	Attenuation.FalloffDistance = FalloffDistance;

	// Duvar arkasındaki sesler boğuklaşır ve kısılır.
	Attenuation.bEnableOcclusion = true;
	Attenuation.OcclusionTraceChannel = ECC_Visibility;
	Attenuation.OcclusionLowPassFilterFrequency = Settings->OcclusionLowPassFrequency;
	Attenuation.OcclusionVolumeAttenuation = Settings->OcclusionVolume;

	Attenuations.Add(Category, Asset);
	return Asset;
}

const APawn* UEGEAudioSubsystem::GetLocalPawn() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	return PlayerController != nullptr ? PlayerController->GetPawn() : nullptr;
}

bool UEGEAudioSubsystem::GetListenerLocation(FVector& OutLocation) const
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	if (PlayerController == nullptr)
	{
		return false;
	}

	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(OutLocation, ViewRotation);
	return true;
}

EEGESound UEGEAudioSubsystem::GetFootstepSound(const FVector& Location) const
{
	const UWorld* World = GetWorld();
	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEFootstepSurface), false);
	Params.bReturnPhysicalMaterial = true;

	FHitResult Hit;
	const FVector Start = Location + FVector(0.0, 0.0, FootstepProbeLift);
	const FVector End = Location - FVector(0.0, 0.0, Settings->FootstepSurfaceProbe);
	if (World == nullptr || !World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params) || !Hit.PhysMaterial.IsValid())
	{
		return EEGESound::FootstepHard;
	}

	const EPhysicalSurface Surface = Hit.PhysMaterial->SurfaceType.GetValue();
	if (Surface == EGESurface::MetalThin || Surface == EGESurface::MetalThick || Surface == EGESurface::MetalGrate)
	{
		return EEGESound::FootstepMetal;
	}
	if (Surface == EGESurface::GlassDebris || Surface == EGESurface::WoodDebris || Surface == EGESurface::Glass)
	{
		return EEGESound::FootstepDebris;
	}
	if (Surface == EGESurface::Water || Surface == EGESurface::WetConcrete)
	{
		return EEGESound::FootstepWater;
	}
	if (Surface == EGESurface::Wood || Surface == EGESurface::Mud || Surface == EGESurface::Drywall)
	{
		return EEGESound::FootstepSoft;
	}
	return EEGESound::FootstepHard;
}

// =============================================================================
// Çalma
// =============================================================================

void UEGEAudioSubsystem::PlayNow(const EEGESound Sound, const FVector& Location, const EEGESoundCategory Category, const float Volume)
{
	USoundBase* Asset = GetSound(Sound);
	if (Asset == nullptr || Volume <= 0.0f)
	{
		return;
	}

	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();
	const FEGESoundCategorySettings* CategorySettings = Settings->Categories.Find(Category);
	const float CategoryVolume = CategorySettings != nullptr ? CategorySettings->Volume : 1.0f;
	const float Pitch = 1.0f + FMath::FRandRange(-Settings->PitchVariation, Settings->PitchVariation);

	UGameplayStatics::PlaySoundAtLocation(this, Asset, Location, FRotator::ZeroRotator, Volume * CategoryVolume * Settings->MasterVolume, Pitch, 0.0f, GetAttenuation(Category));
}

void UEGEAudioSubsystem::PlayAt(const EEGESound Sound, const FVector& Location, const EEGESoundCategory Category, const float VolumeScale, const bool bPropagate)
{
	float Delay = 0.0f;
	FVector Listener;
	if (bPropagate && GetListenerLocation(Listener))
	{
		const float SpeedOfSound = GetDefault<UEGEBallisticsSettings>()->SpeedOfSound * CmPerMeter;
		Delay = SpeedOfSound > 0.0f ? static_cast<float>(FVector::Dist(Listener, Location)) / SpeedOfSound : 0.0f;
	}

	if (Delay < GetDefault<UEGEAudioSettings>()->MinPropagationDelay)
	{
		PlayNow(Sound, Location, Category, VolumeScale);
		return;
	}

	FPendingSound Entry;
	Entry.Sound = Sound;
	Entry.Category = Category;
	Entry.Location = Location;
	Entry.Volume = VolumeScale;
	Entry.TimeRemaining = Delay;
	Pending.Add(Entry);
}

void UEGEAudioSubsystem::Play2D(const EEGESound Sound, const float Volume)
{
	if (USoundBase* Asset = GetSound(Sound))
	{
		UGameplayStatics::PlaySound2D(this, Asset, Volume * GetDefault<UEGEAudioSettings>()->MasterVolume);
	}
}

void UEGEAudioSubsystem::SetRainIntensity(const float Intensity)
{
	RainIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
}

// =============================================================================
// Olaylar
// =============================================================================

void UEGEAudioSubsystem::HandleNoise(const FEGENoiseEvent& Noise)
{
	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();
	const float EventVolume = FMath::Clamp(Noise.Loudness, Settings->MinEventVolume, 1.0f);

	switch (Noise.Type)
	{
	case EEGENoiseType::Footstep:
		PlayAt(GetFootstepSound(Noise.Location), Noise.Location, EEGESoundCategory::Footstep, EventVolume, true);
		break;
	case EEGENoiseType::DoorCreak:
		PlayAt(EEGESound::DoorCreak, Noise.Location, EEGESoundCategory::Door, EventVolume, true);
		break;
	case EEGENoiseType::DoorSlam:
		PlayAt(EEGESound::DoorSlam, Noise.Location, EEGESoundCategory::Door, EventVolume, true);
		break;
	case EEGENoiseType::DoorRattle:
		PlayAt(EEGESound::DoorRattle, Noise.Location, EEGESoundCategory::Door, EventVolume, true);
		break;
	case EEGENoiseType::DoorBreach:
		PlayAt(EEGESound::DoorBreach, Noise.Location, EEGESoundCategory::Door, 1.0f, true);
		break;
	case EEGENoiseType::ShellCasing:
		PlayAt(EEGESound::Casing, Noise.Location, EEGESoundCategory::Small, 1.0f, true);
		break;
	case EEGENoiseType::Equipment:
		PlayAt(EEGESound::Equipment, Noise.Location, EEGESoundCategory::Small, 1.0f, true);
		break;
	case EEGENoiseType::Voice:
		PlayAt(FMath::RandBool() ? EEGESound::VoiceShoutA : EEGESound::VoiceShoutB, Noise.Location, EEGESoundCategory::Voice, 1.0f, true);
		break;
	case EEGENoiseType::Gunshot:
	{
		// Kendi atışın gecikmesiz ve yakın kayıtla; başkasınınki mesafeye göre gecikir ve uzaksa boğuklaşır.
		const bool bOwnShot = Noise.Instigator != nullptr && Noise.Instigator == GetLocalPawn();
		const bool bRifle = Noise.Loudness >= Settings->RifleLoudnessThreshold;

		FVector Listener;
		const bool bDistant = !bOwnShot && GetListenerLocation(Listener) && FVector::Dist(Listener, Noise.Location) > Settings->DistantGunshotDistance;

		EEGESound Sound = bRifle ? EEGESound::GunshotRifleClose : EEGESound::GunshotPistolClose;
		if (bDistant)
		{
			Sound = bRifle ? EEGESound::GunshotRifleDistant : EEGESound::GunshotPistolDistant;
		}
		PlayAt(Sound, Noise.Location, EEGESoundCategory::Gunshot, 1.0f, !bOwnShot);
		break;
	}
	default:
		// Mermi isabeti HandleBulletImpact içinde, yüzey bilgisiyle çalınır.
		break;
	}
}

void UEGEAudioSubsystem::HandleBulletImpact(const FEGEBulletImpact& Impact)
{
	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();
	const float Volume = FMath::Clamp(Impact.EnergyJoules / Settings->ImpactReferenceEnergy, Settings->MinEventVolume, 1.0f);

	PlayAt(GetImpactSound(Impact.Surface), Impact.Hit.ImpactPoint, EEGESoundCategory::Impact, Volume, true);
	if (Impact.Result == EEGEImpactResult::Ricocheted)
	{
		PlayAt(EEGESound::Ricochet, Impact.Hit.ImpactPoint, EEGESoundCategory::Impact, Volume, true);
	}
}

void UEGEAudioSubsystem::HandleBulletFlyby(const FEGEBulletFlyby& Flyby)
{
	// Çatlama yalnızca yerel oyuncu için ve yalnızca ses üstü mermide duyulur; silah sesinden önce gelir.
	if (!Flyby.bSupersonic || Flyby.Listener.Get() != GetLocalPawn())
	{
		return;
	}

	const float Radius = GetDefault<UEGEBallisticsSettings>()->FlybyRadius;
	const float Closeness = Radius > 0.0f ? FMath::Clamp(1.0f - Flyby.Distance / Radius, 0.0f, 1.0f) : 1.0f;
	PlayAt(EEGESound::BulletCrack, Flyby.ClosestPoint, EEGESoundCategory::Crack, FMath::Max(Closeness, GetDefault<UEGEAudioSettings>()->MinEventVolume), false);
}

// =============================================================================
// Kare güncellemesi
// =============================================================================

void UEGEAudioSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Yoldaki sesler: süresi dolan çalınır.
	for (int32 Index = Pending.Num() - 1; Index >= 0; --Index)
	{
		Pending[Index].TimeRemaining -= DeltaTime;
		if (Pending[Index].TimeRemaining <= 0.0f)
		{
			const FPendingSound Entry = Pending[Index];
			Pending.RemoveAtSwap(Index);
			PlayNow(Entry.Sound, Entry.Location, Entry.Category, Entry.Volume);
		}
	}

	AcousticsTimer -= DeltaTime;
	if (AcousticsTimer <= 0.0f)
	{
		AcousticsTimer = GetDefault<UEGEAudioSettings>()->AcousticsInterval;
		UpdateAcoustics();
	}

	UpdateBody(DeltaTime);
	UpdateAmbience(DeltaTime);
}

void UEGEAudioSubsystem::UpdateAcoustics()
{
	const UWorld* World = GetWorld();
	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();

	FVector Listener;
	if (World == nullptr || !GetListenerLocation(Listener))
	{
		return;
	}

	// Dinleyicinin üstünde tavan var mı?
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEAcousticsProbe), false, GetLocalPawn());
	FHitResult Hit;
	const bool bNowIndoors = World->LineTraceSingleByChannel(Hit, Listener, Listener + FVector(0.0, 0.0, Settings->CeilingProbeHeight), ECC_Visibility, Params);

	if (bAcousticsInitialized && bNowIndoors == bIndoors)
	{
		return;
	}

	bIndoors = bNowIndoors;
	bAcousticsInitialized = true;

	UGameplayStatics::ActivateReverbEffect(this, bIndoors ? InteriorReverb.Get() : ExteriorReverb.Get(), AcousticsReverbTag, AcousticsReverbPriority,
		bIndoors ? Settings->InteriorReverbVolume : Settings->ExteriorReverbVolume, Settings->ReverbFadeTime);
}

void UEGEAudioSubsystem::UpdateLoop(TObjectPtr<UAudioComponent>& Component, const EEGESound Sound, const float Volume)
{
	if (Volume < SilentVolume)
	{
		if (Component != nullptr && Component->IsPlaying())
		{
			Component->Stop();
		}
		return;
	}

	if (Component == nullptr)
	{
		USoundBase* Asset = GetSound(Sound);
		if (Asset == nullptr)
		{
			return;
		}
		// Bileşen ses bittiğinde kendini yok etmez; durdurulup yeniden başlatılır.
		Component = UGameplayStatics::SpawnSound2D(this, Asset, Volume, 1.0f, 0.0f, nullptr, false, false);
	}

	if (Component != nullptr)
	{
		if (!Component->IsPlaying())
		{
			Component->Play();
		}
		Component->SetVolumeMultiplier(Volume);
	}
}

void UEGEAudioSubsystem::UpdateBody(const float DeltaTime)
{
	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();
	const APawn* Pawn = GetLocalPawn();
	const UEGEHealthComponent* Health = Pawn != nullptr ? Pawn->FindComponentByClass<UEGEHealthComponent>() : nullptr;
	if (Health == nullptr)
	{
		return;
	}

	// --- Kalp atışı: nabız yükseldikçe duyulur ve sıklaşır ---
	const float HeartRate = Health->GetHeartRate();
	HeartbeatTimer -= DeltaTime;
	if (HeartRate > Settings->HeartbeatAudibleRate && HeartbeatTimer <= 0.0f)
	{
		const float Range = FMath::Max(Settings->HeartbeatFullRate - Settings->HeartbeatAudibleRate, 1.0f);
		const float Level = FMath::Clamp((HeartRate - Settings->HeartbeatAudibleRate) / Range, 0.0f, 1.0f);
		Play2D(EEGESound::Heartbeat, Level * Settings->HeartbeatVolume);
		HeartbeatTimer = SecondsPerMinute / HeartRate;
	}

	// --- Kulak çınlaması ---
	UpdateLoop(TinnitusComponent, EEGESound::TinnitusLoop, Health->GetTinnitus() * Settings->TinnitusVolume * Settings->MasterVolume);
}

void UEGEAudioSubsystem::UpdateAmbience(const float DeltaTime)
{
	const UEGEAudioSettings* Settings = GetDefault<UEGEAudioSettings>();

	// --- Telsiz cızırtısı ---
	if (Settings->bRadioChatter && GetLocalPawn() != nullptr)
	{
		RadioTimer -= DeltaTime;
		if (RadioTimer <= 0.0f)
		{
			Play2D(EEGESound::RadioSquelch, Settings->RadioVolume);
			RadioTimer = FMath::FRandRange(Settings->RadioIntervalMin, FMath::Max(Settings->RadioIntervalMin, Settings->RadioIntervalMax));
		}
	}

	// --- Yağmur: dışarıda yüksek, içeride kısık ---
	const float TargetVolume = RainIntensity * (bIndoors ? Settings->RainInteriorVolume : Settings->RainExteriorVolume) * Settings->MasterVolume;
	RainVolume = FMath::FInterpTo(RainVolume, TargetVolume, DeltaTime, Settings->RainFadeSpeed);
	UpdateLoop(RainComponent, EEGESound::RainLoop, RainVolume);
}
