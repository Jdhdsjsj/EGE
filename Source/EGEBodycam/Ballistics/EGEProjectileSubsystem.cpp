// EGE Bodycam - fiziksel mermi benzetimi.

#include "Ballistics/EGEProjectileSubsystem.h"

#include "Core/EGEUnits.h"
#include "Ballistics/EGEBallisticsSettings.h"
#include "Ballistics/EGEBulletTarget.h"
#include "Core/EGECollision.h"
#include "Core/EGENoiseSubsystem.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace
{
	constexpr float GramsPerKilogram = 1000.0f;
	constexpr float MmPerMeter = 1000.0f;

	// Hata ayıklama çiziminde çarpma noktasının boyutu (piksel).
	constexpr float DebugPointSize = 8.0f;

	/** Çekirdeğin kesit alanı (m²). */
	float GetCrossSectionArea(const FEGEAmmoSpec& Ammo)
	{
		const float RadiusMeters = Ammo.DiameterMm / MmPerMeter * 0.5f;
		return UE_PI * RadiusMeters * RadiusMeters;
	}

	/** Verilen enerjiye (joule) karşılık gelen hız (cm/sn). */
	float GetSpeedForEnergy(const FEGEAmmoSpec& Ammo, const float EnergyJoules)
	{
		const float MassKg = Ammo.MassGrams / GramsPerKilogram;
		return FMath::Sqrt(2.0f * FMath::Max(EnergyJoules, 0.0f) / MassKg) * EGEUnits::CmPerMeter;
	}
}

TStatId UEGEProjectileSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEGEProjectileSubsystem, STATGROUP_Tickables);
}

bool UEGEProjectileSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UEGEProjectileSubsystem::FireBullet(const FEGEAmmoSpec& Ammo, const FVector& Origin, const FVector& Direction, AActor* Instigator)
{
	const FVector UnitDirection = Direction.GetSafeNormal();
	if (UnitDirection.IsNearlyZero())
	{
		return;
	}

	FBullet Bullet;
	Bullet.Position = Origin;
	Bullet.Velocity = UnitDirection * (Ammo.MuzzleVelocityMps * EGEUnits::CmPerMeter);
	Bullet.Ammo = Ammo;
	Bullet.Instigator = Instigator;
	PendingBullets.Add(Bullet);
}

void UEGEProjectileSubsystem::RegisterFlybyListener(AActor* Listener)
{
	if (Listener != nullptr)
	{
		FlybyListeners.AddUnique(Listener);
	}
}

void UEGEProjectileSubsystem::UnregisterFlybyListener(AActor* Listener)
{
	FlybyListeners.Remove(Listener);
}

UPhysicalMaterial* UEGEProjectileSubsystem::GetSurfaceMaterial(const EPhysicalSurface Surface)
{
	const TEnumAsByte<EPhysicalSurface> Key(Surface);
	if (const TObjectPtr<UPhysicalMaterial>* Found = SurfaceMaterials.Find(Key))
	{
		return Found->Get();
	}

	UPhysicalMaterial* Material = NewObject<UPhysicalMaterial>(this);
	Material->SurfaceType = Key;
	SurfaceMaterials.Add(Key, Material);
	return Material;
}

void UEGEProjectileSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (PendingBullets.Num() > 0)
	{
		Bullets.Append(PendingBullets);
		PendingBullets.Reset();
	}

	if (Bullets.Num() == 0 || DeltaTime <= 0.0f)
	{
		return;
	}

	const UEGEBallisticsSettings& Settings = *GetDefault<UEGEBallisticsSettings>();
	const int32 StepCount = FMath::Max(1, FMath::CeilToInt(DeltaTime / Settings.MaxStepSeconds));
	const float StepTime = DeltaTime / static_cast<float>(StepCount);

	for (int32 Index = Bullets.Num() - 1; Index >= 0; --Index)
	{
		bool bAlive = true;
		for (int32 Step = 0; Step < StepCount && bAlive; ++Step)
		{
			bAlive = StepBullet(Bullets[Index], StepTime, Settings);
		}

		if (!bAlive)
		{
			Bullets.RemoveAtSwap(Index);
		}
	}

	FlybyListeners.RemoveAll([](const TWeakObjectPtr<AActor>& Listener) { return !Listener.IsValid(); });
}

