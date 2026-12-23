// EGE Bodycam - düşman yapay zekâsı.

#include "AI/EGEEnemyController.h"

#include "EGEBodycam.h"
#include "AI/EGEEnemyCharacter.h"
#include "AI/EGEEnemyWeaponComponent.h"
#include "Character/EGECharacter.h"
#include "Core/EGECollision.h"
#include "Core/EGENoiseSubsystem.h"
#include "Environment/EGEAmbienceActor.h"
#include "Environment/EGELightFixture.h"
#include "Health/EGEHealthComponent.h"
#include "Interaction/EGEDoor.h"
#include "Movement/EGECharacterMovementComponent.h"
#include "Weapons/EGEWeaponComponent.h"
#include "Weapons/EGEWeaponData.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"

namespace
{
	// Karar aralığı her seferinde bu oranda rastgele oynar; düşmanlar aynı karede karar vermez.
	constexpr float DecisionJitter = 0.25f;

	// Bu hızın üstünde "hareket halinde" sayılır (cm/sn): nişan hatası büyür.
	constexpr float MovingSpeedThreshold = 60.0f;

	// Varış denetiminde kabul yarıçapının çarpanı.
	constexpr float ArrivalToleranceScale = 1.6f;

	// Siperde sayılmak için siper noktasına en çok bu kadar uzak olunabilir (cm).
	constexpr float InCoverDistance = 140.0f;

	// AI kapıyı bu açıdan az açıksa iter (derece).
	constexpr float DoorPassableAngle = 60.0f;

	bool IsPassive(const EEGEEnemyState State)
	{
		return State == EEGEEnemyState::Surrendered || State == EEGEEnemyState::Arrested || State == EEGEEnemyState::Down;
	}
}

AEGEEnemyController::AEGEEnemyController()
{
	PrimaryActorTick.bCanEverTick = true;

	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SetPerceptionComponent(*Perception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	DamageConfig = CreateDefaultSubobject<UAISenseConfig_Damage>(TEXT("DamageConfig"));

	// Takım arayüzü kullanılmadığı için herkes "tarafsız"dır; kim olduğuna algı işleyicisinde bakılır.
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;
}

void AEGEEnemyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	Enemy = Cast<AEGEEnemyCharacter>(InPawn);
	if (Enemy == nullptr)
	{
		return;
	}

	HomeLocation = Enemy->GetActorLocation();
	bPreferRightFlank = FMath::RandBool();

	// Algı ayarları özelliklerden okunur; alt sınıflar ve örnekler kendi değerleriyle çalışır.
	SightConfig->SightRadius = SightRadius;
	SightConfig->LoseSightRadius = LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = PeripheralVisionAngle;
	HearingConfig->HearingRange = HearingRange;
	Perception->ConfigureSense(*SightConfig);
	Perception->ConfigureSense(*HearingConfig);
	Perception->ConfigureSense(*DamageConfig);
	Perception->SetDominantSense(SightConfig->GetSenseImplementation());
	Perception->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AEGEEnemyController::HandlePerception);

	Enemy->GetHealth()->OnDamaged.AddUObject(this, &AEGEEnemyController::HandleDamaged);
	Enemy->GetHealth()->OnVitalStateChanged.AddUObject(this, &AEGEEnemyController::HandleVitalStateChanged);
}

void AEGEEnemyController::OnUnPossess()
{
	if (Enemy != nullptr)
	{
		Enemy->GetHealth()->OnDamaged.RemoveAll(this);
		Enemy->GetHealth()->OnVitalStateChanged.RemoveAll(this);
	}
	Enemy = nullptr;

	Super::OnUnPossess();
}

// =============================================================================
// Yardımcılar
// =============================================================================

FVector AEGEEnemyController::GetChestLocation() const
{
	return Enemy->GetActorLocation() + FVector(0.0, 0.0, Tactical.ChestHeight - Enemy->GetSimpleCollisionHalfHeight());
}

FVector AEGEEnemyController::GetTargetAimLocation() const
{
	const AActor* TargetActor = Target.Get();
	if (TargetActor == nullptr)
	{
		return LastKnownLocation + FVector(0.0, 0.0, AimHeight);
	}
	return TargetActor->GetActorLocation() + FVector(0.0, 0.0, AimHeight - TargetActor->GetSimpleCollisionHalfHeight());
}

