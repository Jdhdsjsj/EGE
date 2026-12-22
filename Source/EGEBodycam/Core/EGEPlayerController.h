// EGE Bodycam - oyuncu denetleyicisi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EGEPlayerController.generated.h"

class UEGEBodycamOverlayWidget;

/**
 * Yerel oyuncunun varsayılan Enhanced Input eşleme bağlamını (IMC) etkinleştirir
 * ve gövde kamerası ekran damgasını oluşturur.
 */
UCLASS()
class EGEBODYCAM_API AEGEPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	/** Sağ üst köşedeki REC damgası. Oyundaki tek arayüz. */
	UPROPERTY(Transient)
	TObjectPtr<UEGEBodycamOverlayWidget> BodycamOverlay;
};
