// EGE Bodycam - silah bileşeni.

#include "Weapons/EGEWeaponComponent.h"

#include "EGEBodycam.h"
#include "Ballistics/EGEProjectileSubsystem.h"
#include "Camera/EGEBodycamComponent.h"
#include "Camera/EGECameraMotionComponent.h"
#include "Core/EGECollision.h"
#include "Core/EGEEngineAssets.h"
#include "Core/EGENoiseSubsystem.h"
#include "Movement/EGECharacterMovementComponent.h"
#include "Weapons/EGEEjectedProp.h"
#include "Weapons/EGEWeaponData.h"
#include "Weapons/EGEWeaponSettings.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

namespace
{
	constexpr float SecondsPerMinute = 60.0f;
	constexpr float ArcMinutesPerDegree = 60.0f;

	// El titremesi yatayda dikeyin yarı frekansında salınır: namlu ucu yatık bir sekiz çizer.
	constexpr float IdleSwayYawFrequencyRatio = 0.5f;

	// Yürürken namlu her adımda bir kez yukarı-aşağı, iki adımda bir kez sağa-sola gider.
	constexpr float MoveSwayPitchFrequencyRatio = 2.0f;

	// Kovanın dönme hızı (derece/saniye); yön rastgeledir.
	constexpr float EjectedSpinDegreesPerSecond = 900.0f;

	// Bırakılan şarjörün dönme hızı (derece/saniye); yön rastgeledir.
	constexpr float DroppedMagazineSpinDegreesPerSecond = 220.0f;

	// Bırakılan şarjör elden bu hızla aşağı düşer (cm/saniye).
	constexpr float DroppedMagazineSpeed = 60.0f;

	// Bırakılan şarjörün kütlesi (kg): boş 30'luk alüminyum şarjör.
	constexpr float DroppedMagazineMassKg = 0.12f;

	float RandomSigned()
	{
		return FMath::FRandRange(-1.0f, 1.0f);
	}
}

UEGEWeaponComponent::UEGEWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Hareket ve kamera güncellendikten sonra çalışır; silah o karenin kamera konumuna göre yerleşir.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

const UEGEWeaponData& UEGEWeaponComponent::GetData() const
{
	return ActiveData != nullptr ? *ActiveData : *GetDefault<UEGEWeaponData>();
}

void UEGEWeaponComponent::ResolveData()
{
	if (WeaponData != nullptr)
	{
		ActiveData = WeaponData.Get();
		return;
	}

	const UEGEWeaponSettings* Settings = GetDefault<UEGEWeaponSettings>();
	if (!Settings->PlayerWeaponData.IsNull())
	{
		ActiveData = Cast<UEGEWeaponData>(Settings->PlayerWeaponData.TryLoad());
		if (ActiveData == nullptr)
		{
			UE_LOG(LogEGE, Warning, TEXT("[Weapon] Weapon data '%s' could not be loaded. Using class defaults. Check Project Settings > Game > EGE Weapons."), *Settings->PlayerWeaponData.ToString());
		}
	}

	if (ActiveData == nullptr)
	{
		ActiveData = GetDefault<UEGEWeaponData>();
	}
}

void UEGEWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	ResolveData();
	const UEGEWeaponData& Data = GetData();

	const AActor* Owner = GetOwner();
	Movement = Owner != nullptr ? Owner->FindComponentByClass<UEGECharacterMovementComponent>() : nullptr;
	CameraMotion = Owner != nullptr ? Owner->FindComponentByClass<UEGECameraMotionComponent>() : nullptr;
	Bodycam = Owner != nullptr ? Owner->FindComponentByClass<UEGEBodycamComponent>() : nullptr;

	// Dolu şarjör takılı, fişek yatağında bir mermi.
	MagazineRounds = Data.MagazineCapacity;
	bMagazineInserted = true;
	bRoundChambered = true;
	SpareMagazines.Init(Data.MagazineCapacity, Data.SpareMagazines);

	// Seçici, listedeki ilk "emniyet dışı" konumda başlar.
	FireModeIndex = Data.FireModes.IndexOfByPredicate([](const EEGEFireMode Mode) { return Mode != EEGEFireMode::Safe; });
	if (FireModeIndex == INDEX_NONE)
	{
		FireModeIndex = 0;
	}
	FireMode = Data.FireModes.IsValidIndex(FireModeIndex) ? Data.FireModes[FireModeIndex] : EEGEFireMode::Semi;

	// Yaylar hedef pozda başlar; oyun başında silah ekranın ortasından savrulmaz.
	const FEGEWeaponPose& Pose = GetTargetPose();
	LocationSpring.Value = Pose.Location;
	RotationSpring.Value = FVector(Pose.Rotation.Pitch, Pose.Rotation.Yaw, Pose.Rotation.Roll);
	TimeSinceShot = Data.PointShootingHoldTime;

	CreateVisuals();
}

