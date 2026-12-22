// EGE Bodycam - oyuncu denetleyicisi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EGEPlayerController.generated.h"

/**
 * Yerel oyuncunun varsayılan Enhanced Input eşleme bağlamını (IMC) etkinleştirir.
 */
UCLASS()
class EGEBODYCAM_API AEGEPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void SetupInputComponent() override;
};