bool UEGEProjectileSubsystem::StepBullet(FBullet& Bullet, const float DeltaTime, const UEGEBallisticsSettings& Settings)
{
	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	Bullet.Age += DeltaTime;
	if (Bullet.Age > Settings.MaxLifetime || Bullet.Distance > Settings.MaxDistance)
	{
		return false;
	}

	// --- Hava direnci ve yerçekimi ---
	const float SpeedCm = static_cast<float>(Bullet.Velocity.Size());
	const float SpeedMps = SpeedCm / EGEUnits::CmPerMeter;
	const float MassKg = Bullet.Ammo.MassGrams / GramsPerKilogram;
	const float DragDecelerationMps2 = 0.5f * Settings.AirDensity * Bullet.Ammo.DragCoefficient * GetCrossSectionArea(Bullet.Ammo) * SpeedMps * SpeedMps / MassKg;

	const FVector OldVelocity = Bullet.Velocity;
	const FVector Acceleration = -OldVelocity.GetSafeNormal() * (DragDecelerationMps2 * EGEUnits::CmPerMeter) + FVector(0.0, 0.0, -Settings.Gravity);
	Bullet.Velocity = OldVelocity + Acceleration * DeltaTime;

	// Yol, eski ve yeni hızın ortalamasıyla alınır.
	FVector SegmentStart = Bullet.Position;
	FVector SegmentEnd = SegmentStart + (OldVelocity + Bullet.Velocity) * (0.5 * DeltaTime);

	for (int32 Impact = 0; Impact < Settings.MaxImpactsPerStep; ++Impact)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEBullet), Settings.bTraceComplex);
		Params.bReturnPhysicalMaterial = true;
		if (Bullet.Distance < Settings.SelfIgnoreDistance && Bullet.Instigator.IsValid())
		{
			Params.AddIgnoredActor(Bullet.Instigator.Get());
		}

		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, SegmentStart, SegmentEnd, EGECollision::Projectile, Params))
		{
			CheckFlybys(Bullet, SegmentStart, SegmentEnd, Settings);
			Bullet.Distance += static_cast<float>(FVector::Dist(SegmentStart, SegmentEnd));
			Bullet.Position = SegmentEnd;

#if ENABLE_DRAW_DEBUG
			if (Settings.bDebugDraw)
			{
				DrawDebugLine(World, SegmentStart, SegmentEnd, FColor::Yellow, false, Settings.DebugDrawDuration);
			}
#endif
			break;
		}

		CheckFlybys(Bullet, SegmentStart, Hit.ImpactPoint, Settings);
		Bullet.Distance += static_cast<float>(FVector::Dist(SegmentStart, Hit.ImpactPoint));

#if ENABLE_DRAW_DEBUG
		if (Settings.bDebugDraw)
		{
			DrawDebugLine(World, SegmentStart, Hit.ImpactPoint, FColor::Yellow, false, Settings.DebugDrawDuration);
			DrawDebugPoint(World, Hit.ImpactPoint, DebugPointSize, FColor::Red, false, Settings.DebugDrawDuration);
		}
#endif

		// Adımın çarpmadan sonra kalan bölümü, merminin yeni hızıyla orantılı olarak sürdürülür.
		const float SpeedBefore = static_cast<float>(Bullet.Velocity.Size());
		const float RemainingLength = static_cast<float>(FVector::Dist(Hit.ImpactPoint, SegmentEnd));

		FVector ResumePoint = Hit.ImpactPoint;
		if (!ResolveImpact(Bullet, Hit, Settings, ResumePoint))
		{
			return false;
		}

		const float SpeedAfter = static_cast<float>(Bullet.Velocity.Size());
		const float SpeedRatio = SpeedBefore > UE_KINDA_SMALL_NUMBER ? SpeedAfter / SpeedBefore : 0.0f;

		SegmentStart = ResumePoint;
		SegmentEnd = ResumePoint + Bullet.Velocity.GetSafeNormal() * (RemainingLength * SpeedRatio);
		Bullet.Position = ResumePoint;
	}

	const float FinalSpeedMps = static_cast<float>(Bullet.Velocity.Size()) / EGEUnits::CmPerMeter;
	return FinalSpeedMps >= Settings.MinSpeed && Bullet.Ammo.GetEnergyJoules(FinalSpeedMps) >= Settings.MinEnergy;
}

