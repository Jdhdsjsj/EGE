// EGE Bodycam - yapay zekâ için konum sorguları.

#include "AI/EGETacticalQuery.h"

#include "Core/EGEUnits.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "NavigationSystem.h"

namespace
{

	FVector AtChest(const FVector& GroundLocation, const float ChestHeight)
	{
		return GroundLocation + FVector(0.0, 0.0, ChestHeight);
	}

	/** Noktayı yürünebilir zemine oturtur. */
	bool ProjectToNav(const UWorld* World, const FVector& Point, const FVector& Extent, FVector& OutLocation)
	{
		// ProjectPointToNavigation const bir üye değil; sorgu dünyayı değiştirmediği için const burada kaldırılır.
		UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(const_cast<UWorld*>(World));
		FNavLocation Projected;
		if (Navigation == nullptr || !Navigation->ProjectPointToNavigation(Point, Projected, Extent))
		{
			return false;
		}
		OutLocation = Projected.Location;
		return true;
	}
}

bool EGETacticalQuery::HasLineOfSight(const UWorld* World, const FVector& From, const FVector& To, const AActor* IgnoreA, const AActor* IgnoreB)
{
	if (World == nullptr)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGELineOfSight), false, IgnoreA);
	if (IgnoreB != nullptr)
	{
		Params.AddIgnoredActor(IgnoreB);
	}

	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
}

bool EGETacticalQuery::FindPeekPoint(const UWorld* World, const AActor* Querier, const AActor* Threat, const FVector& CoverLocation, const FVector& ThreatLocation, const FEGETacticalQuerySettings& Settings, FVector& OutLocation)
{
	const FVector ToThreat = (ThreatLocation - CoverLocation).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, ToThreat);
	const FVector ThreatChest = AtChest(ThreatLocation, Settings.ChestHeight);

	for (const double Sign : { 1.0, -1.0 })
	{
		FVector Candidate;
		if (!ProjectToNav(World, CoverLocation + Side * (Sign * Settings.PeekOffset), Settings.NavProjectionExtent, Candidate))
		{
			continue;
		}
		if (HasLineOfSight(World, AtChest(Candidate, Settings.ChestHeight), ThreatChest, Querier, Threat))
		{
			OutLocation = Candidate;
			return true;
		}
	}
	return false;
}

bool EGETacticalQuery::FindCover(const UWorld* World, const AActor* Querier, const AActor* Threat, const FVector& ThreatLocation, const FEGETacticalQuerySettings& Settings, FVector& OutLocation)
{
	if (World == nullptr || Querier == nullptr)
	{
		return false;
	}

	const FVector Origin = Querier->GetActorLocation();
	const FVector ThreatChest = AtChest(ThreatLocation, Settings.ChestHeight);
	const int32 RingCount = FMath::Max(Settings.RingCount, 1);
	const int32 PointsPerRing = FMath::Max(Settings.PointsPerRing, 1);

	bool bFound = false;
	float BestScore = 0.0f;

	for (int32 Ring = 0; Ring < RingCount; ++Ring)
	{
		const float RingAlpha = RingCount > 1 ? static_cast<float>(Ring) / static_cast<float>(RingCount - 1) : 0.0f;
		const float Radius = FMath::Lerp(Settings.MinRadius, Settings.MaxRadius, RingAlpha);

		for (int32 Point = 0; Point < PointsPerRing; ++Point)
		{
			const float Angle = 2.0f * UE_PI * static_cast<float>(Point) / static_cast<float>(PointsPerRing);
			const FVector Raw = Origin + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * Radius;

			FVector Candidate;
			if (!ProjectToNav(World, Raw, Settings.NavProjectionExtent, Candidate))
			{
				continue;
			}
			if (FVector::Dist2D(Candidate, ThreatLocation) < Settings.MinThreatDistance)
			{
				continue;
			}

			// Siper: aday noktada göğüs hizasından tehdit görünmemeli.
			if (HasLineOfSight(World, AtChest(Candidate, Settings.ChestHeight), ThreatChest, Querier, Threat))
			{
				continue;
			}

			float Score = -static_cast<float>(FVector::Dist2D(Origin, Candidate)) / EGEUnits::CmPerMeter * Settings.DistancePenaltyPerMeter;

			FVector PeekPoint;
			if (FindPeekPoint(World, Querier, Threat, Candidate, ThreatLocation, Settings, PeekPoint))
			{
				Score += Settings.PeekBonus;
			}

			if (!bFound || Score > BestScore)
			{
				bFound = true;
				BestScore = Score;
				OutLocation = Candidate;
			}
		}
	}

	return bFound;
}

bool EGETacticalQuery::FindFlankPoint(const UWorld* World, const FVector& Origin, const FVector& ThreatLocation, const bool bPreferRight, const FEGETacticalQuerySettings& Settings, FVector& OutLocation)
{
	const FVector FromThreat = (Origin - ThreatLocation).GetSafeNormal2D();
	if (FromThreat.IsNearlyZero())
	{
		return false;
	}

	// Hedeften bana uzanan doğrultu, hedefin çevresinde sağa ya da sola döndürülür.
	for (const double Sign : { bPreferRight ? 1.0 : -1.0, bPreferRight ? -1.0 : 1.0 })
	{
		const FVector Direction = FromThreat.RotateAngleAxis(Sign * Settings.FlankAngle, FVector::UpVector);
		if (ProjectToNav(World, ThreatLocation + Direction * Settings.FlankRadius, Settings.NavProjectionExtent, OutLocation))
		{
			return true;
		}
	}
	return false;
}
