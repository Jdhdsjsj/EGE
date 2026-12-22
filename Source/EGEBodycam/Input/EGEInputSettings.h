// EGE Bodycam - girdi ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "EGEInputSettings.generated.h"

/**
 * Tuş atamaları ve fare hassasiyeti.
 *
 * Editörde: Project Settings > Game > EGE Input.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEInputSettings]
 *
 * Sonraki fazlarda eklenen her eylemin (eğilme, şarjör, fener ...) varsayılan tuşu buraya eklenir;
 * kodun hiçbir yerinde sabit tuş yazılmaz.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Input"))
class EGEBODYCAM_API UEGEInputSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey MoveForwardKey = EKeys::W;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey MoveBackwardKey = EKeys::S;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey MoveLeftKey = EKeys::A;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey MoveRightKey = EKeys::D;

	/** Fare hassasiyeti çarpanı (X = yatay, Y = dikey). 1.0, Unreal şablonlarındaki varsayılan hızdır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.05", ClampMax = "10.0"))
	FVector2D LookSensitivity = FVector2D(1.0, 1.0);

	/** Açıkken fareyi ileri itmek aşağı baktırır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Look")
	bool bInvertLookY = false;

	/** Varsayılan eşleme bağlamının önceliği. Daha yüksek öncelikli bağlamlar (ör. menü) bunu ezer. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Contexts")
	int32 DefaultContextPriority = 0;
};
