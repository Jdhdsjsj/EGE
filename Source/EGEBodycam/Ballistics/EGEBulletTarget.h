// EGE Bodycam - mermi isabetini kendisi değerlendiren nesnelerin arayüzü.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EGEBulletTarget.generated.h"

struct FEGEBulletHit;

UINTERFACE(MinimalAPI)
class UEGEBulletTarget : public UInterface
{
	GENERATED_BODY()
};

/**
 * Yüzey tablosu yerine kendi hesabını yapan hedefler: canlılar (bölgesel hasar, yelek), kırılabilir cam, ışıklar.
 *
 * Arayüzü AKTÖR uygular. Balistik alt sistemi, mermi böyle bir aktöre çarptığında yüzey tablosuna bakmaz;
 * merminin ne kadar enerji bıraktığını hedefe sorar.
 */
class EGEBODYCAM_API IEGEBulletTarget
{
	GENERATED_BODY()

public:
	/**
	 * Mermi isabetini işler.
	 * @return Hedefin soğurduğu enerji (joule). Merminin enerjisine eşit ya da büyükse mermi hedefte kalır;
	 *         küçükse mermi kalan enerjiyle hedefin arkasından çıkar.
	 */
	virtual float ReceiveBulletHit(const FEGEBulletHit& BulletHit) = 0;
};
