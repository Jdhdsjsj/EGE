// EGE Bodycam - ağırlıklı karakter hareketi.

#include "Movement/EGECharacterMovementComponent.h"

#include "Core/EGENoiseSubsystem.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace
{
	// Ayağa kalkma denetiminde kapsül bu kadar küçültülür; zemine ve yaslanılan duvara değmek "engel" sayılmasın.
	constexpr float StanceTestTolerance = 2.0f;

	// Kapsül yüksekliği hedefe bu kadar yaklaşınca geçiş bitmiş sayılır.
	constexpr float HalfHeightTolerance = 0.1f;

	// Bu hızın altında adım sayılmaz ve sprint dayanıklılık harcamaz (cm/sn).
	constexpr float MinMovingSpeed = 10.0f;
}

UEGECharacterMovementComponent::UEGECharacterMovementComponent()
{
	SlowGait.MaxSpeed = 90.0f;
	SlowGait.Acceleration = 300.0f;
	SlowGait.BrakingDeceleration = 500.0f;
	SlowGait.FootstepLoudness = 0.12f;
	SlowGait.FootstepRange = 250.0f;

	TacticalGait.MaxSpeed = 220.0f;
	TacticalGait.Acceleration = 520.0f;
	TacticalGait.BrakingDeceleration = 700.0f;
	TacticalGait.FootstepLoudness = 0.45f;
	TacticalGait.FootstepRange = 900.0f;

	SprintGait.MaxSpeed = 480.0f;
	SprintGait.Acceleration = 700.0f;
	SprintGait.BrakingDeceleration = 600.0f;
	SprintGait.FootstepLoudness = 1.0f;
	SprintGait.FootstepRange = 1800.0f;

	// Atalet: zemin tutuşu düşük, fren sürtünmesi ayrı ve zayıf; gövde yön değiştirirken kayar, dururken süzülür.
	GroundFriction = 6.0f;
	bUseSeparateBrakingFriction = true;
	BrakingFriction = 2.0f;
	BrakingFrictionFactor = 1.0f;
	AirControl = 0.05f;
}

void UEGECharacterMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	CameraHeight = GetCameraHeightForStance(Stance);
}

const FEGEGaitSettings& UEGECharacterMovementComponent::GetActiveGaitSettings() const
{
	switch (GetGait())
	{
	case EEGEGait::Slow:
		return SlowGait;
	case EEGEGait::Sprint:
		return SprintGait;
	default:
		return TacticalGait;
	}
}

float UEGECharacterMovementComponent::GetStanceSpeedScale() const
{
	switch (Stance)
	{
	case EEGEStance::Crouched:
		return CrouchedSpeedScale;
	case EEGEStance::Prone:
		return ProneSpeedScale;
	default:
		return 1.0f;
	}
}

float UEGECharacterMovementComponent::GetHalfHeightForStance(const EEGEStance InStance) const
{
	float HalfHeight = StandingHalfHeight;
	if (InStance == EEGEStance::Crouched)
	{
		HalfHeight = CrouchedCapsuleHalfHeight;
	}
	else if (InStance == EEGEStance::Prone)
	{
		HalfHeight = ProneHalfHeight;
	}

	// Kapsülün yarı yüksekliği yarıçapından küçük olamaz.
	const float Radius = CharacterOwner != nullptr ? CharacterOwner->GetCapsuleComponent()->GetUnscaledCapsuleRadius() : 0.0f;
	return FMath::Max(HalfHeight, Radius);
}

float UEGECharacterMovementComponent::GetCameraHeightForStance(const EEGEStance InStance) const
{
	switch (InStance)
	{
	case EEGEStance::Crouched:
		return CrouchedCameraHeight;
	case EEGEStance::Prone:
		return ProneCameraHeight;
	default:
		return StandingCameraHeight;
	}
}