bool AEGEEnemyController::CanSeeTarget() const
{
	const AActor* TargetActor = Target.Get();
	if (TargetActor == nullptr || FVector::Dist(TargetActor->GetActorLocation(), Enemy->GetActorLocation()) > LoseSightRadius)
	{
		return false;
	}
	return IsIlluminated(TargetActor)
		&& EGETacticalQuery::HasLineOfSight(GetWorld(), GetChestLocation(), TargetActor->GetActorLocation(), Enemy, TargetActor);
}

bool AEGEEnemyController::IsIlluminated(const AActor* TargetActor) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || TargetActor == nullptr)
	{
		return false;
	}

	const FVector TargetLocation = TargetActor->GetActorLocation();
	const float Distance = static_cast<float>(FVector::Dist(TargetLocation, Enemy->GetActorLocation()));
	if (Distance < DarkSightDistance)
	{
		return true;
	}

	// Feneri yanan ya da az önce ateş eden hedef kendi yerini belli eder.
	const UEGEWeaponComponent* TargetWeapon = TargetActor->FindComponentByClass<UEGEWeaponComponent>();
	if (TargetWeapon != nullptr && (TargetWeapon->IsFlashlightOn() || TargetWeapon->GetTimeSinceShot() < MuzzleFlashMemory))
	{
		return true;
	}

	// Açık havada: gündüz haritasında her zaman, gece haritasında ay ışığının yettiği mesafeye kadar görünür.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEEnemyCeilingProbe), false, TargetActor);
	FHitResult Ceiling;
	if (!World->LineTraceSingleByChannel(Ceiling, TargetLocation, TargetLocation + FVector(0.0, 0.0, CeilingProbeHeight), ECC_Visibility, Params))
	{
		const TActorIterator<AEGEAmbienceActor> Ambience(World);
		return !Ambience || Distance < Ambience->OutdoorSightDistance;
	}

	// İç mekânda: yanan bir lambanın ışığı hedefe ulaşıyorsa görünür.
	for (TActorIterator<AEGELightFixture> It(World); It; ++It)
	{
		const AEGELightFixture* Fixture = *It;
		if (!Fixture->IsLit())
		{
			continue;
		}

		const FVector LightLocation = Fixture->GetActorLocation() - FVector(0.0, 0.0, Fixture->LightDrop);
		if (FVector::Dist(LightLocation, TargetLocation) < Fixture->AttenuationRadius * LightVisibilityScale
			&& EGETacticalQuery::HasLineOfSight(World, LightLocation, TargetLocation, Fixture, TargetActor))
		{
			return true;
		}
	}
	return false;
}

bool AEGEEnemyController::IsAllyEngaging() const
{
	for (TActorIterator<AEGEEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const AEGEEnemyController* Other = *It != Enemy ? It->GetEnemyController() : nullptr;
		if (Other != nullptr && Other->State == EEGEEnemyState::Combat && Other->bTargetVisible)
		{
			return true;
		}
	}
	return false;
}

int32 AEGEEnemyController::CountDownedAllies() const
{
	int32 Count = 0;
	for (TActorIterator<AEGEEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (*It != Enemy && !It->GetHealth()->IsFunctional() && FVector::Dist(It->GetActorLocation(), Enemy->GetActorLocation()) < SightRadius)
		{
			++Count;
		}
	}
	return Count;
}

float AEGEEnemyController::GetAimErrorScale() const
{
	const UEGEHealthComponent* Health = Enemy->GetHealth();
	float Scale = 1.0f + Health->GetSuppression() * SuppressionErrorScale + Health->GetPain() * PainErrorScale;
	if (Enemy->GetVelocity().Size2D() > MovingSpeedThreshold)
	{
		Scale *= MovingErrorScale;
	}
	return Scale;
}

bool AEGEEnemyController::NavigateTo(const FVector& Location, const bool bSprint)
{
	if (UEGECharacterMovementComponent* Movement = Enemy->GetEGEMovement())
	{
		Movement->SetWantsSprint(bSprint);
	}
	if (bSprint)
	{
		// Koşarken gövde gidilen yöne bakar; hedefe bakarak yana koşulmaz.
		ClearFocus(EAIFocusPriority::Gameplay);
	}

	MoveGoal = Location;
	return MoveToLocation(Location, AcceptanceRadius) != EPathFollowingRequestResult::Failed;
}

