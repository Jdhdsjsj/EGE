// EGE Bodycam - kademeli eğilme.

#include "Movement/EGELeanComponent.h"

#include "Camera/EGEBodycamComponent.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UEGELeanComponent::UEGELeanComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UEGELeanComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* Owner = GetOwner();
	Bodycam = Owner != nullptr ? Owner->FindComponentByClass<UEGEBodycamComponent>() : nullptr;
	Camera = Owner != nullptr ? Owner->FindComponentByClass<UCameraComponent>() : nullptr;
}

void UEGELeanComponent::SetLeanInput(const float Direction)
{
	LeanInput = FMath::Clamp(Direction, -1.0f, 1.0f);
}

float UEGELeanComponent::GetClearLateralDistance(const float DesiredLateral) const
{
	const UWorld* World = GetWorld();
	const AActor* Owner = GetOwner();
	if (World == nullptr || Owner == nullptr || Camera == nullptr || FMath::IsNearlyZero(DesiredLateral))
	{
		return DesiredLateral;
	}

	// Eğilme gövdenin sağ/sol eksenindedir; kameranın eğilmemiş konumundan yana doğru küre süpürülür.
	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Owner->GetActorRightVector() * DesiredLateral;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGELeanProbe), false, Owner);
	FHitResult Hit;
	if (!World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(WallProbeRadius), Params))
	{
		return DesiredLateral;
	}

	return DesiredLateral * Hit.Time;
}

void UEGELeanComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float Rate = FMath::IsNearlyZero(LeanInput) ? ReturnRate : LeanRate;
	LeanAlpha = FMath::FInterpConstantTo(LeanAlpha, LeanInput, DeltaTime, Rate);

	if (Bodycam == nullptr)
	{
		return;
	}

	// Duvar varsa eğilme oranı, gidilebilen mesafeye göre küçültülür; yatma ve alçalma da onunla birlikte azalır.
	const float DesiredLateral = LeanAlpha * MaxLateralCm;
	const float ClearLateral = GetClearLateralDistance(DesiredLateral);
	const float EffectiveAlpha = MaxLateralCm > 0.0f ? ClearLateral / MaxLateralCm : 0.0f;

	const FVector Location(0.0, ClearLateral, -FMath::Abs(EffectiveAlpha) * MaxDropCm);
	const FRotator Rotation(0.0, 0.0, EffectiveAlpha * MaxRollDegrees);
	Bodycam->SetPoseOffset(Location, Rotation);
}
