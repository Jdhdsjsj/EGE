// EGE Bodycam - fiziksel kapı.

#include "Interaction/EGEDoor.h"

#include "Ballistics/EGEProjectileSubsystem.h"
#include "Camera/EGECameraMotionComponent.h"
#include "Core/EGECollision.h"
#include "Core/EGEEngineAssets.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Kapı bu açısal hızın altına düşünce durmuş sayılır (derece/saniye).
	constexpr float RestSpeed = 1.0f;

	// Tekerlek hedefine bu kadar yaklaşınca varılmış sayılır (derece).
	constexpr float WheelTargetTolerance = 0.05f;

	// Çakışma denetiminde kanat bu kadar küçültülür; kasaya ve zemine değmek engel sayılmasın (cm).
	constexpr float BlockTestShrink = 1.5f;
}

AEGEDoor::AEGEDoor()
{
	PrimaryActorTick.bCanEverTick = true;

	HingeRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HingeRoot"));
	SetRootComponent(HingeRoot);

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(HingeRoot);

	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(Hinge);
	Panel->SetMobility(EComponentMobility::Movable);
	Panel->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Panel->SetCollisionResponseToChannel(EGECollision::Interaction, ECR_Block);
	Panel->SetCollisionResponseToChannel(EGECollision::Projectile, ECR_Block);
	Panel->SetCollisionResponseToChannel(EGECollision::WeaponClearance, ECR_Block);

	// Kanat NavMesh'i oymaz: yapay zekâ kapı aralığını geçit sayar ve kapıyı kendisi iter.
	Panel->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(EGEEngineAssets::CubeMesh);
	if (CubeMesh.Succeeded())
	{
		Panel->SetStaticMesh(CubeMesh.Object);
	}

	ApplyPanelSize();
}

void AEGEDoor::BeginPlay()
{
	Super::BeginPlay();

	// Kanat bir asset'e bağlı olmadığı için fiziksel materyali çalışma anında atanır.
	const UWorld* World = GetWorld();
	if (UEGEProjectileSubsystem* Projectiles = World != nullptr ? World->GetSubsystem<UEGEProjectileSubsystem>() : nullptr)
	{
		Panel->SetPhysMaterialOverride(Projectiles->GetSurfaceMaterial(PanelSurface.GetValue()));
	}
}

void AEGEDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyPanelSize();
	ApplyAngle();
}

void AEGEDoor::ApplyPanelSize()
{
	// Kanat menteşeden +Y yönüne uzanır, tabanı zemindedir.
	Panel->SetRelativeLocation(FVector(0.0, DoorWidth * 0.5f, DoorHeight * 0.5f));
	Panel->SetRelativeScale3D(FVector(DoorThickness, DoorWidth, DoorHeight) / EGEEngineAssets::BasicShapeSize);
}

void AEGEDoor::ApplyAngle()
{
	Hinge->SetRelativeRotation(FRotator(0.0, Angle, 0.0));
}

bool AEGEDoor::IsClosed() const
{
	return FMath::Abs(Angle) <= LatchAngle;
}

FVector AEGEDoor::GetPanelCenter() const
{
	return Panel->GetComponentLocation();
}

float AEGEDoor::GetPushSign(const AActor* InstigatorActor) const
{
	if (InstigatorActor == nullptr)
	{
		return 1.0f;
	}

	// Kanadın yüzleri menteşenin ±X yönüne bakar. +X tarafındaki biri kanadı -X'e iter;
	// kanat menteşeden +Y'ye uzandığı için bu, menteşe etrafında pozitif yaw demektir.
	// Menteşenin o anki yönü kullanılır: kapı açıkken de "itenden uzağa" doğru sonucu verir.
	const FVector ToInstigator = InstigatorActor->GetActorLocation() - GetPanelCenter();
	return FVector::DotProduct(ToInstigator, Hinge->GetForwardVector()) >= 0.0 ? 1.0f : -1.0f;
}

bool AEGEDoor::IsBlockedAtAngle(const float TestAngle) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	const FQuat Rotation = HingeRoot->GetComponentQuat() * FQuat(FRotator(0.0, TestAngle, 0.0));
	const FVector Center = HingeRoot->GetComponentLocation() + Rotation.RotateVector(FVector(0.0, DoorWidth * 0.5f, DoorHeight * 0.5f));
	const FVector HalfExtent(
		FMath::Max(DoorThickness * 0.5f - BlockTestShrink, 0.5f),
		FMath::Max(DoorWidth * 0.5f - BlockTestShrink, 0.5f),
		FMath::Max(DoorHeight * 0.5f - BlockTestShrink, 0.5f));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEDoorBlock), false, this);
	return World->OverlapAnyTestByObjectType(Center, Rotation, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(HalfExtent), Params);
}

void AEGEDoor::ReportNoise(const EEGENoiseType Type, const float Loudness, AActor* InstigatorActor) const
{
	UEGENoiseSubsystem::Report(this, Type, GetPanelCenter(), Loudness, Loudness * NoiseRangePerLoudness, InstigatorActor);
}

void AEGEDoor::ShockNearbyCameras() const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || BreachShockRadius <= 0.0f)
	{
		return;
	}

	const FVector Origin = GetPanelCenter();
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		const APawn* Pawn = Controller != nullptr ? Controller->GetPawn() : nullptr;
		UEGECameraMotionComponent* Motion = Pawn != nullptr ? Pawn->FindComponentByClass<UEGECameraMotionComponent>() : nullptr;
		if (Motion == nullptr)
		{
			continue;
		}

		const float Distance = static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Origin));
		if (Distance < BreachShockRadius)
		{
			Motion->AddShock(BreachShockStrength * (1.0f - Distance / BreachShockRadius), Origin);
		}
	}
}