bool UEGEProjectileSubsystem::FindExitPoint(UPrimitiveComponent* Component, const FVector& EntryPoint, const FVector& Direction, const float MaxDepth, const UEGEBallisticsSettings& Settings, FVector& OutExitPoint) const
{
	if (Component == nullptr || MaxDepth <= 0.0f)
	{
		return false;
	}

	// Arka yüz, engelin öbür tarafından giriş noktasına doğru taranarak bulunur.
	const FVector FarPoint = EntryPoint + Direction * MaxDepth;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEBulletExit), Settings.bTraceComplex);

	FHitResult BackHit;
	if (!Component->LineTraceComponent(BackHit, FarPoint, EntryPoint, Params))
	{
		// Arka yüz yok: tek yüzlü geometri ya da basit çarpışması olmayan mesh. Varsayılan kalınlık kullanılır.
		const float Thickness = FMath::Min(Settings.UnknownThickness, MaxDepth);
		OutExitPoint = EntryPoint + Direction * Thickness;
		return Settings.UnknownThickness <= MaxDepth;
	}

	// Tarama engelin içinde başladıysa engel MaxDepth'ten kalındır.
	if (BackHit.bStartPenetrating || BackHit.Time <= UE_KINDA_SMALL_NUMBER)
	{
		return false;
	}

	OutExitPoint = BackHit.ImpactPoint;
	return true;
}

bool UEGEProjectileSubsystem::ResolveImpact(FBullet& Bullet, const FHitResult& Hit, const UEGEBallisticsSettings& Settings, FVector& OutResumePoint)
{
	const FVector Direction = Bullet.Velocity.GetSafeNormal();
	const float SpeedCm = static_cast<float>(Bullet.Velocity.Size());
	const float SpeedMps = SpeedCm / EGEUnits::CmPerMeter;
	const float Energy = Bullet.Ammo.GetEnergyJoules(SpeedMps);

	AActor* HitActor = Hit.GetActor();
	UPrimitiveComponent* HitComponent = Hit.GetComponent();
	AActor* Instigator = Bullet.Instigator.Get();

	FEGEBulletImpact Impact;
	Impact.Hit = Hit;
	Impact.Direction = Direction;
	Impact.Surface = Hit.PhysMaterial.IsValid() ? Hit.PhysMaterial->SurfaceType.GetValue() : SurfaceType_Default;
	Impact.EnergyJoules = Energy;
	Impact.EnergyLostJoules = Energy;
	Impact.Instigator = Bullet.Instigator;

	// Fizik benzetimli nesnelere momentum aktarılır (kg·cm/sn).
	if (HitComponent != nullptr && HitComponent->IsSimulatingPhysics(Hit.BoneName))
	{
		const float MassKg = Bullet.Ammo.MassGrams / GramsPerKilogram;
		HitComponent->AddImpulseAtLocation(Direction * (MassKg * SpeedCm * Settings.ImpulseScale), Hit.ImpactPoint, Hit.BoneName);
	}

	UEGENoiseSubsystem::Report(this, EEGENoiseType::BulletImpact, Hit.ImpactPoint, Settings.ImpactNoiseLoudness, Settings.ImpactNoiseRange, Instigator);

	bool bContinues = false;
	float EnergyLost = Energy;
	FVector NewDirection = Direction;
	float Deviation = 0.0f;

	if (IEGEBulletTarget* Target = Cast<IEGEBulletTarget>(HitActor))
	{
		// --- Kendi hesabını yapan hedef: soğurulan enerjiyi o söyler ---
		FEGEBulletHit BulletHit;
		BulletHit.Hit = Hit;
		BulletHit.Direction = Direction;
		BulletHit.EnergyJoules = Energy;
		BulletHit.SpeedMps = SpeedMps;
		BulletHit.Ammo = Bullet.Ammo;
		BulletHit.Instigator = Bullet.Instigator;

		const float Absorbed = Target->ReceiveBulletHit(BulletHit);
		FVector ExitPoint = Hit.ImpactPoint;
		if (Absorbed < Energy && Bullet.Penetrations < Settings.MaxPenetrations
			&& FindExitPoint(HitComponent, Hit.ImpactPoint, Direction, Settings.MaxPenetrationDepth, Settings, ExitPoint))
		{
			bContinues = true;
			EnergyLost = FMath::Max(Absorbed, 0.0f);
			Deviation = Settings.GetSurface(Impact.Surface).DeviationDegrees;
			Impact.Result = EEGEImpactResult::Penetrated;
			Impact.ExitPoint = ExitPoint;
			OutResumePoint = ExitPoint + Direction * Settings.SurfaceOffset;
			++Bullet.Penetrations;
		}
	}
	else
	{
		const FEGESurfaceBallistics& Surface = Settings.GetSurface(Impact.Surface);

		// --- Sekme: yalnızca dar açıda, açı daraldıkça daha olası ---
		const float SineOfAngle = FMath::Abs(static_cast<float>(FVector::DotProduct(Direction, Hit.ImpactNormal)));
		const float ImpactAngle = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(SineOfAngle, 0.0f, 1.0f)));
		const bool bCanRicochet = Bullet.Ricochets < Settings.MaxRicochets && Surface.RicochetMaxAngle > 0.0f && ImpactAngle < Surface.RicochetMaxAngle;

		if (bCanRicochet && FMath::FRand() < Surface.RicochetChance * (1.0f - ImpactAngle / Surface.RicochetMaxAngle))
		{
			bContinues = true;
			EnergyLost = Energy * (1.0f - Surface.RicochetEnergyRetention);
			NewDirection = FMath::GetReflectionVector(Direction, Hit.ImpactNormal);
			Deviation = Surface.DeviationDegrees;
			Impact.Result = EEGEImpactResult::Ricocheted;
			OutResumePoint = Hit.ImpactPoint + Hit.ImpactNormal * Settings.SurfaceOffset;
			++Bullet.Ricochets;
		}
		else if (!Surface.bStopsAll && Bullet.Penetrations < Settings.MaxPenetrations)
		{
			// --- Delme: kalan enerjinin yettiği derinliğe kadar arka yüz aranır ---
			const float Available = Energy * Bullet.Ammo.PenetrationFactor - Surface.EntryEnergyLoss;
			if (Available > 0.0f)
			{
				const float ReachableDepth = Surface.EnergyLossPerCm > 0.0f ? Available / Surface.EnergyLossPerCm : Settings.MaxPenetrationDepth;
				const float MaxDepth = FMath::Min(ReachableDepth, Settings.MaxPenetrationDepth);

				FVector ExitPoint = Hit.ImpactPoint;
				if (FindExitPoint(HitComponent, Hit.ImpactPoint, Direction, MaxDepth, Settings, ExitPoint))
				{
					const float Thickness = static_cast<float>(FVector::Dist(Hit.ImpactPoint, ExitPoint));
					bContinues = true;
					EnergyLost = (Surface.EntryEnergyLoss + Thickness * Surface.EnergyLossPerCm) / Bullet.Ammo.PenetrationFactor;
					Deviation = Surface.DeviationDegrees;
					Impact.Result = EEGEImpactResult::Penetrated;
					Impact.ExitPoint = ExitPoint;
					OutResumePoint = ExitPoint + Direction * Settings.SurfaceOffset;
					++Bullet.Penetrations;
				}
			}
		}
	}

	const float RemainingEnergy = Energy - EnergyLost;
	if (bContinues && RemainingEnergy < Settings.MinEnergy)
	{
		bContinues = false;
		Impact.Result = EEGEImpactResult::Stopped;
	}

	Impact.EnergyLostJoules = bContinues ? EnergyLost : Energy;
	OnBulletImpact.Broadcast(Impact);

	if (!bContinues)
	{
		return false;
	}

	if (Deviation > 0.0f)
	{
		NewDirection = FMath::VRandCone(NewDirection, FMath::DegreesToRadians(Deviation));
	}
	Bullet.Velocity = NewDirection * GetSpeedForEnergy(Bullet.Ammo, RemainingEnergy);
	return true;
}