void UEGEWeaponComponent::CreateVisuals()
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr)
	{
		return;
	}

	const UEGEWeaponData& Data = GetData();

	// --- Silah mesh'i ---
	WeaponMesh = NewObject<UStaticMeshComponent>(Owner, TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(this);
	WeaponMesh->SetMobility(EComponentMobility::Movable);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UStaticMesh* MeshAsset = Data.Mesh.LoadSynchronous();
	if (MeshAsset != nullptr)
	{
		WeaponMesh->SetStaticMesh(MeshAsset);
	}
	else
	{
		WeaponMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, EGEEngineAssets::CubeMesh));
		WeaponMesh->SetRelativeLocation(Data.PlaceholderOffset);
		WeaponMesh->SetRelativeScale3D(Data.PlaceholderSize / EGEEngineAssets::BasicShapeSize);
	}
	WeaponMesh->RegisterComponent();

	// --- Fener ---
	Flashlight = NewObject<USpotLightComponent>(Owner, TEXT("WeaponFlashlight"));
	Flashlight->SetupAttachment(this);
	Flashlight->SetMobility(EComponentMobility::Movable);
	Flashlight->SetRelativeLocation(Data.AccessoryOffset);
	Flashlight->SetIntensityUnits(ELightUnits::Candelas);
	Flashlight->SetIntensity(Data.FlashlightIntensity);
	Flashlight->SetLightColor(Data.FlashlightColor);
	Flashlight->SetInnerConeAngle(Data.FlashlightInnerCone);
	Flashlight->SetOuterConeAngle(Data.FlashlightOuterCone);
	Flashlight->SetAttenuationRadius(Data.FlashlightRange);
	Flashlight->SetVolumetricScatteringIntensity(Data.FlashlightVolumetricScattering);
	Flashlight->SetVisibility(false);
	Flashlight->RegisterComponent();

	// --- Lazer: çok dar bir spot ışık. Yüzeyde nokta, siste ince bir çizgi bırakır; ayrı bir mesh ya da efekt gerekmez. ---
	Laser = NewObject<USpotLightComponent>(Owner, TEXT("WeaponLaser"));
	Laser->SetupAttachment(this);
	Laser->SetMobility(EComponentMobility::Movable);
	Laser->SetRelativeLocation(Data.AccessoryOffset);
	Laser->SetIntensityUnits(ELightUnits::Candelas);
	Laser->SetIntensity(Data.LaserIntensity);
	Laser->SetLightColor(Data.LaserColor);
	Laser->SetInnerConeAngle(Data.LaserConeAngle);
	Laser->SetOuterConeAngle(Data.LaserConeAngle);
	Laser->SetAttenuationRadius(Data.LaserRange);
	Laser->SetVolumetricScatteringIntensity(Data.LaserVolumetricScattering);
	Laser->SetCastShadows(false);
	Laser->SetVisibility(false);
	Laser->RegisterComponent();

	// --- Namlu alevi: karanlık odada tek kareliğine her şeyi aydınlatan ışık ---
	MuzzleFlash = NewObject<UPointLightComponent>(Owner, TEXT("WeaponMuzzleFlash"));
	MuzzleFlash->SetupAttachment(this);
	MuzzleFlash->SetMobility(EComponentMobility::Movable);
	MuzzleFlash->SetRelativeLocation(Data.MuzzleOffset);
	MuzzleFlash->SetIntensityUnits(ELightUnits::Candelas);
	MuzzleFlash->SetIntensity(Data.MuzzleFlashIntensity);
	MuzzleFlash->SetLightColor(Data.MuzzleFlashColor);
	MuzzleFlash->SetAttenuationRadius(Data.MuzzleFlashRadius);
	MuzzleFlash->SetCastShadows(false);
	MuzzleFlash->SetVisibility(false);
	MuzzleFlash->RegisterComponent();
}

