// EGE Bodycam - grafik kalitesi komutu.

#include "CoreMinimal.h"

#include "EGEBodycam.h"

#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"

namespace
{
	// Bu düzeyin altında Lumen donanım ışın izlemesi kapatılır (yazılım izleme daha ucuzdur).
	constexpr int32 MinLevelForHardwareRayTracing = 2;

	constexpr int32 LowestQualityLevel = 0;
	constexpr int32 HighestQualityLevel = 3;

	/**
	 * ege.Quality <0-3>: 0 düşük, 1 orta, 2 yüksek, 3 epik.
	 * Ölçeklenebilirlik gruplarının hepsini birlikte ayarlar ve kullanıcının ayar dosyasına kaydeder.
	 */
	void SetQuality(const TArray<FString>& Args)
	{
		UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
		if (Settings == nullptr || Args.Num() < 1)
		{
			return;
		}

		const int32 Level = FMath::Clamp(FCString::Atoi(*Args[0]), LowestQualityLevel, HighestQualityLevel);
		Settings->SetOverallScalabilityLevel(Level);
		Settings->ApplySettings(false);

		if (IConsoleVariable* HardwareRayTracing = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.HardwareRayTracing")))
		{
			HardwareRayTracing->Set(Level >= MinLevelForHardwareRayTracing ? 1 : 0, ECVF_SetByConsole);
		}

		UE_LOG(LogEGE, Log, TEXT("[Quality] Scalability level set to %d."), Level);
	}

	FAutoConsoleCommand QualityCommand(
		TEXT("ege.Quality"),
		TEXT("ege.Quality <0-3>: sets every scalability group (0 low, 1 medium, 2 high, 3 epic) and saves it."),
		FConsoleCommandWithArgsDelegate::CreateStatic(&SetQuality));
}
