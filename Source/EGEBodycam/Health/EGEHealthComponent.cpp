// EGE Bodycam - bölgesel hasar, yelek, kanama ve travma.

#include "Health/EGEHealthComponent.h"

#include "Ballistics/EGEBallisticsSettings.h"
#include "Ballistics/EGEProjectileSubsystem.h"
#include "Camera/EGEBodycamComponent.h"
#include "Camera/EGECameraMotionComponent.h"
#include "Core/EGECollision.h"
#include "Core/EGENoiseSubsystem.h"
#include "Movement/EGECharacterMovementComponent.h"
#include "Weapons/EGEWeaponComponent.h"

#include "Components/CapsuleComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Perception/AISense_Damage.h"

namespace
{
	constexpr float SecondsPerMinute = 60.0f;

	int32 ToIndex(const EEGEBodyRegion Region)
	{
		return static_cast<int32>(Region);
	}

	FEGERegionSettings MakeRegion(const float MaxHealth, const float ThicknessCm, const bool bVital, const bool bLimb)
	{
		FEGERegionSettings Settings;
		Settings.MaxHealth = MaxHealth;
		Settings.ThicknessCm = ThicknessCm;
		Settings.bVital = bVital;
		Settings.bLimb = bLimb;
		return Settings;
	}
}

#if !UE_BUILD_SHIPPING
namespace
{
	/** Sınama komutu: yerel oyuncuya kanayan bir yara açar. Düşman olmadan hasar zincirini denemek için. */
	void HurtLocalPlayer(const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* PlayerController = World != nullptr ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PlayerController != nullptr ? PlayerController->GetPawn() : nullptr;
		UEGEHealthComponent* Health = Pawn != nullptr ? Pawn->FindComponentByClass<UEGEHealthComponent>() : nullptr;
		if (Health == nullptr || Args.Num() < 2)
		{
			return;
		}

		const int32 RegionIndex = FMath::Clamp(FCString::Atoi(*Args[0]), 0, EGEBodyRegionCount - 1);
		const float Damage = FCString::Atof(*Args[1]);
		Health->ApplyDamage(static_cast<EEGEBodyRegion>(RegionIndex), Damage, nullptr, Pawn->GetActorLocation(), Pawn->GetActorForwardVector(), 1.0f);
	}

	FAutoConsoleCommandWithWorldAndArgs HurtCommand(
		TEXT("ege.Hurt"),
		TEXT("ege.Hurt <Region> <Damage>: wounds the local player. Regions: 0 Head, 1 Chest, 2 Abdomen, 3 LeftArm, 4 RightArm, 5 LeftLeg, 6 RightLeg."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HurtLocalPlayer));
}
#endif