bool AEGEEnemyController::HasArrived() const
{
	return GetMoveStatus() == EPathFollowingStatus::Idle
		|| FVector::Dist2D(Enemy->GetActorLocation(), MoveGoal) < AcceptanceRadius * ArrivalToleranceScale;
}

void AEGEEnemyController::RememberLocation(const FVector& Location)
{
	LastKnownLocation = Location;
	bHasLastKnownLocation = true;
}

void AEGEEnemyController::Say(const EEGECallout Callout)
{
	const UWorld* World = GetWorld();
	if (World == nullptr || World->GetTimeSeconds() - LastCalloutTime < CalloutCooldown)
	{
		return;
	}
	LastCalloutTime = World->GetTimeSeconds();

	// Bağırma bir gürültüdür: oyuncu duyar (ses sistemi), arkadaşlar duyup bilgiyi paylaşır.
	UEGENoiseSubsystem::Report(this, EEGENoiseType::Voice, Enemy->GetActorLocation(), CalloutLoudness, CalloutRange, Enemy);
	OnCallout.Broadcast(Callout);
	UE_LOG(LogEGE, Verbose, TEXT("[AI] %s callout %d"), *Enemy->GetName(), static_cast<int32>(Callout));
}

void AEGEEnemyController::SetCombatAction(const EEGECombatAction NewAction)
{
	CombatAction = NewAction;
}

void AEGEEnemyController::SetState(const EEGEEnemyState NewState)
{
	if (State == NewState)
	{
		return;
	}

	State = NewState;
	TimeInState = 0.0f;
	HoldTimer = 0.0f;

	if (State == EEGEEnemyState::Combat)
	{
		SetCombatAction(EEGECombatAction::Engage);
		DecisionTimer = 0.0f;
		MoraleTimer = MoraleInterval;
	}
	else
	{
		Enemy->GetEnemyWeapon()->StopFiring();
	}

	if (IsPassive(State))
	{
		StopMovement();
		ClearFocus(EAIFocusPriority::Gameplay);
		if (UEGECharacterMovementComponent* Movement = Enemy->GetEGEMovement())
		{
			Movement->SetWantsSprint(false);
		}
	}

	OnStateChanged.Broadcast(State);
}

void AEGEEnemyController::AcquireTarget(AActor* NewTarget, const FVector& Location)
{
	if (IsPassive(State) || State == EEGEEnemyState::FakeSurrender || NewTarget == nullptr)
	{
		return;
	}

	const bool bNewContact = Target.Get() != NewTarget || State != EEGEEnemyState::Combat;
	Target = NewTarget;
	RememberLocation(Location);
	TimeSinceTargetSeen = 0.0f;

	if (bNewContact)
	{
		TimeSinceTargetAcquired = 0.0f;
		SetState(EEGEEnemyState::Combat);
		Say(EEGECallout::Contact);
	}
}

void AEGEEnemyController::InvestigateLocation(const FVector& Location, const bool bUrgent)
{
	if (Enemy == nullptr || IsPassive(State) || State == EEGEEnemyState::FakeSurrender || State == EEGEEnemyState::Combat)
	{
		return;
	}

	RememberLocation(Location);
	SetState(EEGEEnemyState::Investigate);
	HoldTimer = 0.0f;

	if (UEGECharacterMovementComponent* Movement = Enemy->GetEGEMovement())
	{
		// Acil değilse sessizce yaklaşır.
		Movement->SetWantsSlowWalk(!bUrgent);
	}
	NavigateTo(Location, false);
	SetFocalPoint(Location + FVector(0.0, 0.0, AimHeight));

	if (bUrgent)
	{
		Say(EEGECallout::TakingFire);
	}
}

bool AEGEEnemyController::TryArrest(AActor* Arrester)
{
	if (State != EEGEEnemyState::Surrendered && State != EEGEEnemyState::FakeSurrender)
	{
		return false;
	}

	// Sahte teslim, silahını çekemeden yakalanırsa gerçek tutuklamaya döner.
	SetState(EEGEEnemyState::Arrested);
	return true;
}

