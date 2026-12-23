// EGE Bodycam - oyun örneği (GameInstance).

#include "Core/EGEGameInstance.h"

#include "Core/EGEProjectValidation.h"
#include "EGEBodycam.h"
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
