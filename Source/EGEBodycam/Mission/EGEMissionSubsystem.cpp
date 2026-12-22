// EGE Bodycam - görev akışı.

#include "Mission/EGEMissionSubsystem.h"

#include "EGEBodycam.h"
#include "AI/EGEEnemyCharacter.h"
#include "AI/EGEEnemyController.h"
#include "Audio/EGEAudioSubsystem.h"
#include "Health/EGEHealthComponent.h"
#include "Mission/EGEHostage.h"
#include "Mission/EGEMissionSettings.h"
#include "Mission/EGEMissionZone.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

TStatId UEGEMissionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEGEMissionSubsystem, STATGROUP_Tickables);
}

bool UEGEMissionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UEGEMissionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Çıkış bölgesi olan harita görev haritasıdır.
	bool bHasExtraction = false;
	for (TActorIterator<AEGEMissionZone> It(&InWorld); It; ++It)
	{
		bHasExtraction |= It->ZoneType == EEGEMissionZoneType::Extraction;
	}

	if (!bHasExtraction)
	{
		UE_LOG(LogEGE, Log, TEXT("[Mission] No extraction zone in this map; mission flow is inactive."));
		return;
	}

	SetPhase(EEGEMissionPhase::Briefing);
}

const APawn* UEGEMissionSubsystem::GetPlayerPawn() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	return PlayerController != nullptr ? PlayerController->GetPawn() : nullptr;
}

bool UEGEMissionSubsystem::IsPlayerInZone(const EEGEMissionZoneType ZoneType, bool& bOutZoneExists) const
{
	bOutZoneExists = false;
	const APawn* Pawn = GetPlayerPawn();
	for (TActorIterator<AEGEMissionZone> It(GetWorld()); It; ++It)
	{
		if (It->ZoneType != ZoneType)
		{
			continue;
		}
		bOutZoneExists = true;
		if (Pawn != nullptr && It->Contains(Pawn->GetActorLocation()))
		{
			return true;
		}
	}
	return false;
}

bool UEGEMissionSubsystem::AreAllHostagesSecured(bool& bOutAnyLost) const
{
	bOutAnyLost = false;
	bool bAllSecured = true;
	for (TActorIterator<AEGEHostage> It(GetWorld()); It; ++It)
	{
		bOutAnyLost |= !It->IsAlive();
		bAllSecured &= It->IsSecured();
	}
	return bAllSecured;
}

void UEGEMissionSubsystem::GetSuspectCounts(int32& OutTotal, int32& OutNeutralized, int32& OutArrested) const
{
	OutTotal = 0;
	OutNeutralized = 0;
	OutArrested = 0;
	for (TActorIterator<AEGEEnemyCharacter> It(GetWorld()); It; ++It)
	{
		++OutTotal;
		if (It->IsNeutralized())
		{
			++OutNeutralized;
		}

		const AEGEEnemyController* EnemyController = It->GetEnemyController();
		if (EnemyController != nullptr && EnemyController->GetState() == EEGEEnemyState::Arrested)
		{
			++OutArrested;
		}
	}
}

bool UEGEMissionSubsystem::GetCaption(FString& OutText) const
{
	if (CaptionTimeRemaining <= 0.0f || !GetDefault<UEGEMissionSettings>()->bShowCaptions)
	{
		return false;
	}
	OutText = CaptionText;
	return true;
}

void UEGEMissionSubsystem::ShowCaption(const FString& Text)
{
	const UEGEMissionSettings* Settings = GetDefault<UEGEMissionSettings>();
	CaptionText = Text;
	CaptionTimeRemaining = Settings->CaptionDuration;

	// Altyazı, telsizden gelen konuşmanın yerini tutar; cızırtısı her zaman duyulur.
	if (UEGEAudioSubsystem* Audio = GetWorld() != nullptr ? GetWorld()->GetSubsystem<UEGEAudioSubsystem>() : nullptr)
	{
		Audio->Play2D(EEGESound::RadioSquelch, Settings->RadioVolume);
	}
	UE_LOG(LogEGE, Log, TEXT("[Mission] %s"), *Text);
}