UEGEHealthComponent::UEGEHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Sütunlar: en yüksek sağlık, doku kalınlığı (cm), ölümcül, uzuv.
	Regions.Add(EEGEBodyRegion::Head, MakeRegion(40.0f, 18.0f, true, false));
	Regions.Add(EEGEBodyRegion::Chest, MakeRegion(100.0f, 25.0f, true, false));
	Regions.Add(EEGEBodyRegion::Abdomen, MakeRegion(90.0f, 22.0f, false, false));
	Regions.Add(EEGEBodyRegion::LeftArm, MakeRegion(70.0f, 9.0f, false, true));
	Regions.Add(EEGEBodyRegion::RightArm, MakeRegion(70.0f, 9.0f, false, true));
	Regions.Add(EEGEBodyRegion::LeftLeg, MakeRegion(80.0f, 14.0f, false, true));
	Regions.Add(EEGEBodyRegion::RightLeg, MakeRegion(80.0f, 14.0f, false, true));

	ArmoredRegions = { EEGEBodyRegion::Chest, EEGEBodyRegion::Abdomen };

	// Unreal mannequin iskeletinin kemik adları. Farklı bir iskelet kullanılırsa bu tablo editörden değiştirilir.
	BoneRegions.Add(TEXT("head"), EEGEBodyRegion::Head);
	BoneRegions.Add(TEXT("neck_01"), EEGEBodyRegion::Head);
	BoneRegions.Add(TEXT("neck_02"), EEGEBodyRegion::Head);
	BoneRegions.Add(TEXT("spine_03"), EEGEBodyRegion::Chest);
	BoneRegions.Add(TEXT("spine_04"), EEGEBodyRegion::Chest);
	BoneRegions.Add(TEXT("spine_05"), EEGEBodyRegion::Chest);
	BoneRegions.Add(TEXT("clavicle_l"), EEGEBodyRegion::Chest);
	BoneRegions.Add(TEXT("clavicle_r"), EEGEBodyRegion::Chest);
	BoneRegions.Add(TEXT("pelvis"), EEGEBodyRegion::Abdomen);
	BoneRegions.Add(TEXT("spine_01"), EEGEBodyRegion::Abdomen);
	BoneRegions.Add(TEXT("spine_02"), EEGEBodyRegion::Abdomen);
	BoneRegions.Add(TEXT("upperarm_l"), EEGEBodyRegion::LeftArm);
	BoneRegions.Add(TEXT("lowerarm_l"), EEGEBodyRegion::LeftArm);
	BoneRegions.Add(TEXT("hand_l"), EEGEBodyRegion::LeftArm);
	BoneRegions.Add(TEXT("upperarm_r"), EEGEBodyRegion::RightArm);
	BoneRegions.Add(TEXT("lowerarm_r"), EEGEBodyRegion::RightArm);
	BoneRegions.Add(TEXT("hand_r"), EEGEBodyRegion::RightArm);
	BoneRegions.Add(TEXT("thigh_l"), EEGEBodyRegion::LeftLeg);
	BoneRegions.Add(TEXT("calf_l"), EEGEBodyRegion::LeftLeg);
	BoneRegions.Add(TEXT("foot_l"), EEGEBodyRegion::LeftLeg);
	BoneRegions.Add(TEXT("thigh_r"), EEGEBodyRegion::RightLeg);
	BoneRegions.Add(TEXT("calf_r"), EEGEBodyRegion::RightLeg);
	BoneRegions.Add(TEXT("foot_r"), EEGEBodyRegion::RightLeg);
}

void UEGEHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	for (int32 Index = 0; Index < EGEBodyRegionCount; ++Index)
	{
		RegionHealth[Index] = GetRegionSettings(static_cast<EEGEBodyRegion>(Index)).MaxHealth;
		bTourniquetApplied[Index] = false;
	}
	HeartRate = RestingHeartRate;

	AActor* Owner = GetOwner();
	if (Owner != nullptr)
	{
		Bodycam = Owner->FindComponentByClass<UEGEBodycamComponent>();
		CameraMotion = Owner->FindComponentByClass<UEGECameraMotionComponent>();
		Movement = Owner->FindComponentByClass<UEGECharacterMovementComponent>();
		Weapon = Owner->FindComponentByClass<UEGEWeaponComponent>();
	}

	if (UWorld* World = GetWorld())
	{
		if (UEGEProjectileSubsystem* Projectiles = World->GetSubsystem<UEGEProjectileSubsystem>())
		{
			Projectiles->RegisterFlybyListener(Owner);
			Projectiles->OnBulletFlyby.AddUObject(this, &UEGEHealthComponent::HandleBulletFlyby);
		}
		if (UEGENoiseSubsystem* Noises = World->GetSubsystem<UEGENoiseSubsystem>())
		{
			Noises->OnNoise.AddUObject(this, &UEGEHealthComponent::HandleNoise);
		}
	}
}

void UEGEHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UEGEProjectileSubsystem* Projectiles = World->GetSubsystem<UEGEProjectileSubsystem>())
		{
			Projectiles->UnregisterFlybyListener(GetOwner());
			Projectiles->OnBulletFlyby.RemoveAll(this);
		}
		if (UEGENoiseSubsystem* Noises = World->GetSubsystem<UEGENoiseSubsystem>())
		{
			Noises->OnNoise.RemoveAll(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

// =============================================================================
// Sorgular
// =============================================================================

const FEGERegionSettings& UEGEHealthComponent::GetRegionSettings(const EEGEBodyRegion Region) const
{
	static const FEGERegionSettings Fallback;
	const FEGERegionSettings* Found = Regions.Find(Region);
	return Found != nullptr ? *Found : Fallback;
}

float UEGEHealthComponent::GetRegionHealthFraction(const EEGEBodyRegion Region) const
{
	const float MaxHealth = GetRegionSettings(Region).MaxHealth;
	return MaxHealth > 0.0f ? FMath::Clamp(RegionHealth[ToIndex(Region)] / MaxHealth, 0.0f, 1.0f) : 0.0f;
}

float UEGEHealthComponent::GetLimbFunction(const EEGEBodyRegion Region) const
{
	const float Function = GetRegionHealthFraction(Region);
	return bTourniquetApplied[ToIndex(Region)] ? Function * TourniquetFunctionScale : Function;
}

float UEGEHealthComponent::GetBleedRate() const
{
	float Total = 0.0f;
	for (const FEGEWound& Wound : Wounds)
	{
		if (!Wound.bBandaged && !bTourniquetApplied[ToIndex(Wound.Region)])
		{
			Total += Wound.BleedRate;
		}
	}
	return Total;
}

float UEGEHealthComponent::GetBloodLossFactor() const
{
	const float Range = ImpairedBlood - DeadBlood;
	return Range > 0.0f ? FMath::Clamp((ImpairedBlood - Blood) / Range, 0.0f, 1.0f) : 0.0f;
}

EEGEBodyRegion UEGEHealthComponent::ResolveRegion(const FHitResult& Hit) const
{
	// İskelet mesh'ine isabet: kemik adı bölgeyi verir.
	if (!Hit.BoneName.IsNone())
	{
		if (const EEGEBodyRegion* Found = BoneRegions.Find(Hit.BoneName))
		{
			return *Found;
		}
	}

	// Kapsüle isabet: bölge, isabet noktasının yüksekliğinden ve yana uzaklığından bulunur.
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = Character != nullptr ? Character->GetCapsuleComponent() : nullptr;
	if (Capsule == nullptr)
	{
		return EEGEBodyRegion::Chest;
	}

	const FVector Local = Capsule->GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint);
	const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
	const float Radius = Capsule->GetUnscaledCapsuleRadius();
	const float Height = HalfHeight > 0.0f ? FMath::Clamp((static_cast<float>(Local.Z) + HalfHeight) / (2.0f * HalfHeight), 0.0f, 1.0f) : 0.5f;
	const bool bRightSide = Local.Y >= 0.0;

	if (Height >= HeadMinHeight)
	{
		return EEGEBodyRegion::Head;
	}
	if (Height >= AbdomenMinHeight)
	{
		if (FMath::Abs(static_cast<float>(Local.Y)) > Radius * ArmMinSideOffset)
		{
			return bRightSide ? EEGEBodyRegion::RightArm : EEGEBodyRegion::LeftArm;
		}
		return Height >= ChestMinHeight ? EEGEBodyRegion::Chest : EEGEBodyRegion::Abdomen;
	}
	return bRightSide ? EEGEBodyRegion::RightLeg : EEGEBodyRegion::LeftLeg;
}

// =============================================================================
// Hasar
// =============================================================================

float UEGEHealthComponent::ApplyBulletHit(const FEGEBulletHit& BulletHit)
{
	if (VitalState == EEGEVitalState::Dead)
	{
		// Cesedin dokusu mermiyi yine yavaşlatır ama yeni bir yara hesaplanmaz.
		return FMath::Min(BulletHit.EnergyJoules, GetDefault<UEGEBallisticsSettings>()->GetSurface(EGESurface::Flesh).EnergyLossPerCm * GetRegionSettings(EEGEBodyRegion::Chest).ThicknessCm);
	}

	const UEGEBallisticsSettings* Ballistics = GetDefault<UEGEBallisticsSettings>();
	const EEGEBodyRegion Region = ResolveRegion(BulletHit.Hit);
	const FEGERegionSettings& RegionSettings = GetRegionSettings(Region);
	const float PenetrationFactor = FMath::Max(BulletHit.Ammo.PenetrationFactor, UE_KINDA_SMALL_NUMBER);

	float Remaining = BulletHit.EnergyJoules;
	float Absorbed = 0.0f;
	float Damage = 0.0f;
	bool bStoppedByArmor = false;

	// --- Yelek: enerjiyi keser, yıpranır, altına künt travma bırakır ---
	if (bHasArmor && ArmorDurability > 0.0f && ArmoredRegions.Contains(Region))
	{
		const FEGESurfaceBallistics& Armor = Ballistics->GetSurface(EGESurface::BodyArmor);
		const float Required = (Armor.EntryEnergyLoss + ArmorThicknessCm * Armor.EnergyLossPerCm) * ArmorDurability / PenetrationFactor;
		const float ArmorAbsorbed = FMath::Min(Remaining, Required);

		ArmorDurability = FMath::Max(0.0f, ArmorDurability - ArmorAbsorbed / ArmorEnergyCapacity);
		Remaining -= ArmorAbsorbed;
		Absorbed += ArmorAbsorbed;
		Damage += ArmorAbsorbed * BluntDamagePerJoule;
		bStoppedByArmor = Remaining <= 0.0f;
	}

	// --- Doku: kalınlığın izin verdiği kadar enerji soğurulur; fazlası arkadan çıkar ---
	float BleedRate = 0.0f;
	if (Remaining > 0.0f)
	{
		const FEGESurfaceBallistics& Flesh = Ballistics->GetSurface(EGESurface::Flesh);
		const float FleshAbsorbed = FMath::Min(Remaining, RegionSettings.ThicknessCm * Flesh.EnergyLossPerCm / PenetrationFactor);
		const float FleshDamage = FleshAbsorbed * RegionSettings.DamagePerJoule;

		Absorbed += FleshAbsorbed;
		Damage += FleshDamage;
		BleedRate = FleshDamage * RegionSettings.BleedPerDamage;
		if (FMath::FRand() < ArterialChance)
		{
			BleedRate *= ArterialBleedScale;
		}
	}

	FEGEDamageInfo Info;
	Info.Region = Region;
	Info.Damage = Damage;
	Info.EnergyAbsorbed = Absorbed;
	Info.bStoppedByArmor = bStoppedByArmor;
	Info.HitLocation = BulletHit.Hit.ImpactPoint;
	Info.Direction = BulletHit.Direction;
	Info.Instigator = BulletHit.Instigator;
	ApplyRegionDamage(Info, BleedRate);

	return Absorbed;
}

void UEGEHealthComponent::ApplyDamage(const EEGEBodyRegion Region, const float Damage, AActor* Instigator, const FVector& HitLocation, const FVector& Direction, const float BleedScale)
{
	if (VitalState == EEGEVitalState::Dead || Damage <= 0.0f)
	{
		return;
	}

	FEGEDamageInfo Info;
	Info.Region = Region;
	Info.Damage = Damage;
	Info.HitLocation = HitLocation;
	Info.Direction = Direction;
	Info.Instigator = Instigator;
	ApplyRegionDamage(Info, Damage * GetRegionSettings(Region).BleedPerDamage * FMath::Max(BleedScale, 0.0f));
}

void UEGEHealthComponent::ApplyRegionDamage(const FEGEDamageInfo& Info, const float BleedRate)
{
	const int32 Index = ToIndex(Info.Region);
	RegionHealth[Index] = FMath::Max(0.0f, RegionHealth[Index] - Info.Damage);
	bEverDamaged = true;

	if (BleedRate > 0.0f)
	{
		FEGEWound Wound;
		Wound.Region = Info.Region;
		Wound.BleedRate = BleedRate;
		Wounds.Add(Wound);
	}

	Pain = FMath::Clamp(Pain + Info.Damage / PainDamageReference, 0.0f, 1.0f);
	if (Info.Region == EEGEBodyRegion::Head)
	{
		Tinnitus = FMath::Clamp(Tinnitus + TinnitusPerEvent, 0.0f, 1.0f);
	}

	if (CameraMotion != nullptr)
	{
		CameraMotion->AddShock(FMath::Clamp(Info.Damage / ShockDamageReference, 0.0f, 1.0f), Info.HitLocation - Info.Direction);
	}

	// Yapay zekâ "hasar" duyusu: vurulan, nereden vurulduğunu öğrenir.
	AActor* Owner = GetOwner();
	AActor* Instigator = Info.Instigator.Get();
	if (Owner != nullptr)
	{
		const FVector EventLocation = Instigator != nullptr ? Instigator->GetActorLocation() : Info.HitLocation - Info.Direction;
		UAISense_Damage::ReportDamageEvent(this, Owner, Instigator, Info.Damage, EventLocation, Info.HitLocation);
	}

	OnDamaged.Broadcast(Info);
	UpdateVitalState();
}

void UEGEHealthComponent::UpdateVitalState()
{
	if (VitalState == EEGEVitalState::Dead)
	{
		return;
	}

	EEGEVitalState NewState = bEverDamaged ? EEGEVitalState::Wounded : EEGEVitalState::Healthy;

	bool bVitalDestroyed = false;
	bool bDisabled = false;
	for (int32 Index = 0; Index < EGEBodyRegionCount; ++Index)
	{
		const FEGERegionSettings& Settings = GetRegionSettings(static_cast<EEGEBodyRegion>(Index));
		if (RegionHealth[Index] <= 0.0f)
		{
			bVitalDestroyed |= Settings.bVital;

			// Uzuv kaybı öldürmez; karın gibi ölümcül sayılmayan gövde bölgeleri bilinci kapatır.
			bDisabled |= !Settings.bVital && !Settings.bLimb;
		}
	}

	if (bVitalDestroyed || Blood <= DeadBlood)
	{
		NewState = EEGEVitalState::Dead;
	}
	else if (bDisabled || Blood <= IncapacitatedBlood)
	{
		NewState = EEGEVitalState::Incapacitated;
	}

	if (NewState == VitalState)
	{
		return;
	}

	const EEGEVitalState OldState = VitalState;
	VitalState = NewState;

	if (!IsFunctional() && ActiveTreatment != EEGETreatment::None)
	{
		// Bilinç kapanınca yarım kalan tedavi boşa gider; malzeme harcanmaz.
		ActiveTreatment = EEGETreatment::None;
		TreatmentTimeRemaining = 0.0f;
	}

	OnVitalStateChanged.Broadcast(OldState, NewState);
}

// =============================================================================
// Tedavi
// =============================================================================

int32 UEGEHealthComponent::FindWorstOpenWound() const
{
	int32 BestIndex = INDEX_NONE;
	for (int32 Index = 0; Index < Wounds.Num(); ++Index)
	{
		const FEGEWound& Wound = Wounds[Index];
		if (Wound.bBandaged || bTourniquetApplied[ToIndex(Wound.Region)])
		{
			continue;
		}
		if (BestIndex == INDEX_NONE || Wound.BleedRate > Wounds[BestIndex].BleedRate)
		{
			BestIndex = Index;
		}
	}
	return BestIndex;
}

bool UEGEHealthComponent::FindWorstBleedingLimb(EEGEBodyRegion& OutRegion) const
{
	float LimbBleed[EGEBodyRegionCount] = {};
	for (const FEGEWound& Wound : Wounds)
	{
		const int32 Index = ToIndex(Wound.Region);
		if (!Wound.bBandaged && !bTourniquetApplied[Index] && GetRegionSettings(Wound.Region).bLimb)
		{
			LimbBleed[Index] += Wound.BleedRate;
		}
	}

	int32 BestIndex = INDEX_NONE;
	for (int32 Index = 0; Index < EGEBodyRegionCount; ++Index)
	{
		if (LimbBleed[Index] > 0.0f && (BestIndex == INDEX_NONE || LimbBleed[Index] > LimbBleed[BestIndex]))
		{
			BestIndex = Index;
		}
	}

	if (BestIndex == INDEX_NONE)
	{
		return false;
	}
	OutRegion = static_cast<EEGEBodyRegion>(BestIndex);
	return true;
}

bool UEGEHealthComponent::StartTreatment(const EEGETreatment Treatment)
{
	if (!IsFunctional() || ActiveTreatment != EEGETreatment::None)
	{
		return false;
	}

	if (Treatment == EEGETreatment::Bandage)
	{
		const int32 WoundIndex = FindWorstOpenWound();
		if (Bandages <= 0 || WoundIndex == INDEX_NONE)
		{
			return false;
		}
		TreatmentWoundIndex = WoundIndex;
		TreatmentTimeRemaining = BandageTime;
	}
	else if (Treatment == EEGETreatment::Tourniquet)
	{
		EEGEBodyRegion Limb = EEGEBodyRegion::LeftArm;
		if (Tourniquets <= 0 || !FindWorstBleedingLimb(Limb))
		{
			return false;
		}
		TreatmentRegion = Limb;
		TreatmentTimeRemaining = TourniquetTime;
	}
	else
	{
		return false;
	}

	ActiveTreatment = Treatment;
	return true;
}

void UEGEHealthComponent::UpdateTreatment(const float DeltaTime)
{
	if (ActiveTreatment == EEGETreatment::None)
	{
		return;
	}

	TreatmentTimeRemaining -= DeltaTime;
	if (TreatmentTimeRemaining <= 0.0f)
	{
		FinishTreatment();
	}
}

void UEGEHealthComponent::FinishTreatment()
{
	const EEGETreatment Finished = ActiveTreatment;
	ActiveTreatment = EEGETreatment::None;
	TreatmentTimeRemaining = 0.0f;

	if (Finished == EEGETreatment::Bandage)
	{
		if (Wounds.IsValidIndex(TreatmentWoundIndex))
		{
			Wounds[TreatmentWoundIndex].bBandaged = true;
			--Bandages;
		}
	}
	else if (Finished == EEGETreatment::Tourniquet)
	{
		bTourniquetApplied[ToIndex(TreatmentRegion)] = true;
		--Tourniquets;
	}

	OnTreatmentFinished.Broadcast(Finished);
}

// =============================================================================
// Baskılanma ve çınlama
// =============================================================================

void UEGEHealthComponent::HandleBulletFlyby(const FEGEBulletFlyby& Flyby)
{
	if (Flyby.Listener.Get() != GetOwner() || !IsAlive())
	{
		return;
	}

	const float Radius = GetDefault<UEGEBallisticsSettings>()->FlybyRadius;
	const float Closeness = Radius > 0.0f ? FMath::Clamp(1.0f - Flyby.Distance / Radius, 0.0f, 1.0f) : 0.0f;
	const float Amount = SuppressionPerFlyby * Closeness * (Flyby.bSupersonic ? 1.0f : SubsonicSuppressionScale);

	Suppression = FMath::Clamp(Suppression + Amount, 0.0f, 1.0f);
	if (CameraMotion != nullptr)
	{
		CameraMotion->AddTrauma(Amount * SuppressionCameraTrauma);
	}

	if (Flyby.bSupersonic && Flyby.Distance < TinnitusFlybyDistance)
	{
		Tinnitus = FMath::Clamp(Tinnitus + TinnitusPerEvent, 0.0f, 1.0f);
	}
}

void UEGEHealthComponent::HandleNoise(const FEGENoiseEvent& Noise)
{
	const AActor* Owner = GetOwner();
	if (Noise.Type != EEGENoiseType::Gunshot || Owner == nullptr || Noise.Instigator == Owner || !IsAlive() || TinnitusGunshotDistance <= 0.0f)
	{
		return;
	}

	// Başkasının silahı çok yakında patlarsa kulak çınlar; mesafeyle azalır.
	const float Distance = static_cast<float>(FVector::Dist(Noise.Location, Owner->GetActorLocation()));
	if (Distance < TinnitusGunshotDistance)
	{
		Tinnitus = FMath::Clamp(Tinnitus + TinnitusPerEvent * (1.0f - Distance / TinnitusGunshotDistance), 0.0f, 1.0f);
	}
}

// =============================================================================
// Kare güncellemesi
// =============================================================================

void UEGEHealthComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (VitalState != EEGEVitalState::Dead)
	{
		// Kanama: kaybedilen kan geri gelmez.
		const float BleedRate = GetBleedRate();
		if (BleedRate > 0.0f)
		{
			Blood = FMath::Max(0.0f, Blood - BleedRate * DeltaTime);
			UpdateVitalState();
		}

		UpdateTreatment(DeltaTime);

		// Acı azalır ama açık yaralar onu belli bir düzeyin üstünde tutar.
		int32 OpenWounds = 0;
		for (const FEGEWound& Wound : Wounds)
		{
			OpenWounds += (!Wound.bBandaged && !bTourniquetApplied[ToIndex(Wound.Region)]) ? 1 : 0;
		}
		const float PainFloor = FMath::Clamp(static_cast<float>(OpenWounds) * PainPerOpenWound, 0.0f, 1.0f);
		Pain = FMath::Max(PainFloor, Pain - PainDecay * DeltaTime);
	}

	Suppression = FMath::Max(0.0f, Suppression - SuppressionDecay * DeltaTime);
	Tinnitus = FMath::Max(0.0f, Tinnitus - TinnitusDecay * DeltaTime);

	UpdateEffects(DeltaTime);
}

