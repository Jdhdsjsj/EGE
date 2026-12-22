// EGE Bodycam - çevre ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EGEEnvironmentSettings.generated.h"

/**
 * Editörde: Project Settings > Game > EGE Environment.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEEnvironmentSettings]
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Environment"))
class EGEBODYCAM_API UEGEEnvironmentSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Kırılabilir camın materyali. Tools/Editor/build_materials.py üretir; yoksa cam opak görünür ama çalışır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Materials", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	FSoftObjectPath GlassMaterial = FSoftObjectPath(TEXT("/Game/EGE/Materials/M_Glass.M_Glass"));
};
