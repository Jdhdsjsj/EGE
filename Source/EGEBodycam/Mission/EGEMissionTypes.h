// EGE Bodycam - görev akışının durumları.

#pragma once

#include "CoreMinimal.h"
#include "EGEMissionTypes.generated.h"

/** Görevin aşamaları, sırayla. */
UENUM(BlueprintType)
enum class EEGEMissionPhase : uint8
{
	/** Haritada görev tanımlı değil (geliştirme haritası). */
	Inactive,

	/** Telsizden görev bilgisi gelir. */
	Briefing,

	/** Binaya yaklaşma ve giriş. */
	Entry,

	/** Şüphelileri etkisiz hale getir ya da tutukla. */
	Clear,

	/** Bütün şüpheliler etkisiz; rehineyi bul ve güvene al. */
	Rescue,

	/** Çıkış noktasına dön. */
	Extract,

	Complete,
	Failed
};

UENUM(BlueprintType)
enum class EEGEMissionFailure : uint8
{
	None,
	OfficerDown,
	HostageLost
};

UENUM(BlueprintType)
enum class EEGEMissionZoneType : uint8
{
	/** Oyuncu buraya girince "giriş" aşaması biter. */
	Entry,

	/** Hedefler tamamlandıktan sonra oyuncu buraya gelince görev biter. */
	Extraction
};