void AEGEDoor::Interact(AActor* InstigatorActor)
{
	PushOpen(InstigatorActor);
}

void AEGEDoor::PushOpen(AActor* InstigatorActor)
{
	LastInstigator = InstigatorActor;
	if (bLocked && IsClosed())
	{
		ReportNoise(EEGENoiseType::DoorRattle, RattleLoudness, InstigatorActor);
		return;
	}

	// Kanat itenden uzağa doğru hız kazanır.
	bHasWheelTarget = false;
	AngularVelocity = GetPushSign(InstigatorActor) * PushSpeed;
}

void AEGEDoor::AdjustInteraction(AActor* InstigatorActor, const float Steps)
{
	LastInstigator = InstigatorActor;

	if (bLocked && IsClosed())
	{
		ReportNoise(EEGENoiseType::DoorRattle, RattleLoudness, InstigatorActor);
		return;
	}

	// Kapı hangi yöne açıldıysa tekerlek o yönde ilerletir ya da geri getirir; kapalıysa itenin karşısına açar.
	const float Sign = IsClosed() ? GetPushSign(InstigatorActor) : FMath::Sign(Angle);
	const float Base = bHasWheelTarget ? WheelTargetAngle : Angle;
	const float Magnitude = FMath::Clamp(FMath::Abs(Base) + Steps * WheelStepDegrees, 0.0f, MaxOpenAngle);

	WheelTargetAngle = Sign * Magnitude;
	bHasWheelTarget = true;
	AngularVelocity = 0.0f;
}

bool AEGEDoor::ForceInteract(AActor* InstigatorActor)
{
	LastInstigator = InstigatorActor;

	if (bLocked)
	{
		LockIntegrity -= KickLockDamage;
		if (LockIntegrity > 0.0f)
		{
			// Kilit dayandı: gürültü çıktı ama kapı açılmadı.
			ReportNoise(EEGENoiseType::DoorBreach, BreachLoudness * FailedKickLoudnessScale, InstigatorActor);
			return true;
		}
		bLocked = false;
	}

	bHasWheelTarget = false;
	AngularVelocity = GetPushSign(InstigatorActor) * BreachSpeed;

	ReportNoise(EEGENoiseType::DoorBreach, BreachLoudness, InstigatorActor);
	ShockNearbyCameras();
	return true;
}

void AEGEDoor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// --- Tekerlekle sessiz aralama: sabit, düşük hız ---
	if (bHasWheelTarget)
	{
		const float Next = FMath::FInterpConstantTo(Angle, WheelTargetAngle, DeltaSeconds, WheelSpeed);
		if (IsBlockedAtAngle(Next))
		{
			bHasWheelTarget = false;
			return;
		}

		Angle = Next;
		if (FMath::IsNearlyEqual(Angle, WheelTargetAngle, WheelTargetTolerance))
		{
			bHasWheelTarget = false;
		}
		ApplyAngle();
		return;
	}

	if (FMath::IsNearlyZero(AngularVelocity))
	{
		return;
	}

	// --- Serbest dönüş: sürtünmeyle yavaşlar ---
	AngularVelocity *= FMath::Exp(-AngularDamping * DeltaSeconds);
	float Next = Angle + AngularVelocity * DeltaSeconds;

	// Açılma sınırı: çarpar ve geri seker.
	if (FMath::Abs(Next) > MaxOpenAngle)
	{
		const float ImpactSpeed = FMath::Abs(AngularVelocity);
		Next = FMath::Sign(Next) * MaxOpenAngle;
		AngularVelocity = -AngularVelocity * LimitRestitution;
		if (ImpactSpeed > SlamSpeedThreshold)
		{
			ReportNoise(EEGENoiseType::DoorSlam, ImpactSpeed * SlamLoudnessPerSpeed, LastInstigator.Get());
		}
	}

	// Kapanma: kanat kasaya ulaşınca durur. Yavaş gelirse mandal sessizce tutar, hızlı gelirse çarpar.
	const bool bWasOpen = !FMath::IsNearlyZero(Angle);
	const bool bReachedFrame = bWasOpen && (Next * Angle <= 0.0f);
	if (bReachedFrame)
	{
		const float ImpactSpeed = FMath::Abs(AngularVelocity);
		if (ImpactSpeed > SlamSpeedThreshold)
		{
			ReportNoise(EEGENoiseType::DoorSlam, ImpactSpeed * SlamLoudnessPerSpeed, LastInstigator.Get());
		}
		Angle = 0.0f;
		AngularVelocity = 0.0f;
		ApplyAngle();
		return;
	}

	// Yolunda biri varsa kanat ona dayanır ve durur.
	if (IsBlockedAtAngle(Next))
	{
		AngularVelocity = 0.0f;
		return;
	}

	Angle = Next;
	ApplyAngle();

	// Gıcırtı: eşiğin üstündeki hızla orantılı, aralıklı bildirilir.
	TimeSinceCreak += DeltaSeconds;
	const float Speed = FMath::Abs(AngularVelocity);
	if (Speed > CreakSpeedThreshold && TimeSinceCreak >= CreakInterval)
	{
		TimeSinceCreak = 0.0f;
		ReportNoise(EEGENoiseType::DoorCreak, (Speed - CreakSpeedThreshold) * CreakLoudnessPerSpeed, LastInstigator.Get());
	}

	if (Speed < RestSpeed)
	{
		AngularVelocity = 0.0f;
	}
}