void UEGEMissionSubsystem::SetPhase(const EEGEMissionPhase NewPhase)
{
	if (Phase == NewPhase)
	{
		return;
	}

	Phase = NewPhase;
	TimeInPhase = 0.0f;

	const UEGEMissionSettings* Settings = GetDefault<UEGEMissionSettings>();
	switch (Phase)
	{
	case EEGEMissionPhase::Briefing:
		ShowCaption(Settings->BriefingText);
		break;
	case EEGEMissionPhase::Entry:
		ShowCaption(Settings->EntryText);
		break;
	case EEGEMissionPhase::Clear:
		ShowCaption(Settings->ClearText);
		break;
	case EEGEMissionPhase::Rescue:
		ShowCaption(Settings->RescueText);
		break;
	case EEGEMissionPhase::Extract:
		ShowCaption(Settings->ExtractText);
		break;
	case EEGEMissionPhase::Complete:
	{
		int32 Total = 0;
		int32 Neutralized = 0;
		int32 Arrested = 0;
		GetSuspectCounts(Total, Neutralized, Arrested);

		const int32 Minutes = FMath::FloorToInt(ElapsedTime / 60.0f);
		const int32 Seconds = FMath::FloorToInt(ElapsedTime) % 60;
		ShowCaption(FString::Printf(TEXT("%s  TIME %02d:%02d  ARRESTS %d  SUSPECTS DOWN %d"), *Settings->CompleteText, Minutes, Seconds, Arrested, Neutralized - Arrested));
		break;
	}
	default:
		break;
	}

	OnPhaseChanged.Broadcast(Phase);
}

void UEGEMissionSubsystem::Fail(const EEGEMissionFailure Reason)
{
	if (Phase == EEGEMissionPhase::Failed || Phase == EEGEMissionPhase::Complete)
	{
		return;
	}

	const UEGEMissionSettings* Settings = GetDefault<UEGEMissionSettings>();
	Failure = Reason;
	SetPhase(EEGEMissionPhase::Failed);
	ShowCaption(Reason == EEGEMissionFailure::OfficerDown ? Settings->OfficerDownText : Settings->HostageLostText);
}

void UEGEMissionSubsystem::Evaluate()
{
	const UEGEMissionSettings* Settings = GetDefault<UEGEMissionSettings>();

	// --- Başarısızlık koşulları her aşamada geçerlidir ---
	const APawn* Pawn = GetPlayerPawn();
	const UEGEHealthComponent* PlayerHealth = Pawn != nullptr ? Pawn->FindComponentByClass<UEGEHealthComponent>() : nullptr;
	if (PlayerHealth != nullptr && !PlayerHealth->IsFunctional())
	{
		Fail(EEGEMissionFailure::OfficerDown);
		return;
	}

	bool bHostageLost = false;
	const bool bHostagesSecured = AreAllHostagesSecured(bHostageLost);
	if (bHostageLost)
	{
		Fail(EEGEMissionFailure::HostageLost);
		return;
	}

	int32 Total = 0;
	int32 Neutralized = 0;
	int32 Arrested = 0;
	GetSuspectCounts(Total, Neutralized, Arrested);
	const bool bSuspectsDone = Neutralized >= Total;

	switch (Phase)
	{
	case EEGEMissionPhase::Briefing:
		if (TimeInPhase >= Settings->BriefingDuration)
		{
			SetPhase(EEGEMissionPhase::Entry);
		}
		break;

	case EEGEMissionPhase::Entry:
	{
		// Giriş bölgesi tanımlı değilse bu aşama hemen geçilir.
		bool bZoneExists = false;
		if (IsPlayerInZone(EEGEMissionZoneType::Entry, bZoneExists) || !bZoneExists)
		{
			SetPhase(EEGEMissionPhase::Clear);
		}
		break;
	}

	case EEGEMissionPhase::Clear:
		if (bHostagesSecured && !bHostageCaptionShown)
		{
			bHostageCaptionShown = true;
			ShowCaption(Settings->HostageSecuredText);
		}
		if (bSuspectsDone)
		{
			SetPhase(bHostagesSecured ? EEGEMissionPhase::Extract : EEGEMissionPhase::Rescue);
		}
		break;

	case EEGEMissionPhase::Rescue:
		if (bHostagesSecured)
		{
			SetPhase(EEGEMissionPhase::Extract);
		}
		break;

	case EEGEMissionPhase::Extract:
	{
		bool bZoneExists = false;
		if (IsPlayerInZone(EEGEMissionZoneType::Extraction, bZoneExists))
		{
			SetPhase(EEGEMissionPhase::Complete);
		}
		break;
	}

	default:
		break;
	}
}

void UEGEMissionSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (Phase == EEGEMissionPhase::Inactive)
	{
		return;
	}

	CaptionTimeRemaining = FMath::Max(0.0f, CaptionTimeRemaining - DeltaTime);
	TimeInPhase += DeltaTime;

	const UEGEMissionSettings* Settings = GetDefault<UEGEMissionSettings>();
	if (Phase == EEGEMissionPhase::Complete || Phase == EEGEMissionPhase::Failed)
	{
		// Görev bitti: bir süre sonra harita baştan yüklenir.
		if (!bRestartRequested && Settings->RestartDelay > 0.0f && TimeInPhase >= Settings->RestartDelay)
		{
			bRestartRequested = true;
			UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
		}
		return;
	}

	ElapsedTime += DeltaTime;

	CheckTimer -= DeltaTime;
	if (CheckTimer <= 0.0f)
	{
		CheckTimer = Settings->CheckInterval;
		Evaluate();
	}
}