// =============================================================================
// Girdi
// =============================================================================

FVector2D UEGEWeaponComponent::ConsumeLookInput(const FVector2D& LookAxis)
{
	const double Scale = GetData().DegreesPerLookUnit;

	// Denetleyicide pozitif dikey girdi aşağı baktırır; nişan kaymasında pozitif Y yukarıdır.
	const FVector2D Desired = AimOffset + FVector2D(LookAxis.X * Scale, -LookAxis.Y * Scale);
	const FVector2D Limit = GetDeadzone();
	const FVector2D Clamped(FMath::Clamp(Desired.X, -Limit.X, Limit.X), FMath::Clamp(Desired.Y, -Limit.Y, Limit.Y));

	AimOffset = Clamped;

	const FVector2D Overflow = Desired - Clamped;
	return FVector2D(Overflow.X / Scale, -Overflow.Y / Scale);
}

void UEGEWeaponComponent::SetTriggerHeld(const bool bHeld)
{
	bTriggerHeld = bHeld;
	if (bHeld)
	{
		// Tetiğe basmak silahı alçak hazırdan kaldırır.
		bLowReadyRequested = false;
	}
	else
	{
		bShotThisPull = false;
	}
}

void UEGEWeaponComponent::SetAimHeld(const bool bHeld)
{
	bAimHeld = bHeld;
	if (bHeld)
	{
		bLowReadyRequested = false;
	}
}

void UEGEWeaponComponent::SetSwayMultiplier(const float Multiplier)
{
	SwayMultiplier = FMath::Max(Multiplier, 0.0f);
}

void UEGEWeaponComponent::SetHandsBusy(const bool bBusy)
{
	bHandsBusy = bBusy;
}

void UEGEWeaponComponent::ToggleLowReady()
{
	bLowReadyRequested = !bLowReadyRequested;
}

void UEGEWeaponComponent::CycleFireMode()
{
	const UEGEWeaponData& Data = GetData();
	if (Data.FireModes.Num() == 0 || Action != EEGEWeaponAction::None)
	{
		return;
	}

	FireModeIndex = (FireModeIndex + 1) % Data.FireModes.Num();
	FireMode = Data.FireModes[FireModeIndex];
	ReportHandlingNoise();
}

void UEGEWeaponComponent::ReloadPressed()
{
	bReloadHeld = true;
	bReloadHoldConsumed = false;
	ReloadHoldTime = 0.0f;
}

void UEGEWeaponComponent::ReloadReleased()
{
	bReloadHeld = false;
	if (bReloadHoldConsumed)
	{
		// Basılı tutma şarjör kontrolünü başlattı; bırakmak ayrıca bir şey yapmaz.
		return;
	}

	if (bReloadTapPending)
	{
		// Süre dolmadan gelen ikinci basış: hızlı değişim.
		bReloadTapPending = false;
		StartAction(EEGEWeaponAction::FastReload);
	}
	else
	{
		// İlk basış: ikinci gelmezse taktik değişim başlar.
		bReloadTapPending = true;
		ReloadTapTime = 0.0f;
	}
}

void UEGEWeaponComponent::ToggleFlashlight()
{
	bFlashlightOn = !bFlashlightOn;
	if (Flashlight != nullptr)
	{
		Flashlight->SetVisibility(bFlashlightOn);
	}
	ReportHandlingNoise();
}

void UEGEWeaponComponent::ToggleLaser()
{
	bLaserOn = !bLaserOn;
	if (Laser != nullptr)
	{
		Laser->SetVisibility(bLaserOn);
	}
	ReportHandlingNoise();
}

// =============================================================================
// Durum
// =============================================================================