void AEGEEnemyController::Surrender()
{
	Enemy->GetEnemyWeapon()->StopFiring();
	Enemy->SetWeaponVisible(false);
	Say(EEGECallout::Surrender);

	if (FMath::FRand() < FakeSurrenderChance)
	{
		FakeSurrenderTimer = FMath::FRandRange(FakeSurrenderDelayMin, FMath::Max(FakeSurrenderDelayMin, FakeSurrenderDelayMax));
		SetState(EEGEEnemyState::FakeSurrender);
		StopMovement();
		return;
	}

	SetState(EEGEEnemyState::Surrendered);
}

// =============================================================================
// Algı
// =============================================================================

void AEGEEnemyController::HandlePerception(AActor* Actor, const FAIStimulus Stimulus)
{
	if (Enemy == nullptr || Actor == nullptr || Actor == Enemy || IsPassive(State) || State == EEGEEnemyState::FakeSurrender)
	{
		return;
	}

	// --- Görme ---
	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{
		const AEGECharacter* Player = Cast<AEGECharacter>(Actor);
		if (Player == nullptr)
		{
			return;
		}

		if (Stimulus.WasSuccessfullySensed() && Player->GetHealth()->IsFunctional() && IsIlluminated(Player))
		{
			bTargetVisible = true;
			AcquireTarget(Actor, Actor->GetActorLocation());
		}
		else if (Target.Get() == Actor)
		{
			bTargetVisible = false;
			RememberLocation(Stimulus.StimulusLocation);
		}
		return;
	}

	// --- İşitme ---
	if (Stimulus.Type != UAISense::GetSenseID<UAISense_Hearing>() || !Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	const FName Tag = Stimulus.Tag;
	const AEGEEnemyCharacter* Ally = Cast<AEGEEnemyCharacter>(Actor);

	if (Ally != nullptr)
	{
		// Arkadaşın bağırması: bildiğini bana da öğretir.
		const AEGEEnemyController* AllyController = Ally->GetEnemyController();
		if (Tag == UEGENoiseSubsystem::GetNoiseTag(EEGENoiseType::Voice) && AllyController != nullptr && AllyController->HasTargetKnowledge())
		{
			if (AllyController->GetTarget() != nullptr && Target.Get() == nullptr)
			{
				bTargetVisible = false;
				AcquireTarget(AllyController->GetTarget(), AllyController->GetLastKnownLocation());
			}
			else if (State != EEGEEnemyState::Combat)
			{
				InvestigateLocation(AllyController->GetLastKnownLocation(), true);
			}
		}
		else if (Tag == UEGENoiseSubsystem::GetNoiseTag(EEGENoiseType::Gunshot))
		{
			InvestigateLocation(Stimulus.StimulusLocation, true);
		}
		return;
	}

	if (Target.Get() != nullptr)
	{
		// Çatışırken hedefi göremiyorsa sesinden yerini günceller.
		if (!bTargetVisible && Actor == Target.Get())
		{
			RememberLocation(Stimulus.StimulusLocation);
		}
		return;
	}

	const bool bLoud = Tag == UEGENoiseSubsystem::GetNoiseTag(EEGENoiseType::Gunshot)
		|| Tag == UEGENoiseSubsystem::GetNoiseTag(EEGENoiseType::BulletImpact)
		|| Tag == UEGENoiseSubsystem::GetNoiseTag(EEGENoiseType::DoorBreach);
	InvestigateLocation(Stimulus.StimulusLocation, bLoud);
}

void AEGEEnemyController::HandleDamaged(const FEGEDamageInfo& Info)
{
	if (Enemy == nullptr || IsPassive(State))
	{
		return;
	}

	if (State == EEGEEnemyState::FakeSurrender)
	{
		// Vurulan sahte teslim oyunu bırakır.
		Enemy->SetWeaponVisible(true);
		State = EEGEEnemyState::Idle;
	}

	AActor* Attacker = Info.Instigator.Get();
	if (Cast<AEGECharacter>(Attacker) != nullptr)
	{
		AcquireTarget(Attacker, Attacker->GetActorLocation());
	}
	else if (State != EEGEEnemyState::Combat)
	{
		InvestigateLocation(Info.HitLocation - Info.Direction * Tactical.MaxRadius, true);
	}

	// Vurulan düşman ilk fırsatta sipere girer.
	bHasCover = false;
	DecisionTimer = 0.0f;
	Say(EEGECallout::TakingFire);
}

void AEGEEnemyController::HandleVitalStateChanged(const EEGEVitalState OldState, const EEGEVitalState NewState)
{
	if (NewState == EEGEVitalState::Incapacitated || NewState == EEGEVitalState::Dead)
	{
		SetState(EEGEEnemyState::Down);
	}
}

void AEGEEnemyController::TickSenses()
{
	const UWorld* World = GetWorld();

	// --- Hedef takibi: algı sistemi ilk teması verir; görüş hattı burada her aralıkta yeniden sınanır ---
	if (AActor* TargetActor = Target.Get())
	{
		const AEGECharacter* Player = Cast<AEGECharacter>(TargetActor);
		if (Player != nullptr && !Player->GetHealth()->IsFunctional())
		{
			// Hedef yere yığıldı: çatışma biter.
			Target = nullptr;
			bTargetVisible = false;
			bHasLastKnownLocation = false;
			SetState(EEGEEnemyState::Idle);
			NavigateTo(HomeLocation, false);
			return;
		}

		bTargetVisible = CanSeeTarget();
		if (bTargetVisible)
		{
			RememberLocation(TargetActor->GetActorLocation());
			TimeSinceTargetSeen = 0.0f;
		}
		return;
	}

	// --- Görme yoklaması: algı sistemi yalnızca değişimde haber verir. Karanlıkta fark edilmeyen oyuncu,
	//     sonradan aydınlığa çıkarsa ya da fenerini yakarsa burada yakalanır. ---
	const APlayerController* PlayerController = World->GetFirstPlayerController();
	AEGECharacter* Player = PlayerController != nullptr ? Cast<AEGECharacter>(PlayerController->GetPawn()) : nullptr;
	if (Player != nullptr && Player->GetHealth()->IsFunctional())
	{
		const FVector ToPlayer = Player->GetActorLocation() - Enemy->GetActorLocation();
		const bool bInCone = FVector::DotProduct(ToPlayer.GetSafeNormal(), Enemy->GetActorForwardVector()) > FMath::Cos(FMath::DegreesToRadians(PeripheralVisionAngle));
		if (ToPlayer.Size() < SightRadius && bInCone && IsIlluminated(Player)
			&& EGETacticalQuery::HasLineOfSight(World, GetChestLocation(), Player->GetActorLocation(), Enemy, Player))
		{
			bTargetVisible = true;
			AcquireTarget(Player, Player->GetActorLocation());
			return;
		}
	}

	if (State != EEGEEnemyState::Idle && State != EEGEEnemyState::Investigate)
	{
		return;
	}

	// --- Fener: oyuncunun feneri üstüme düşüyorsa ışığın geldiği yere bakarım ---
	const UEGEWeaponComponent* PlayerWeapon = Player != nullptr ? Player->GetWeapon() : nullptr;
	if (PlayerWeapon != nullptr && PlayerWeapon->IsFlashlightOn())
	{
		const UEGEWeaponData& WeaponData = PlayerWeapon->GetData();
		const FTransform Muzzle = PlayerWeapon->GetMuzzleTransform();
		const FVector ToMe = GetChestLocation() - Muzzle.GetLocation();
		const float Distance = static_cast<float>(ToMe.Size());
		const float CosAngle = static_cast<float>(FVector::DotProduct(ToMe.GetSafeNormal(), Muzzle.GetUnitAxis(EAxis::X)));

		if (Distance < WeaponData.FlashlightRange
			&& CosAngle > FMath::Cos(FMath::DegreesToRadians(WeaponData.FlashlightOuterCone))
			&& EGETacticalQuery::HasLineOfSight(World, Muzzle.GetLocation(), GetChestLocation(), Player, Enemy))
		{
			InvestigateLocation(Player->GetActorLocation(), true);
			return;
		}
	}

	// --- Yerde yatan arkadaş: görüş konisinin içindeyse alarma geçerim ---
	const FVector Forward = Enemy->GetActorForwardVector();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(PeripheralVisionAngle));
	for (TActorIterator<AEGEEnemyCharacter> It(World); It; ++It)
	{
		const AEGEEnemyCharacter* Other = *It;
		if (Other == Enemy || Other->GetHealth()->IsFunctional())
		{
			continue;
		}

		const FVector ToBody = Other->GetActorLocation() - Enemy->GetActorLocation();
		if (ToBody.Size() > BodyNoticeDistance || FVector::DotProduct(ToBody.GetSafeNormal(), Forward) < MinDot)
		{
			continue;
		}
		if (FVector::Dist(LastKnownLocation, Other->GetActorLocation()) < AcceptanceRadius * ArrivalToleranceScale && bHasLastKnownLocation)
		{
			// Bu cesede zaten bakıldı.
			continue;
		}
		if (EGETacticalQuery::HasLineOfSight(World, GetChestLocation(), Other->GetActorLocation(), Enemy, Other))
		{
			Say(EEGECallout::ManDown);
			InvestigateLocation(Other->GetActorLocation(), true);
			return;
		}
	}
}

