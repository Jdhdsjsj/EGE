// EGE Bodycam - etkileşim arayüzü.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EGEInteractable.generated.h"

class AActor;

UINTERFACE(MinimalAPI)
class UEGEInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Oyuncunun (ve Faz 6'da yapay zekânın) dokunabildiği nesneler bunu uygular: kapı, elektrik panosu, şarjör.
 *
 * Bir nesnenin etkileşim taramasına yakalanması için çarpışma bileşeni
 * EGECollision::Interaction kanalına Block yanıtı vermelidir.
 */
class EGEBODYCAM_API IEGEInteractable
{
	GENERATED_BODY()

public:
	/** Etkileşim tuşuna tek basış (kapıyı itmek, şalteri indirmek). */
	virtual void Interact(AActor* InstigatorActor) = 0;

	/** Nesneye bakarken fare tekerleği: ince ayar (kapıyı santim santim aralamak). Steps işaretlidir. */
	virtual void AdjustInteraction(AActor* InstigatorActor, float Steps) {}

	/** Zor kullanma (kapıyı tekmelemek). Nesne destekliyorsa true döndürür. */
	virtual bool ForceInteract(AActor* InstigatorActor) { return false; }
};