FTransform UEGEWeaponComponent::GetMuzzleTransform() const
{
	const FTransform& WeaponTransform = GetComponentTransform();
	return FTransform(WeaponTransform.GetRotation(), WeaponTransform.TransformPosition(GetData().MuzzleOffset));
}

bool UEGEWeaponComponent::IsSprinting() const
{
	return Movement != nullptr && Movement->GetGait() == EEGEGait::Sprint;
}

const FEGEWeaponPose& UEGEWeaponComponent::GetTargetPose() const
{
	const UEGEWeaponData& Data = GetData();

	switch (Action)
	{
	case EEGEWeaponAction::TacticalReload:
	case EEGEWeaponAction::FastReload:
		return Data.ReloadPose;
	case EEGEWeaponAction::MagazineCheck:
		return Data.MagazineCheckPose;
	default:
		break;
	}

	switch (Stance)
	{
	case EEGEWeaponStance::LowReady:
		return Data.LowReadyPose;
	case EEGEWeaponStance::PointShooting:
		return Data.PointShootingPose;
	case EEGEWeaponStance::ADS:
		return Data.AdsPose;
	default:
		return Data.HighReadyPose;
	}
}

FVector2D UEGEWeaponComponent::GetDeadzone() const
{
	const UEGEWeaponData& Data = GetData();
	return FMath::Lerp(Data.HipDeadzone, Data.AdsDeadzone, static_cast<double>(AdsAlpha));
}

bool UEGEWeaponComponent::CanFire() const
{
	const UEGEWeaponData& Data = GetData();
	return Action == EEGEWeaponAction::None
		&& !bHandsBusy
		&& FireMode != EEGEFireMode::Safe
		&& !IsSprinting()
		&& RaiseAlpha >= Data.FireReadyAlpha
		&& Retraction <= Data.RetractionBlocksFire;
}

int32 UEGEWeaponComponent::FindFullestSpare() const
{
	int32 BestIndex = INDEX_NONE;
	for (int32 Index = 0; Index < SpareMagazines.Num(); ++Index)
	{
		if (BestIndex == INDEX_NONE || SpareMagazines[Index] > SpareMagazines[BestIndex])
		{
			BestIndex = Index;
		}
	}
	return BestIndex;
}

EEGEMagazineEstimate UEGEWeaponComponent::EstimateMagazine() const
{
	const UEGEWeaponData& Data = GetData();
	if (!bMagazineInserted || MagazineRounds <= 0)
	{
		return EEGEMagazineEstimate::Empty;
	}

	const float Ratio = static_cast<float>(MagazineRounds) / static_cast<float>(FMath::Max(Data.MagazineCapacity, 1));
	if (Ratio < Data.NearlyEmptyRatio)
	{
		return EEGEMagazineEstimate::NearlyEmpty;
	}
	if (Ratio < Data.LowRatio)
	{
		return EEGEMagazineEstimate::Low;
	}
	if (Ratio < Data.HalfRatio)
	{
		return EEGEMagazineEstimate::Half;
	}
	if (Ratio < Data.NearlyFullRatio)
	{
		return EEGEMagazineEstimate::NearlyFull;
	}
	return EEGEMagazineEstimate::Full;
}

void UEGEWeaponComponent::ReportHandlingNoise() const
{
	const UEGEWeaponData& Data = GetData();
	UEGENoiseSubsystem::Report(this, EEGENoiseType::Equipment, GetComponentLocation(), Data.HandlingLoudness, Data.HandlingRange, GetOwner());
}

// =============================================================================
// Kare güncellemesi
// =============================================================================

void UEGEWeaponComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateReloadInput(DeltaTime);
	UpdateAction(DeltaTime);
	UpdateStance(DeltaTime);
	UpdateDeadzone();
	UpdateClearance(DeltaTime);
	UpdateTransform(DeltaTime);
	UpdateFiring(DeltaTime);
	UpdateMuzzleFlash(DeltaTime);
}

