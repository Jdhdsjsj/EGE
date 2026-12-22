// EGE Bodycam - prosedürel kamera hareketi.

#include "Camera/EGECameraMotionComponent.h"

#include "Engine/HitResult.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	// Üç eksenin titreşimi birbirinden bağımsız görünsün diye gürültü örnekleme noktaları kaydırılır.
	constexpr float NoiseOffsetPitch = 0.0f;
	constexpr float NoiseOffsetYaw = 37.3f;
	constexpr float NoiseOffsetRoll = 91.7f;

	// Bir adım döngüsünde iki ayak basışı vardır: fazın 0 ve 0.5 noktaları.
	constexpr float SecondFootfallPhase = 0.5f;

	constexpr float SecondsPerMinute = 60.0f;
}

UEGECameraMotionComponent::UEGECameraMotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	// Açısal yay hafif gevşek (darbe sonrası bir-iki kez sallanır), konumsal yay daha sıkı.
	RotationSpringSettings.Frequency = 5.0f;
	RotationSpringSettings.DampingRatio = 0.45f;
	LocationSpringSettings.Frequency = 6.0f;
	LocationSpringSettings.DampingRatio = 0.65f;
}

void UEGECameraMotionComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (OwnerCharacter != nullptr)
	{
		OwnerCharacter->LandedDelegate.AddDynamic(this, &UEGECameraMotionComponent::HandleLanded);
	}
}

void UEGECameraMotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (OwnerCharacter != nullptr)
	{
		OwnerCharacter->LandedDelegate.RemoveDynamic(this, &UEGECameraMotionComponent::HandleLanded);
	}

	Super::EndPlay(EndPlayReason);
}

void UEGECameraMotionComponent::AddRotationImpulse(const FRotator DegreesPerSecond)
{
	RotationSpring.AddImpulse(FVector(DegreesPerSecond.Pitch, DegreesPerSecond.Yaw, DegreesPerSecond.Roll));
}

void UEGECameraMotionComponent::AddTrauma(const float Amount)
{
	Trauma = FMath::Clamp(Trauma + Amount, 0.0f, 1.0f);
}

void UEGECameraMotionComponent::AddShock(const float Strength, const FVector WorldOrigin)
{
	const AActor* Owner = GetOwner();
	if (Owner == nullptr || Strength <= 0.0f)
	{
		return;
	}

	// Şokun geldiği yön, sahibin yerel uzayında: X ileri, Y sağ, Z yukarı.
	const FVector ToOwner = (Owner->GetActorLocation() - WorldOrigin).GetSafeNormal();
	const FVector LocalPush = Owner->GetActorTransform().InverseTransformVectorNoScale(ToOwner);

	// Önden gelen şok kamerayı yukarı-geri, yandan gelen şok yana yatırır.
	const FVector RotationKick(
		-LocalPush.X * ShockRotationImpulse,
		LocalPush.Y * ShockRotationImpulse,
		LocalPush.Y * ShockRotationImpulse);

	RotationSpring.AddImpulse(RotationKick * Strength);
	LocationSpring.AddImpulse(LocalPush * ShockLocationImpulse * Strength);
	AddTrauma(ShockTrauma * Strength);
}

void UEGECameraMotionComponent::SetExertion(const float Normalized)
{
	Exertion = FMath::Clamp(Normalized, 0.0f, 1.0f);
}

void UEGECameraMotionComponent::HandleLanded(const FHitResult& Hit)
{
	if (OwnerCharacter == nullptr)
	{
		return;
	}

	const float FallSpeed = FMath::Abs(OwnerCharacter->GetVelocity().Z);
	RotationSpring.AddImpulse(FVector(-FallSpeed * LandingImpulsePerSpeed, 0.0, 0.0));
	AddTrauma(FallSpeed * LandingTraumaPerSpeed);
}

