// EGE Bodycam - varsayılan oyun modu.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EGEGameMode.generated.h"

/**
 * Varsayılan piyon ve oyuncu denetleyicisini belirler.
 * Görev akışı (brifing, hedefler, tahliye) Faz 7'de bu sınıfa eklenir.
 */
UCLASS()
class EGEBODYCAM_API AEGEGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEGEGameMode();
};
