// EGE Bodycam - görev ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EGEMissionSettings.generated.h"

/**
 * Editörde: Project Settings > Game > EGE Mission.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEMissionSettings]
 *
 * Telsiz metinleri, gövde kamerası damgasıyla aynı dilde (İngilizce, büyük harf) yazılır ve ekranın altında
 * kısa süre görünür: bunlar telsiz konuşmasının altyazısıdır. Konuşmanın kendisi kayıtlı değildir; metinle
 * birlikte telsiz cızırtısı çalınır.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Mission"))
class EGEBODYCAM_API UEGEMissionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Telsiz altyazıları gösterilsin mi? Kapalıyken yalnızca cızırtı duyulur. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	bool bShowCaptions = true;

	/** Bir altyazının ekranda kalma süresi (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions", meta = (ClampMin = "0.5"))
	float CaptionDuration = 6.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString BriefingText = TEXT("DISPATCH: ARMED SUSPECTS INSIDE THE DEPOT. ONE HOSTAGE. ENTER, CLEAR, SECURE THE HOSTAGE.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString EntryText = TEXT("DISPATCH: YOU ARE CLEAR TO ENTER.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString ClearText = TEXT("TACT-04: ENTRY MADE. CLEARING.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString RescueText = TEXT("DISPATCH: NO MORE MOVEMENT. LOCATE AND SECURE THE HOSTAGE.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString HostageSecuredText = TEXT("TACT-04: HOSTAGE SECURE.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString ExtractText = TEXT("DISPATCH: SCENE SECURE. RETURN TO THE ENTRY GATE.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString CompleteText = TEXT("DISPATCH: MISSION COMPLETE.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString OfficerDownText = TEXT("DISPATCH: OFFICER DOWN. OFFICER DOWN.");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions")
	FString HostageLostText = TEXT("DISPATCH: HOSTAGE LOST. MISSION FAILED.");

	/** Görev bilgisi bu kadar süre sonra "giriş" aşamasına geçer (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Flow", meta = (ClampMin = "0.0"))
	float BriefingDuration = 7.0f;

	/** Durum denetiminin aralığı (saniye). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Flow", meta = (ClampMin = "0.05"))
	float CheckInterval = 0.25f;

	/** Görev bittikten (başarı ya da başarısızlık) bu kadar süre sonra harita yeniden başlar (saniye). 0 = yeniden başlamaz. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Flow", meta = (ClampMin = "0.0"))
	float RestartDelay = 12.0f;

	/** Telsiz cızırtısının ses düzeyi. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Captions", meta = (ClampMin = "0.0"))
	float RadioVolume = 0.5f;
};