bool UEGECharacterMovementComponent::CanSprint() const
{
	if (Stance != EEGEStance::Standing || bExhausted || bSprintBlocked || Stamina <= 0.0f || !IsMovingOnGround() || CharacterOwner == nullptr)
	{
		return false;
	}

	// Yalnızca ileri doğru koşulur: yana ya da geriye sprint yok.
	FVector Direction = Velocity.GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = GetCurrentAcceleration().GetSafeNormal2D();
	}
	if (Direction.IsNearlyZero())
	{
		return false;
	}

	const float MinDot = FMath::Cos(FMath::DegreesToRadians(SprintMaxAngleFromForward));
	return FVector::DotProduct(Direction, CharacterOwner->GetActorForwardVector()) >= MinDot;
}

EEGEGait UEGECharacterMovementComponent::GetGait() const
{
	if (bWantsSprint && CanSprint())
	{
		return EEGEGait::Sprint;
	}
	return bWantsSlowWalk ? EEGEGait::Slow : EEGEGait::Tactical;
}

float UEGECharacterMovementComponent::GetMaxSpeed() const
{
	if (IsMovingOnGround())
	{
		return GetActiveGaitSettings().MaxSpeed * GetStanceSpeedScale() * InjurySpeedScale;
	}
	return Super::GetMaxSpeed();
}

float UEGECharacterMovementComponent::GetMaxAcceleration() const
{
	if (IsMovingOnGround())
	{
		return GetActiveGaitSettings().Acceleration;
	}
	return Super::GetMaxAcceleration();
}

float UEGECharacterMovementComponent::GetMaxBrakingDeceleration() const
{
	if (IsMovingOnGround())
	{
		return GetActiveGaitSettings().BrakingDeceleration;
	}
	return Super::GetMaxBrakingDeceleration();
}

void UEGECharacterMovementComponent::SetWantsSprint(const bool bWants)
{
	bWantsSprint = bWants;

	// Koşmak için önce ayağa kalkılır.
	if (bWants && Stance != EEGEStance::Standing)
	{
		RequestStance(EEGEStance::Standing);
	}
}

void UEGECharacterMovementComponent::SetWantsSlowWalk(const bool bWants)
{
	bWantsSlowWalk = bWants;
}

void UEGECharacterMovementComponent::ToggleCrouch()
{
	RequestStance(Stance == EEGEStance::Standing ? EEGEStance::Crouched : (Stance == EEGEStance::Crouched ? EEGEStance::Standing : EEGEStance::Crouched));
}

void UEGECharacterMovementComponent::ToggleProne()
{
	RequestStance(Stance == EEGEStance::Prone ? EEGEStance::Standing : EEGEStance::Prone);
}

void UEGECharacterMovementComponent::RequestStance(const EEGEStance NewStance)
{
	if (NewStance == Stance || CharacterOwner == nullptr)
	{
		return;
	}

	// Yükselmek için yer yoksa (alçak tavan, masa altı) istek reddedilir.
	if (!HasRoomForHalfHeight(GetHalfHeightForStance(NewStance)))
	{
		return;
	}

	Stance = NewStance;
}

void UEGECharacterMovementComponent::SetInjurySpeedScale(const float Scale)
{
	InjurySpeedScale = FMath::Clamp(Scale, 0.0f, 1.0f);
}

void UEGECharacterMovementComponent::SetSprintBlocked(const bool bBlocked)
{
	bSprintBlocked = bBlocked;
}

void UEGECharacterMovementComponent::ConsumeStamina(const float Amount)
{
	Stamina = FMath::Clamp(Stamina - Amount, 0.0f, 1.0f);
	TimeSinceSprint = 0.0f;
	if (Stamina <= 0.0f)
	{
		bExhausted = true;
	}
}