// =============================================================================
// Durumlar
// =============================================================================

void AEGEEnemyController::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Enemy == nullptr || State == EEGEEnemyState::Down || State == EEGEEnemyState::Arrested || State == EEGEEnemyState::Surrendered)
	{
		return;
	}

	TimeInState += DeltaSeconds;

	if (State == EEGEEnemyState::FakeSurrender)
	{
		TickFakeSurrender(DeltaSeconds);
		return;
	}

	SenseTimer -= DeltaSeconds;
	if (SenseTimer <= 0.0f)
	{
		SenseTimer = SenseInterval;
		TickSenses();
	}

	TickDoors(DeltaSeconds);

	switch (State)
	{
	case EEGEEnemyState::Investigate:
		TickInvestigate(DeltaSeconds);
		break;
	case EEGEEnemyState::Combat:
		TickCombat(DeltaSeconds);
		break;
	case EEGEEnemyState::Search:
		TickSearch(DeltaSeconds);
		break;
	default:
		break;
	}
}

void AEGEEnemyController::TickInvestigate(const float DeltaSeconds)
{
	if (!HasArrived())
	{
		return;
	}

	// Vardı: bir süre açıyı tutar, sonra yerine döner.
	HoldTimer += DeltaSeconds;
	if (HoldTimer >= InvestigateHoldTime)
	{
		if (UEGECharacterMovementComponent* Movement = Enemy->GetEGEMovement())
		{
			Movement->SetWantsSlowWalk(false);
		}
		ClearFocus(EAIFocusPriority::Gameplay);
		SetState(EEGEEnemyState::Idle);
		NavigateTo(HomeLocation, false);
	}
}