void UEGEProjectileSubsystem::CheckFlybys(FBullet& Bullet, const FVector& SegmentStart, const FVector& SegmentEnd, const UEGEBallisticsSettings& Settings)
{
	if (FlybyListeners.Num() == 0 || Settings.FlybyRadius <= 0.0f || !OnBulletFlyby.IsBound())
	{
		return;
	}

	const float SpeedMps = static_cast<float>(Bullet.Velocity.Size()) / EGEUnits::CmPerMeter;
	for (const TWeakObjectPtr<AActor>& ListenerPtr : FlybyListeners)
	{
		AActor* Listener = ListenerPtr.Get();
		if (Listener == nullptr || Listener == Bullet.Instigator.Get() || Bullet.NotifiedListeners.Contains(ListenerPtr))
		{
			continue;
		}

		const FVector ListenerLocation = Listener->GetActorLocation();
		const FVector ClosestPoint = FMath::ClosestPointOnSegment(ListenerLocation, SegmentStart, SegmentEnd);
		const float Distance = static_cast<float>(FVector::Dist(ListenerLocation, ClosestPoint));
		if (Distance > Settings.FlybyRadius)
		{
			continue;
		}

		Bullet.NotifiedListeners.Add(ListenerPtr);

		FEGEBulletFlyby Flyby;
		Flyby.Listener = ListenerPtr;
		Flyby.ClosestPoint = ClosestPoint;
		Flyby.Distance = Distance;
		Flyby.SpeedMps = SpeedMps;
		Flyby.bSupersonic = SpeedMps > Settings.SpeedOfSound;
		Flyby.Instigator = Bullet.Instigator;
		OnBulletFlyby.Broadcast(Flyby);
	}
}