void UEGEHealthComponent::UpdateEffects(const float DeltaTime)
{
	const float BloodLoss = GetBloodLossFactor();
	const float Stress = FMath::Clamp(FMath::Max3(BloodLoss, Pain, Suppression), 0.0f, 1.0f);

	// --- Nabız ---
	HeartRate = IsAlive() ? FMath::Lerp(RestingHeartRate, MaxHeartRate, Stress) : 0.0f;
	HeartPhase = FMath::Fmod(HeartPhase + DeltaTime * HeartRate / SecondsPerMinute * 2.0f * UE_PI, 2.0f * UE_PI);
	const float Pulse = FMath::Pow(FMath::Max(0.0f, FMath::Sin(HeartPhase)), PulseSharpness);

	// --- Görüş: kenarlar kararır, renk solar; her nabız vuruşunda bir an daha daralır ---
	if (Bodycam != nullptr)
	{
		const bool bConscious = IsFunctional();
		const float Tunnel = bConscious
			? FMath::Clamp(BloodLoss * BloodLossTunnel + Pain * PainTunnel + Suppression * SuppressionTunnel + Pulse * PulseTunnel * Stress, 0.0f, 1.0f)
			: 1.0f;
		Bodycam->SetImpairment(Tunnel, bConscious ? BloodLoss : 1.0f);
	}

	// --- Hareket: bacak işlevi ve kan kaybı ---
	if (Movement != nullptr)
	{
		const float LegFunction = FMath::Min(GetLimbFunction(EEGEBodyRegion::LeftLeg), GetLimbFunction(EEGEBodyRegion::RightLeg));
		float SpeedScale = FMath::Lerp(MinLegSpeedScale, 1.0f, LegFunction) * FMath::Lerp(1.0f, BloodLossSpeedScale, BloodLoss);
		if (IsTreating())
		{
			SpeedScale *= TreatmentSpeedScale;
		}
		if (!IsFunctional())
		{
			SpeedScale = 0.0f;
		}

		Movement->SetInjurySpeedScale(SpeedScale);
		Movement->SetSprintBlocked(LegFunction < SprintMinLegFunction || IsTreating() || !IsFunctional());
	}

	// --- Silah: kol işlevi, acı, baskılanma ve kan kaybı nişanı bozar; tedavi sırasında eller doludur ---
	if (Weapon != nullptr)
	{
		const float ArmFunction = FMath::Min(GetLimbFunction(EEGEBodyRegion::LeftArm), GetLimbFunction(EEGEBodyRegion::RightArm));
		Weapon->SetSwayMultiplier(1.0f + (1.0f - ArmFunction) * ArmInjurySway + Pain * PainSway + Suppression * SuppressionSway + BloodLoss * BloodLossSway);
		Weapon->SetHandsBusy(IsTreating() || !IsFunctional());
	}
}