void UEGECameraMotionComponent::UpdateSteps(const float DeltaTime, FVector& OutRotationTarget, FVector& OutLocationTarget)
{
	if (OwnerCharacter == nullptr)
	{
		return;
	}

	const UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();
	const bool bGrounded = Movement == nullptr || Movement->IsMovingOnGround();
	const float Speed = OwnerCharacter->GetVelocity().Size2D();
	if (!bGrounded || Speed < MinStepSpeed)
	{
		return;
	}

	const float SpeedScale = FMath::Min(Speed / ReferenceSpeed, MaxSpeedScale);
	const float PreviousPhase = StepPhase;
	StepPhase = FMath::Frac(StepPhase + Speed * DeltaTime / StrideLength);

	const float Angle = StepPhase * 2.0f * UE_PI;
	const float Side = FMath::Sin(Angle);

	// Gövde her adımda bir yana yatar ve döner; dikey hareket adım başına bir kez (döngüde iki kez) olur.
	OutRotationTarget.Y += Side * SwayYawDegrees * SpeedScale;
	OutRotationTarget.Z += Side * SwayRollDegrees * SpeedScale;
	OutLocationTarget.Y += Side * BobLateralCm * SpeedScale;
	OutLocationTarget.Z += FMath::Cos(2.0f * Angle) * BobVerticalCm * SpeedScale;

	const bool bSecondFootfall = PreviousPhase < SecondFootfallPhase && StepPhase >= SecondFootfallPhase;
	const bool bFirstFootfall = StepPhase < PreviousPhase;
	if (bFirstFootfall || bSecondFootfall)
	{
		RotationSpring.AddImpulse(FVector(-FootfallPitchImpulse * SpeedScale, 0.0, 0.0));
		AddTrauma(FootfallTrauma * SpeedScale * SpeedScale);
	}
}

void UEGECameraMotionComponent::UpdateBreathing(const float DeltaTime, FVector& OutRotationTarget, FVector& OutLocationTarget)
{
	const float BreathsPerMinute = FMath::Lerp(RestBreathsPerMinute, ExertedBreathsPerMinute, Exertion);
	BreathPhase = FMath::Frac(BreathPhase + BreathsPerMinute / SecondsPerMinute * DeltaTime);

	const float Breath = FMath::Sin(BreathPhase * 2.0f * UE_PI);
	OutRotationTarget.X += Breath * FMath::Lerp(RestBreathPitchDegrees, ExertedBreathPitchDegrees, Exertion);
	OutLocationTarget.Z += Breath * BreathVerticalCm * (1.0f + Exertion);
}

void UEGECameraMotionComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FVector RotationTarget = FVector::ZeroVector;
	FVector LocationTarget = FVector::ZeroVector;
	UpdateSteps(DeltaTime, RotationTarget, LocationTarget);
	UpdateBreathing(DeltaTime, RotationTarget, LocationTarget);

	RotationSpring.Step(RotationSpringSettings, RotationTarget, DeltaTime);
	LocationSpring.Step(LocationSpringSettings, LocationTarget, DeltaTime);

	// Titreşim: sönen bir şiddet değeri x eksen başına bağımsız Perlin gürültüsü.
	Trauma = FMath::Max(0.0f, Trauma - TraumaDecayPerSecond * DeltaTime);
	NoiseTime += DeltaTime * JitterFrequency;
	const float Shake = FMath::Pow(Trauma, TraumaExponent);
	const FVector Jitter(
		FMath::PerlinNoise1D(NoiseTime + NoiseOffsetPitch) * JitterMaxDegrees.Pitch * Shake,
		FMath::PerlinNoise1D(NoiseTime + NoiseOffsetYaw) * JitterMaxDegrees.Yaw * Shake,
		FMath::PerlinNoise1D(NoiseTime + NoiseOffsetRoll) * JitterMaxDegrees.Roll * Shake);

	const FVector Rotation = RotationSpring.Value + Jitter;
	const double MaxDegrees = MaxRotationOffsetDegrees;
	RotationOffset = FRotator(
		FMath::Clamp(Rotation.X, -MaxDegrees, MaxDegrees),
		FMath::Clamp(Rotation.Y, -MaxDegrees, MaxDegrees),
		FMath::Clamp(Rotation.Z, -MaxDegrees, MaxDegrees));
	LocationOffset = LocationSpring.Value.GetClampedToMaxSize(MaxLocationOffsetCm);
}