bool UEGECharacterMovementComponent::HasRoomForHalfHeight(const float NewHalfHeight) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || CharacterOwner == nullptr || UpdatedComponent == nullptr)
	{
		return false;
	}

	const UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	const float Radius = Capsule->GetUnscaledCapsuleRadius();
	const float CurrentHalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
	if (NewHalfHeight <= CurrentHalfHeight)
	{
		return true;
	}

	// Ayaklar yerinde kalır; kapsülün merkezi yükselir.
	const FVector Center = UpdatedComponent->GetComponentLocation() + FVector(0.0, 0.0, NewHalfHeight - CurrentHalfHeight);
	const float TestRadius = FMath::Max(Radius - StanceTestTolerance, 1.0f);
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(TestRadius, FMath::Max(NewHalfHeight - StanceTestTolerance, TestRadius));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEStanceRoom), false, CharacterOwner);
	return !World->OverlapBlockingTestByChannel(Center, FQuat::Identity, UpdatedComponent->GetCollisionObjectType(), Shape, Params);
}

void UEGECharacterMovementComponent::UpdateStance(const float DeltaTime)
{
	if (CharacterOwner == nullptr || UpdatedComponent == nullptr)
	{
		return;
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	const float Current = Capsule->GetUnscaledCapsuleHalfHeight();
	const float Target = GetHalfHeightForStance(Stance);

	if (!FMath::IsNearlyEqual(Current, Target, HalfHeightTolerance))
	{
		const float Next = FMath::FInterpConstantTo(Current, Target, DeltaTime, StanceChangeSpeed);

		// Büyürken her adımda yeniden denetlenir: geçiş sırasında üstüne bir şey gelmiş olabilir.
		if (Next < Current || HasRoomForHalfHeight(Next))
		{
			Capsule->SetCapsuleHalfHeight(Next);
			UpdatedComponent->MoveComponent(FVector(0.0, 0.0, Next - Current), UpdatedComponent->GetComponentQuat(), false, nullptr, MOVECOMP_NoFlags, ETeleportType::TeleportPhysics);
			bForceNextFloorCheck = true;
		}
	}

	CameraHeight = FMath::FInterpTo(CameraHeight, GetCameraHeightForStance(Stance), DeltaTime, CameraHeightInterpSpeed);
}

void UEGECharacterMovementComponent::UpdateStamina(const float DeltaTime)
{
	const bool bSprinting = GetGait() == EEGEGait::Sprint && Velocity.SizeSquared2D() > FMath::Square(MinMovingSpeed);
	if (bSprinting)
	{
		Stamina = FMath::Max(0.0f, Stamina - SprintDrainPerSecond * DeltaTime);
		TimeSinceSprint = 0.0f;
		if (Stamina <= 0.0f)
		{
			bExhausted = true;
		}
		return;
	}

	TimeSinceSprint += DeltaTime;
	if (TimeSinceSprint >= RegenDelay)
	{
		Stamina = FMath::Min(1.0f, Stamina + RegenPerSecond * DeltaTime);
	}
	if (bExhausted && Stamina >= ExhaustionRecoverThreshold)
	{
		bExhausted = false;
	}
}

void UEGECharacterMovementComponent::UpdateFootsteps(const float DeltaTime)
{
	if (CharacterOwner == nullptr || !IsMovingOnGround())
	{
		return;
	}

	const float Speed = Velocity.Size2D();
	if (Speed < MinMovingSpeed)
	{
		return;
	}

	DistanceSinceStep += Speed * DeltaTime;
	if (DistanceSinceStep < StepDistance)
	{
		return;
	}
	DistanceSinceStep = FMath::Fmod(DistanceSinceStep, StepDistance);

	const FEGEGaitSettings& Gait = GetActiveGaitSettings();
	const float Loudness = Gait.FootstepLoudness * (Stance == EEGEStance::Standing ? 1.0f : LowStanceNoiseScale);
	const float HalfHeight = CharacterOwner->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	const FVector FootLocation = CharacterOwner->GetActorLocation() - FVector(0.0, 0.0, HalfHeight);

	OnFootstep.Broadcast(Loudness, FootLocation);
	UEGENoiseSubsystem::Report(this, EEGENoiseType::Footstep, FootLocation, Loudness, Gait.FootstepRange, CharacterOwner);
}

void UEGECharacterMovementComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateStance(DeltaTime);
	UpdateStamina(DeltaTime);
	UpdateFootsteps(DeltaTime);
}
