// EGE Bodycam - oyun örneği (GameInstance).

#include "Core/EGEGameInstance.h"

#include "AI/EGEEnemyCharacter.h"
#include "Core/EGEProjectValidation.h"
#include "EGEBodycam.h"
#include "Mission/EGEHostage.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
	const TCHAR* const SmokeDurationSwitch = TEXT("EGESmoke=");
	const TCHAR* const SmokeDirectorySwitch = TEXT("EGESmokeDir=");

	/** Duman testinde alınan ekran görüntüsü sayısı; süreye eşit aralıklarla yayılır. */
	constexpr int32 SmokeShotCount = 3;

	/** Daha kısa bir süre verilirse harita yüklenmeden kapanmasın diye alt sınır (saniye). */
	constexpr float SmokeMinDuration = 5.0f;

	const TCHAR* const SmokeLookSwitch = TEXT("EGESmokeLook=");
	const TCHAR* const SmokeLookHostage = TEXT("Hostage");

	/** Oyuncunun karakterin karşısına taşınmasından önceki bekleme ve ardından görüntüye kadar geçen süre (saniye). */
	constexpr float SmokeLookDelay = 2.0f;
	constexpr float SmokeLookShotDelay = 0.8f;

	/** Oyuncunun karakterin önünde durduğu uzaklık (cm). */
	constexpr float SmokeLookDistance = 300.0f;
}

void UEGEGameInstance::Init()
{
	Super::Init();

	EGEValidation::ValidateProjectConfig();
}

void UEGEGameInstance::OnStart()
{
	Super::OnStart();

	float Duration = 0.0f;
	if (FParse::Value(FCommandLine::Get(), SmokeDurationSwitch, Duration) && Duration > 0.0f)
	{
		BeginSmokeTest(FMath::Max(Duration, SmokeMinDuration));
	}
}

void UEGEGameInstance::BeginSmokeTest(const float DurationSeconds)
{
	if (!FParse::Value(FCommandLine::Get(), SmokeDirectorySwitch, SmokeDirectory) || SmokeDirectory.IsEmpty())
	{
		SmokeDirectory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("EGE"), TEXT("Smoke"));
	}

	// Görüntüler süreye eşit aralıklarla yayılır; sonuncusu kapanıştan bir aralık önce alınır.
	const float Interval = DurationSeconds / static_cast<float>(SmokeShotCount + 1);
	FTimerManager& Timers = GetTimerManager();
	Timers.SetTimer(SmokeShotTimer, this, &UEGEGameInstance::CaptureSmokeShot, Interval, true);
	Timers.SetTimer(SmokeEndTimer, this, &UEGEGameInstance::EndSmokeTest, DurationSeconds, false);

	UE_LOG(LogEGE, Log, TEXT("[Smoke] Running for %.0f s; screenshots go to %s"), DurationSeconds, *SmokeDirectory);

	if (FParse::Value(FCommandLine::Get(), SmokeLookSwitch, SmokeLook) && !SmokeLook.IsEmpty())
	{
		Timers.SetTimer(SmokeLookTimer, this, &UEGEGameInstance::MoveToSmokeSubject, SmokeLookDelay, false);
	}
}

void UEGEGameInstance::MoveToSmokeSubject()
{
	UWorld* World = GetWorld();
	APlayerController* Player = GetFirstLocalPlayerController(World);
	APawn* Pawn = Player != nullptr ? Player->GetPawn() : nullptr;
	if (World == nullptr || Pawn == nullptr)
	{
		return;
	}

	AActor* Subject = nullptr;
	if (SmokeLook.Equals(SmokeLookHostage, ESearchCase::IgnoreCase))
	{
		for (TActorIterator<AEGEHostage> It(World); It; ++It)
		{
			Subject = *It;
			break;
		}
	}
	else
	{
		for (TActorIterator<AEGEEnemyCharacter> It(World); It; ++It)
		{
			Subject = *It;
			break;
		}
	}
	if (Subject == nullptr)
	{
		UE_LOG(LogEGE, Warning, TEXT("[Smoke] No '%s' to look at."), *SmokeLook);
		return;
	}

	// Karakterin tam önüne geç ve ona dön.
	const FVector Front = Subject->GetActorLocation() + Subject->GetActorForwardVector() * SmokeLookDistance;
	const FRotator Facing = (Subject->GetActorLocation() - Front).Rotation();
	Pawn->SetActorLocation(Front, false, nullptr, ETeleportType::TeleportPhysics);
	Player->SetControlRotation(FRotator(0.0, Facing.Yaw, 0.0));
	UE_LOG(LogEGE, Log, TEXT("[Smoke] Player moved in front of %s."), *Subject->GetName());

	GetTimerManager().SetTimer(SmokeLookShotTimer, this, &UEGEGameInstance::CaptureSmokeLookShot, SmokeLookShotDelay, false);
}

void UEGEGameInstance::CaptureSmokeLookShot()
{
	const FString File = FPaths::Combine(SmokeDirectory, TEXT("smoke_look.png"));
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogEGE, Log, TEXT("[Smoke] Look screenshot requested: %s"), *File);
}

void UEGEGameInstance::CaptureSmokeShot()
{
	if (SmokeShotIndex >= SmokeShotCount)
	{
		GetTimerManager().ClearTimer(SmokeShotTimer);
		return;
	}

	++SmokeShotIndex;
	const FString File = FPaths::Combine(SmokeDirectory, FString::Printf(TEXT("smoke_%d.png"), SmokeShotIndex));
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogEGE, Log, TEXT("[Smoke] Screenshot %d requested: %s"), SmokeShotIndex, *File);
}

void UEGEGameInstance::EndSmokeTest()
{
	UE_LOG(LogEGE, Log, TEXT("[Smoke] Done; requesting exit."));
	FPlatformMisc::RequestExit(false);
}
