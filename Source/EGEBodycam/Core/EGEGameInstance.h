// EGE Bodycam - oyun örneği (GameInstance).

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "EGEGameInstance.generated.h"

/**
 * Oyun açıldığında (PIE dahil) proje yapılandırmasını denetler.
 * Sonraki fazlarda görev durumu ve kullanıcı ayarları gibi seviyeler arası veriyi taşır.
 */
UCLASS()
class EGEBODYCAM_API UEGEGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
};