void AEGEEnemyController::TickFakeSurrender(const float DeltaSeconds)
{
	FakeSurrenderTimer -= DeltaSeconds;
	if (FakeSurrenderTimer > 0.0f)
	{
		return;
	}

	// Silahını çeker ve doğrudan ateşe başlar.
	Enemy->SetWeaponVisible(true);
	State = EEGEEnemyState::Idle;
	SetState(EEGEEnemyState::Combat);
	TimeSinceTargetAcquired = ReactionTime;
	bTargetVisible = CanSeeTarget();
}

void AEGEEnemyController::TickSearch(const float DeltaSeconds)
{
	if (bTargetVisible)
	{
		SetState(EEGEEnemyState::Combat);
		return;
	}

	if (TimeInState > SearchDuration)
	{
		Target = nullptr;
		bHasLastKnownLocation = false;
		SetState(EEGEEnemyState::Idle);
		NavigateTo(HomeLocation, false);
		return;
	}

	if (HasArrived())
	{
		// Son bilinen yerin çevresinde rastgele bir noktaya bakar.
		FNavLocation Next;
		const UNavigationSystemV1* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
		if (Navigation != nullptr && Navigation->GetRandomReachablePointInRadius(LastKnownLocation, SearchRadius, Next))
		{
			NavigateTo(Next.Location, false);
		}
	}
}