void UEGEWeaponComponent::UpdateReloadInput(const float DeltaTime)
{
	const UEGEWeaponData& Data = GetData();

	if (bReloadHeld && !bReloadHoldConsumed)
	{
		ReloadHoldTime += DeltaTime;
		if (ReloadHoldTime >= Data.MagazineCheckHoldTime)
		{
			bReloadHoldConsumed = true;
			bReloadTapPending = false;
			StartAction(EEGEWeaponAction::MagazineCheck);
		}
	}

	if (bReloadTapPending)
	{
		ReloadTapTime += DeltaTime;
		if (ReloadTapTime >= Data.DoubleTapWindow)
		{
			bReloadTapPending = false;
			StartAction(EEGEWeaponAction::TacticalReload);
		}
	}
}

void UEGEWeaponComponent::StartAction(const EEGEWeaponAction NewAction)
{
	if (Action != EEGEWeaponAction::None || NewAction == EEGEWeaponAction::None || bHandsBusy)
	{
		return;
	}

	const UEGEWeaponData& Data = GetData();
	switch (NewAction)
	{
	case EEGEWeaponAction::TacticalReload:
	case EEGEWeaponAction::FastReload:
		if (SpareMagazines.Num() == 0)
		{
			// Yelek boş: el şarjör gözüne gider, bir şey bulamaz.
			ReportHandlingNoise();
			return;
		}
		ActionTimeRemaining = NewAction == EEGEWeaponAction::FastReload ? Data.FastReloadTime : Data.TacticalReloadTime;
		break;
	case EEGEWeaponAction::MagazineCheck:
		ActionTimeRemaining = Data.MagazineCheckTime;
		break;
	default:
		return;
	}

	Action = NewAction;

	if (Action == EEGEWeaponAction::FastReload)
	{
		// Şarjör hemen yere bırakılır; içinde kalan mermiler kaybedilir.
		DropMagazine();
	}

	ReportHandlingNoise();
	OnActionStarted.Broadcast(Action);
}

void UEGEWeaponComponent::UpdateAction(const float DeltaTime)
{
	if (Action == EEGEWeaponAction::None)
	{
		return;
	}

	ActionTimeRemaining -= DeltaTime;
	if (ActionTimeRemaining <= 0.0f)
	{
		FinishAction();
	}
}

void UEGEWeaponComponent::FinishAction()
{
	const EEGEWeaponAction Finished = Action;
	Action = EEGEWeaponAction::None;
	ActionTimeRemaining = 0.0f;

	if (Finished == EEGEWeaponAction::MagazineCheck)
	{
		LastMagazineEstimate = EstimateMagazine();
		if (const UWorld* World = GetWorld())
		{
			LastMagazineCheckTime = World->GetTimeSeconds();
		}
		OnMagazineChecked.Broadcast(LastMagazineEstimate);
	}
	else
	{
		const int32 SpareIndex = FindFullestSpare();
		if (SpareIndex != INDEX_NONE)
		{
			const int32 NewRounds = SpareMagazines[SpareIndex];
			if (Finished == EEGEWeaponAction::TacticalReload && bMagazineInserted)
			{
				// Çıkan şarjör, içindekiyle birlikte yelekteki aynı göze girer.
				SpareMagazines[SpareIndex] = MagazineRounds;
			}
			else
			{
				SpareMagazines.RemoveAt(SpareIndex);
			}

			MagazineRounds = NewRounds;
			bMagazineInserted = true;
		}

		// Fişek yatağı boşsa sürgü bırakılır ve şarjörden bir mermi sürülür.
		if (!bRoundChambered && MagazineRounds > 0)
		{
			--MagazineRounds;
			bRoundChambered = true;
		}
	}

	ReportHandlingNoise();
	OnActionFinished.Broadcast(Finished);
}

void UEGEWeaponComponent::UpdateStance(const float DeltaTime)
{
	const UEGEWeaponData& Data = GetData();

	if (IsSprinting() || bHandsBusy || (bLowReadyRequested && !bTriggerHeld && !bAimHeld))
	{
		Stance = EEGEWeaponStance::LowReady;
	}
	else if (bAimHeld)
	{
		Stance = EEGEWeaponStance::ADS;
	}
	else if (bTriggerHeld || TimeSinceShot < Data.PointShootingHoldTime)
	{
		Stance = EEGEWeaponStance::PointShooting;
	}
	else
	{
		Stance = EEGEWeaponStance::HighReady;
	}

	const bool bBusy = Action != EEGEWeaponAction::None;
	const float RaiseTarget = (!bBusy && Stance != EEGEWeaponStance::LowReady) ? 1.0f : 0.0f;
	const float AdsTarget = (!bBusy && Stance == EEGEWeaponStance::ADS) ? 1.0f : 0.0f;

	RaiseAlpha = FMath::FInterpConstantTo(RaiseAlpha, RaiseTarget, DeltaTime, Data.RaiseSpeed);
	AdsAlpha = FMath::FInterpConstantTo(AdsAlpha, AdsTarget, DeltaTime, Data.AdsSpeed);
}

