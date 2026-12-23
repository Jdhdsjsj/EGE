// EGE Bodycam - yüzey türü taşıyan yapı bloğu.

#pragma once

#include "CoreMinimal.h"
#include "Core/EGECollision.h"
#include "GameFramework/Actor.h"
#include "EGESurfaceBlock.generated.h"

class UStaticMeshComponent;

/**
 * Ölçüsü ve yüzey türü ayarlanabilen kutu: duvar, zemin, tavan, sac levha, masa.
 *
 * Gri kutu (greybox) haritalar bununla kurulur. Düz bir StaticMeshActor'dan farkı, fiziksel materyal asset'i
 * gerektirmeden yüzey türü taşımasıdır: mermi bu türün delme/sekme değerleriyle karşılaşır, adım sesi buna göre
 * seçilir. Tür, oyun başında çalışma anında üretilen bir fiziksel materyalle çarpışma bileşenine atanır.
 *
 * Gerçek mesh'ler eklendiğinde bu aktörler onlarla değiştirilir; mesh'lerin kendi fiziksel materyalleri kullanılır.
 */
UCLASS()
class EGEBODYCAM_API AEGESurfaceBlock : public AActor
{
	GENERATED_BODY()

public:
	AEGESurfaceBlock();

	virtual void OnConstruction(const FTransform& Transform) override;

	UStaticMeshComponent* GetBlock() const { return Block; }

	/** Kutunun ölçüleri (cm). Aktörün konumu kutunun merkezidir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Block")
	FVector BlockSize = FVector(100.0, 100.0, 100.0);

	/** Balistik ve ses için yüzey türü. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Block")
	TEnumAsByte<EPhysicalSurface> Surface = EGESurface::Concrete;

	/** Yüzey türünün rengini bu blok için değiştirir (ör. farklı renkte konteynerler). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Block")
	bool bOverrideTint = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Block", meta = (EditCondition = "bOverrideTint"))
	FLinearColor TintOverride = FLinearColor::Gray;

protected:
	virtual void BeginPlay() override;

	/** Yüzey türünün görünüşünü (renk, pürüzlülük, desen) bloğa uygular. */
	void ApplySurfaceLook();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Block")
	TObjectPtr<UStaticMeshComponent> Block;
};