void AEGEEnemyController::TickCombat(const float DeltaSeconds)
{
	TimeSinceTargetSeen += DeltaSeconds;
	TimeSinceTargetAcquired += DeltaSeconds;

	const bool bRelocating = (CombatAction == EEGECombatAction::TakeCover || CombatAction == EEGECombatAction::Flank) && !HasArrived();
	if (!bRelocating)
	{
		if (CombatAction == EEGECombatAction::TakeCover)
		{
			SetCombatAction(EEGECombatAction::HoldCover);
		}
		else if (CombatAction == EEGECombatAction::Flank)
		{
			SetCombatAction(EEGECombatAction::Engage);
		}

		// Yer değiştirmiyorken hedefe (göremiyorsa son bilinen yere) bakar.
		if (UEGECharacterMovementComponent* Movement = Enemy->GetEGEMovement())
		{
			Movement->SetWantsSprint(false);
		}
		SetFocalPoint(bTargetVisible ? GetTargetAimLocation() : LastKnownLocation + FVector(0.0, 0.0, AimHeight));
	}

	DecisionTimer -= DeltaSeconds;
	if (DecisionTimer <= 0.0f)
	{
		DecisionTimer = DecisionInterval * (1.0f + FMath::FRandRange(-DecisionJitter, DecisionJitter));
		DecideCombatAction();
	}

	MoraleTimer -= DeltaSeconds;
	if (MoraleTimer <= 0.0f)
	{
		MoraleTimer = MoraleInterval;
		UpdateMorale();
	}

	if (State != EEGEEnemyState::Combat)
	{
		return;
	}

	UpdateFire();

	if (!bTargetVisible && TimeSinceTargetSeen > SearchDelay && !bRelocating)
	{
		SetState(EEGEEnemyState::Search);
		Say(EEGECallout::Searching);
		NavigateTo(LastKnownLocation, false);
	}
}

void AEGEEnemyController::DecideCombatAction()
{
	const UWorld* World = GetWorld();
	const AActor* TargetActor = Target.Get();
	UEGEEnemyWeaponComponent* Weapon = Enemy->GetEnemyWeapon();
	const UEGEHealthComponent* Health = Enemy->GetHealth();

	if ((CombatAction == EEGECombatAction::TakeCover || CombatAction == EEGECombatAction::Flank) && !HasArrived())
	{
		return;
	}

	const FVector ThreatLocation = bTargetVisible && TargetActor != nullptr ? TargetActor->GetActorLocation() : LastKnownLocation;
	const bool bInCover = bHasCover && FVector::Dist2D(Enemy->GetActorLocation(), CoverLocation) < InCoverDistance;
	const bool bWeaponDown = Weapon->IsReloading() || Weapon->IsEmpty();
	const bool bWantsCover = bWeaponDown || Health->GetSuppression() > SuppressionCoverThreshold || !bHasCover;

	if (bWeaponDown && !Weapon->IsReloading())
	{
		Weapon->StartReload();
		Say(EEGECallout::Reloading);
	}

	if (bTargetVisible)
	{
		// Açıktayken: baskı altındaysa ya da şansına göre sipere gider.
		if (!bInCover && (bWantsCover && FMath::FRand() < FMath::Max(CoverSeekChance, bWeaponDown ? 1.0f : 0.0f)))
		{
			FVector Cover;
			if (EGETacticalQuery::FindCover(World, Enemy, TargetActor, ThreatLocation, Tactical, Cover))
			{
				CoverLocation = Cover;
				bHasCover = true;
				SetCombatAction(EEGECombatAction::TakeCover);
				NavigateTo(Cover, true);
				return;
			}
		}

		// Bir arkadaşı hedefi oyalarken yandan dolanır.
		if (!bWeaponDown && IsAllyEngaging() && FMath::FRand() < FlankChance)
		{
			FVector Flank;
			if (EGETacticalQuery::FindFlankPoint(World, Enemy->GetActorLocation(), ThreatLocation, bPreferRightFlank, Tactical, Flank))
			{
				bHasCover = false;
				SetCombatAction(EEGECombatAction::Flank);
				Say(EEGECallout::Flanking);
				NavigateTo(Flank, true);
				return;
			}
		}

		SetCombatAction(bInCover ? EEGECombatAction::HoldCover : EEGECombatAction::Engage);
		return;
	}

	// Hedef görünmüyor.
	if (bInCover)
	{
		SetCombatAction(EEGECombatAction::HoldCover);

		// Siperin kenarından bakmaya çıkar; çıkmıyorsa aynı kenardan kör ateş açabilir.
		FVector Peek;
		bCanBlindFire = EGETacticalQuery::FindPeekPoint(World, Enemy, TargetActor, Enemy->GetActorLocation(), ThreatLocation, Tactical, Peek);
		if (bCanBlindFire)
		{
			BlindFireOffset = Peek - Enemy->GetActorLocation();
			BlindFireOffset.Z = 0.0;

			if (!bWeaponDown && Health->GetSuppression() <= SuppressionCoverThreshold && FMath::FRand() < PeekChance)
			{
				SetCombatAction(EEGECombatAction::Engage);
				NavigateTo(Peek, false);
			}
		}
		return;
	}

	bCanBlindFire = false;
	if (bWantsCover)
	{
		FVector Cover;
		if (EGETacticalQuery::FindCover(World, Enemy, TargetActor, ThreatLocation, Tactical, Cover))
		{
			CoverLocation = Cover;
			bHasCover = true;
			SetCombatAction(EEGECombatAction::TakeCover);
			NavigateTo(Cover, true);
		}
	}
}

