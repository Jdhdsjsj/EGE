// EGE Bodycam - düşman yapay zekâsının durumları.

#pragma once

#include "CoreMinimal.h"
#include "EGEEnemyTypes.generated.h"

/** Düşmanın genel durumu. */
UENUM(BlueprintType)
enum class EEGEEnemyState : uint8
{
	/** Habersiz: yerinde bekler. */
	Idle,

	/** Bir şey duydu ya da gördü: kaynağa gidip bakar. */
	Investigate,

	/** Hedefi biliyor: çatışır. */
	Combat,

	/** Hedefi kaybetti: son bilinen yere gider, çevreyi arar. */
	Search,

	/** Teslim oldu: silahı bıraktı, elleri havada. Etkileşimle kelepçelenir. */
	Surrendered,

	/** Teslim olmuş gibi yapıyor: fırsat bulursa silahını çeker. */
	FakeSurrender,

	/** Kelepçelendi. */
	Arrested,

	/** Bilinci kapalı ya da ölü. */
	Down
};

/** Çatışma içindeki anlık iş. */
UENUM(BlueprintType)
enum class EEGECombatAction : uint8
{
	/** Olduğu yerden ateş eder. */
	Engage,

	/** Sipere koşar. */
	TakeCover,

	/** Siperde bekler; kenardan ateş eder ya da kör ateş açar. */
	HoldCover,

	/** Hedefin yanına dolanır. */
	Flank
};

/** Sesli bildirimler. Yakındaki arkadaşlar duyar ve bilgiyi paylaşır. */
UENUM(BlueprintType)
enum class EEGECallout : uint8
{
	Contact,
	TakingFire,
	Reloading,
	Flanking,
	ManDown,
	Searching,
	Surrender
};
