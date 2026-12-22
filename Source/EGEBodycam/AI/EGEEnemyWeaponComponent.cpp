// EGE Bodycam - düşmanın silahı.

#include "AI/EGEEnemyWeaponComponent.h"

#include "Ballistics/EGEProjectileSubsystem.h"
#include "Core/EGENoiseSubsystem.h"

#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
	constexpr float SecondsPerMinute = 60.0f;
}

UEGEEnemyWeaponComponent::UEGEEnemyWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// 9 mm tam metal gömlek, 124 grain.
	Ammo.Caliber = TEXT("9x19");
	Ammo.MassGrams = 8.0f;
	Ammo.DiameterMm = 9.0f;
	Ammo.MuzzleVelocityMps = 360.0f;
	Ammo.DragCoefficient = 0.45f;
	Ammo.PenetrationFactor = 0.6f;
}

void UEGEEnemyWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	RoundsInMagazine = MagazineCapacity;

	AActor* Owner = GetOwner();
	if (Owner != nullptr && Owner->GetRootComponent() != nullptr)
	{
		MuzzleFlash = NewObject<UPointLightComponent>(Owner, TEXT("EnemyMuzzleFlash"));
		MuzzleFlash->SetupAttachment(Owner->GetRootComponent());
		MuzzleFlash->SetMobility(EComponentMobility::Movable);
		MuzzleFlash->SetRelativeLocation(MuzzleOffset);
		MuzzleFlash->SetIntensityUnits(ELightUnits::Candelas);
		MuzzleFlash->SetIntensity(MuzzleFlashIntensity);
		MuzzleFlash->SetLightColor(MuzzleFlashColor);
		MuzzleFlash->SetAttenuationRadius(MuzzleFlashRadius);
		MuzzleFlash->SetCastShadows(false);
		MuzzleFlash->SetVisibility(false);
		MuzzleFlash->RegisterComponent();
	}
}

FVector UEGEEnemyWeaponComponent::GetMuzzleLocation() const
{
	const AActor* Owner = GetOwner();
	return Owner != nullptr ? Owner->GetActorTransform().TransformPosition(MuzzleOffset) : FVector::ZeroVector;
}

void UEGEEnemyWeaponComponent::FireAt(const FVector& TargetLocation, const float ErrorScale, const FVector& InMuzzleOffset)
{
	Target = TargetLocation;
	AimErrorScale = FMath::Max(ErrorScale, 0.0f);
	ExtraMuzzleOffset = InMuzzleOffset;

	if (!bFiring)
	{
		bFiring = true;
		ShotsLeftInBurst = FMath::RandRange(BurstMin, FMath::Max(BurstMin, BurstMax));
	}
}

void UEGEEnemyWeaponComponent::StopFiring()
{
	bFiring = false;
	ShotsLeftInBurst = 0;
}

void UEGEEnemyWeaponComponent::StartReload()
{
	if (IsReloading() || RoundsInMagazine >= MagazineCapacity)
	{
		return;
	}

	ReloadTimeRemaining = ReloadTime;
	OnReloadStarted.Broadcast();
}

void UEGEEnemyWeaponComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (MuzzleFlashTimeRemaining > 0.0f)
	{
		MuzzleFlashTimeRemaining -= DeltaTime;
		if (MuzzleFlashTimeRemaining <= 0.0f && MuzzleFlash != nullptr)
		{
			MuzzleFlash->SetVisibility(false);
		}
	}

	if (ReloadTimeRemaining > 0.0f)
	{
		ReloadTimeRemaining -= DeltaTime;
		if (ReloadTimeRemaining <= 0.0f)
		{
			RoundsInMagazine = MagazineCapacity;
		}
		return;
	}

	TimeUntilNextShot -= DeltaTime;
	if (!bFiring || TimeUntilNextShot > 0.0f)
	{
		return;
	}

	if (RoundsInMagazine <= 0)
	{
		StartReload();
		return;
	}

	FireShot();

	--ShotsLeftInBurst;
	if (ShotsLeftInBurst > 0)
	{
		TimeUntilNextShot = SecondsPerMinute / RoundsPerMinute;
	}
	else
	{
		// Seri bitti: kısa bir duraklamadan sonra yenisi başlar.
		ShotsLeftInBurst = FMath::RandRange(BurstMin, FMath::Max(BurstMin, BurstMax));
		TimeUntilNextShot = FMath::FRandRange(BurstPauseMin, FMath::Max(BurstPauseMin, BurstPauseMax));
	}
}

void UEGEEnemyWeaponComponent::FireShot()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (World == nullptr || Owner == nullptr)
	{
		return;
	}

	--RoundsInMagazine;

	const FVector Muzzle = GetMuzzleLocation() + ExtraMuzzleOffset;
	const FVector Aim = (Target - Muzzle).GetSafeNormal();
	const FVector Direction = FMath::VRandCone(Aim, FMath::DegreesToRadians(BaseAimError * AimErrorScale));

	if (UEGEProjectileSubsystem* Projectiles = World->GetSubsystem<UEGEProjectileSubsystem>())
	{
		Projectiles->FireBullet(Ammo, Muzzle, Direction, Owner);
	}

	if (MuzzleFlash != nullptr)
	{
		MuzzleFlash->SetVisibility(true);
		MuzzleFlashTimeRemaining = MuzzleFlashDuration;
	}

	UEGENoiseSubsystem::Report(this, EEGENoiseType::Gunshot, Muzzle, GunshotLoudness, GunshotRange, Owner);
	OnFired.Broadcast();
}