void AEGEEnemyController::UpdateMorale()
{
	const UEGEHealthComponent* Health = Enemy->GetHealth();
	const UEGEEnemyWeaponComponent* Weapon = Enemy->GetEnemyWeapon();

	float Chance = Health->GetPain() * SurrenderPerPain
		+ Health->GetSuppression() * SurrenderPerSuppression
		+ static_cast<float>(CountDownedAllies()) * SurrenderPerDownedAlly;

	if (Weapon->IsEmpty() || Weapon->IsReloading())
	{
		Chance += SurrenderWhenEmpty;
	}

	// Yakın mesafeden silah doğrultulmuşsa teslim olmaya daha yatkındır.
	const AEGECharacter* Player = Cast<AEGECharacter>(Target.Get());
	if (Player != nullptr && bTargetVisible && FVector::Dist(Player->GetActorLocation(), Enemy->GetActorLocation()) < GunpointDistance)
	{
		const UEGEWeaponComponent* PlayerWeapon = Player->GetWeapon();
		if (PlayerWeapon != nullptr && PlayerWeapon->GetStance() != EEGEWeaponStance::LowReady)
		{
			Chance += SurrenderAtGunpoint;
		}
	}

	if (FMath::FRand() < Chance)
	{
		Surrender();
	}
}

void AEGEEnemyController::UpdateFire()
{
	UEGEEnemyWeaponComponent* Weapon = Enemy->GetEnemyWeapon();
	const bool bRelocating = (CombatAction == EEGECombatAction::TakeCover || CombatAction == EEGECombatAction::Flank) && !HasArrived();

	if (Weapon->IsReloading() || bRelocating || TimeSinceTargetAcquired < ReactionTime)
	{
		Weapon->StopFiring();
		return;
	}

	if (bTargetVisible)
	{
		Weapon->FireAt(GetTargetAimLocation(), GetAimErrorScale(), FVector::ZeroVector);
	}
	else if (bCanBlindFire && bHasLastKnownLocation && CombatAction == EEGECombatAction::HoldCover && TimeSinceTargetSeen < BlindFireWindow)
	{
		// Kör ateş: gövde siperde kalır, silah kenardan uzatılır.
		Weapon->FireAt(LastKnownLocation + FVector(0.0, 0.0, AimHeight), GetAimErrorScale() * BlindFireErrorScale, BlindFireOffset);
	}
	else
	{
		Weapon->StopFiring();
	}
}

void AEGEEnemyController::TickDoors(const float DeltaSeconds)
{
	DoorTimer -= DeltaSeconds;
	if (DoorTimer > 0.0f || GetMoveStatus() != EPathFollowingStatus::Moving)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const FVector Start = GetChestLocation();
	const FVector End = Start + Enemy->GetActorForwardVector() * DoorProbeDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEEnemyDoorProbe), false, Enemy);
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Start, End, EGECollision::Interaction, Params))
	{
		return;
	}

	AEGEDoor* Door = Cast<AEGEDoor>(Hit.GetActor());
	if (Door == nullptr || FMath::Abs(Door->GetOpenAngle()) > DoorPassableAngle)
	{
		return;
	}

	DoorTimer = DoorInteractInterval;
	if (Door->IsLocked() && Door->IsClosed() && (State == EEGEEnemyState::Combat || State == EEGEEnemyState::Search))
	{
		// Acelesi varsa kilitli kapıyı tekmeler.
		Door->ForceInteract(Enemy);
	}
	else
	{
		Door->PushOpen(Enemy);
	}
}