void UEGEWeaponComponent::UpdateDeadzone()
{
	// Serbest alan daraldıysa (nişana geçiş) ya da geri tepme silahı kenarın dışına ittiyse taşan açı kameraya aktarılır:
	// silah dünyada aynı noktaya bakmayı sürdürür, kamera ona doğru döner.
	const FVector2D Limit = GetDeadzone();
	const FVector2D Clamped(FMath::Clamp(AimOffset.X, -Limit.X, Limit.X), FMath::Clamp(AimOffset.Y, -Limit.Y, Limit.Y));
	const FVector2D Excess = AimOffset - Clamped;
	if (Excess.IsNearlyZero())
	{
		return;
	}

	AimOffset = Clamped;

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	AController* Controller = OwnerPawn != nullptr ? OwnerPawn->GetController() : nullptr;
	if (Controller != nullptr)
	{
		FRotator ControlRotation = Controller->GetControlRotation();
		ControlRotation.Yaw += Excess.X;
		ControlRotation.Pitch += Excess.Y;
		Controller->SetControlRotation(ControlRotation);
	}
}

void UEGEWeaponComponent::UpdateClearance(const float DeltaTime)
{
	const UEGEWeaponData& Data = GetData();
	const UWorld* World = GetWorld();
	const USceneComponent* Parent = GetAttachParent();
	if (World == nullptr || Parent == nullptr)
	{
		return;
	}

	// Kameradan, silahın nişan aldığı yöne doğru küre süpürülür.
	const FRotator AimRotation(AimOffset.Y, AimOffset.X, 0.0);
	const FVector Start = Parent->GetComponentLocation();
	const FVector Direction = Parent->GetComponentQuat().RotateVector(AimRotation.Vector());
	const FVector End = Start + Direction * Data.ClearanceLength;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEWeaponClearance), false, GetOwner());
	FHitResult Hit;
	float TargetRetraction = 0.0f;
	if (World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, EGECollision::WeaponClearance, FCollisionShape::MakeSphere(Data.ClearanceProbeRadius), Params))
	{
		TargetRetraction = FMath::Clamp(Data.ClearanceLength - Hit.Distance, 0.0f, Data.MaxRetraction);
	}

	Retraction = FMath::FInterpTo(Retraction, TargetRetraction, DeltaTime, Data.RetractionInterpSpeed);
}

