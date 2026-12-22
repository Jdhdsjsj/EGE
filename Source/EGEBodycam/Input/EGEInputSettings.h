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

	/** Basılı tutulur: kısa mesafe koşu. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey SprintKey = EKeys::LeftShift;

	/** Basılı tutulur: yavaş, sessiz yürüyüş. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey SlowWalkKey = EKeys::LeftAlt;

	/** Tek basış: ayakta <-> çömelmiş. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey CrouchKey = EKeys::LeftControl;

	/** Tek basış: yüzüstü <-> ayakta. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey ProneKey = EKeys::Z;

	/** Basılı tutuldukça sola eğilme artar. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey LeanLeftKey = EKeys::Q;

	/** Basılı tutuldukça sağa eğilme artar. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Movement")
	FKey LeanRightKey = EKeys::E;

	/** Tek basış: bakılan nesneyle etkileşim (kapıyı itmek). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FKey InteractKey = EKeys::F;

	/** Tek basış: tekme (kapı kırma). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FKey KickKey = EKeys::SpaceBar;

	/** İnce ayar ekseni (kapıyı santim santim aralamak). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FKey AdjustAxisKey = EKeys::MouseWheelAxis;

	/** Basılı tutulur: ateş. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey FireKey = EKeys::LeftMouseButton;

	/** Basılı tutulur: gez-arpacıktan nişan. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey AimKey = EKeys::RightMouseButton;

	/** Kısa basış: taktik şarjör değişimi. Çift basış: hızlı değişim. Basılı tutma: şarjör kontrolü. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey ReloadKey = EKeys::R;

	/** Tek basış: silahı indir / kaldır (alçak hazır). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey LowReadyKey = EKeys::X;

	/** Tek basış: atış seçici (emniyet, tek, seri). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey FireModeKey = EKeys::B;

	/** Tek basış: taktik fener. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey FlashlightKey = EKeys::T;

	/** Tek basış: lazer işaretleyici. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FKey LaserKey = EKeys::L;

	/** Tek basış: en çok kanayan yarayı bandajla. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Medical")
	FKey BandageKey = EKeys::H;

	/** Tek basış: en çok kanayan uzva turnike tak. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Medical")
	FKey TourniquetKey = EKeys::G;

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