void UEGEWeaponComponent::UpdateTransform(const float DeltaTime)
{
	const UEGEWeaponData& Data = GetData();
	const FEGEWeaponPose& Pose = GetTargetPose();

	// --- Salınım: el titremesi (yorgunlukla büyür) + yürüyüş ---
	const float Exertion = Movement != nullptr ? Movement->GetExertion() : 0.0f;
	const float Speed = GetOwner() != nullptr ? static_cast<float>(GetOwner()->GetVelocity().Size2D()) : 0.0f;
	const float SpeedRatio = FMath::Clamp(Speed / Data.MoveSwayReferenceSpeed, 0.0f, MoveSwayPitchFrequencyRatio);

	IdleSwayTime += DeltaTime;
	MoveSwayPhase = FMath::Fmod(MoveSwayPhase + DeltaTime * Data.MoveSwayFrequency * SpeedRatio * 2.0f * UE_PI, 2.0f * UE_PI);

	const float IdleAmount = Data.IdleSwayDegrees * (1.0f + Exertion * Data.ExertionSwayScale) * Pose.SwayScale * SwayMultiplier;
	const float IdlePhase = IdleSwayTime * Data.IdleSwayFrequency * 2.0f * UE_PI;
	const float MoveAmount = Data.MoveSwayDegrees * SpeedRatio * Pose.SwayScale * SwayMultiplier;

	const float SwayPitch = IdleAmount * FMath::Sin(IdlePhase) + MoveAmount * FMath::Sin(MoveSwayPhase * MoveSwayPitchFrequencyRatio);
	const float SwayYaw = IdleAmount * FMath::Sin(IdlePhase * IdleSwayYawFrequencyRatio) + MoveAmount * FMath::Sin(MoveSwayPhase);

	// --- Hedef: nişan kayması + poz + duvar + salınım ---
	// Poz konumu nişan dönüşüyle birlikte döner: silah kendi ekseninde değil, omuz çevresinde döner.
	const FRotator AimRotation(AimOffset.Y, AimOffset.X, 0.0);
	const FVector TargetLocation = AimRotation.RotateVector(Pose.Location - FVector(Retraction, 0.0, 0.0));
	const FVector TargetRotation(
		AimOffset.Y + Pose.Rotation.Pitch + Retraction * Data.RetractionPitchPerCm + SwayPitch,
		AimOffset.X + Pose.Rotation.Yaw + SwayYaw,
		Pose.Rotation.Roll);

	LocationSpring.Step(Data.LocationSpring, TargetLocation, DeltaTime);
	RotationSpring.Step(Data.RotationSpring, TargetRotation, DeltaTime);

	// --- Kameraya göre yerleştir; eğilme varsa silah da gövdeyle birlikte kayar ---
	FTransform Local(FRotator(RotationSpring.Value.X, RotationSpring.Value.Y, RotationSpring.Value.Z), LocationSpring.Value);
	if (Bodycam != nullptr)
	{
		Local = Local * Bodycam->GetPoseOffset();
	}
	SetRelativeTransform(Local);
}

void UEGEWeaponComponent::UpdateFiring(const float DeltaTime)
{
	const UEGEWeaponData& Data = GetData();
	TimeSinceShot += DeltaTime;

	if (!bTriggerHeld || (bShotThisPull && FireMode != EEGEFireMode::Auto))
	{
		return;
	}

	const float ShotInterval = SecondsPerMinute / Data.RoundsPerMinute;
	if (TimeSinceShot < ShotInterval || !CanFire())
	{
		return;
	}

	if (bRoundChambered)
	{
		FireShot();
	}
	else if (!bShotThisPull)
	{
		DryFire();
	}
	bShotThisPull = true;
}

void UEGEWeaponComponent::FireShot()
{
	const UEGEWeaponData& Data = GetData();
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (World == nullptr || Owner == nullptr)
	{
		return;
	}

	// Yataktaki mermi atılır; şarjörde varsa yenisi sürülür.
	bRoundChambered = false;
	if (bMagazineInserted && MagazineRounds > 0)
	{
		--MagazineRounds;
		bRoundChambered = true;
	}
	TimeSinceShot = 0.0f;

	// Mermi namlunun baktığı yöne gider. Benzetim silahın kökünden başlar: namlu ince bir duvarın öbür yanına
	// geçmiş olsa bile mermi o duvara çarpar.
	const FTransform& WeaponTransform = GetComponentTransform();
	const FVector Forward = WeaponTransform.GetUnitAxis(EAxis::X);
	const FVector Direction = FMath::VRandCone(Forward, FMath::DegreesToRadians(Data.MechanicalSpreadMoa / ArcMinutesPerDegree));
	const FVector MuzzleLocation = WeaponTransform.TransformPosition(Data.MuzzleOffset);

	if (UEGEProjectileSubsystem* Projectiles = World->GetSubsystem<UEGEProjectileSubsystem>())
	{
		Projectiles->FireBullet(Data.Ammo, WeaponTransform.GetLocation(), Direction, Owner);
	}

	// --- Geri tepme ---
	const float RecoilScale = GetTargetPose().RecoilScale;
	AimOffset.X += RandomSigned() * Data.DriftPerShot * RecoilScale;
	AimOffset.Y += Data.ClimbPerShot * RecoilScale;

	RotationSpring.AddImpulse(FVector(Data.RotationKick.X, RandomSigned() * Data.RotationKick.Y, RandomSigned() * Data.RotationKick.Z) * RecoilScale);
	LocationSpring.AddImpulse(FVector(-Data.LocationKick.X, RandomSigned() * Data.LocationKick.Y, Data.LocationKick.Z) * RecoilScale);

	if (CameraMotion != nullptr)
	{
		CameraMotion->AddRotationImpulse(FRotator(Data.CameraKick.X, RandomSigned() * Data.CameraKick.Y, RandomSigned() * Data.CameraKick.Z) * RecoilScale);
		CameraMotion->AddTrauma(Data.CameraTrauma);
	}

	// --- Işık, ses, kovan ---
	if (MuzzleFlash != nullptr)
	{
		MuzzleFlash->SetVisibility(true);
		MuzzleFlashTimeRemaining = Data.MuzzleFlashDuration;
	}

	UEGENoiseSubsystem::Report(this, EEGENoiseType::Gunshot, MuzzleLocation, Data.GunshotLoudness, Data.GunshotRange, Owner);
	EjectCasing();

	OnFired.Broadcast(MuzzleLocation, Direction);
}

void UEGEWeaponComponent::DryFire()
{
	ReportHandlingNoise();
	OnDryFire.Broadcast();
}

void UEGEWeaponComponent::EjectCasing()
{
	const UEGEWeaponData& Data = GetData();
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (World == nullptr || Owner == nullptr)
	{
		return;
	}

	const FTransform& WeaponTransform = GetComponentTransform();
	const FVector Location = WeaponTransform.TransformPosition(Data.EjectionOffset);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = Owner;
	SpawnParameters.Instigator = Cast<APawn>(Owner);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AEGEEjectedProp* Casing = World->SpawnActor<AEGEEjectedProp>(AEGEEjectedProp::StaticClass(), Location, WeaponTransform.Rotator(), SpawnParameters);
	if (Casing == nullptr)
	{
		return;
	}

	const float Jitter = 1.0f + RandomSigned() * Data.CasingVelocityJitter;
	const FVector Velocity = WeaponTransform.TransformVectorNoScale(Data.CasingVelocity) * Jitter + Owner->GetVelocity();
	const FVector Spin = FVector(RandomSigned(), RandomSigned(), RandomSigned()) * EjectedSpinDegreesPerSecond;
	Casing->Launch(FVector(Data.CasingSize.X, Data.CasingSize.X, Data.CasingSize.Y), true, Velocity, Spin, EEGENoiseType::ShellCasing);
}

void UEGEWeaponComponent::DropMagazine()
{
	if (!bMagazineInserted)
	{
		return;
	}

	bMagazineInserted = false;
	MagazineRounds = 0;

	const UEGEWeaponData& Data = GetData();
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (World == nullptr || Owner == nullptr)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = Owner;
	SpawnParameters.Instigator = Cast<APawn>(Owner);
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FTransform& WeaponTransform = GetComponentTransform();
	AEGEEjectedProp* Magazine = World->SpawnActor<AEGEEjectedProp>(AEGEEjectedProp::StaticClass(), WeaponTransform.GetLocation(), WeaponTransform.Rotator(), SpawnParameters);
	if (Magazine == nullptr)
	{
		return;
	}

	Magazine->MassKg = DroppedMagazineMassKg;
	const FVector Velocity = Owner->GetVelocity() + FVector(0.0, 0.0, -DroppedMagazineSpeed);
	const FVector Spin = FVector(RandomSigned(), RandomSigned(), RandomSigned()) * DroppedMagazineSpinDegreesPerSecond;
	Magazine->Launch(Data.DroppedMagazineSize, false, Velocity, Spin, EEGENoiseType::Equipment);
}

void UEGEWeaponComponent::UpdateMuzzleFlash(const float DeltaTime)
{
	if (MuzzleFlashTimeRemaining <= 0.0f)
	{
		return;
	}

	MuzzleFlashTimeRemaining -= DeltaTime;
	if (MuzzleFlashTimeRemaining <= 0.0f && MuzzleFlash != nullptr)
	{
		MuzzleFlash->SetVisibility(false);
	}
}
