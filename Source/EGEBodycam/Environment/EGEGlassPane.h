// EGE Bodycam - kırılabilir cam.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBulletTarget.h"
#include "Environment/EGESurfaceBlock.h"
#include "EGEGlassPane.generated.h"

/**
 * Pencere camı. İlk mermide kırılır: görünmez olur, çarpışması kalkar, kırılma sesi ve gürültüsü çıkar.
 * Mermi camdan çok az enerji kaybederek geçer. Yapay zekâ ve ses camın arkasını görür / duyar.
 *
 * Parçalanma görselleştirilmez (Chaos Destruction asset gerektirir); cam bütün olarak kaybolur.
 */
UCLASS()
class EGEBODYCAM_API AEGEGlassPane : public AEGESurfaceBlock, public IEGEBulletTarget
{
	GENERATED_BODY()

public:
	AEGEGlassPane();

	// IEGEBulletTarget
	virtual float ReceiveBulletHit(const FEGEBulletHit& BulletHit) override;

	UFUNCTION(BlueprintPure, Category = "EGE|Glass")
	bool IsBroken() const { return bBroken; }

	/** Kırılma gürültüsü (yapay zekâ işitmesi) ve duyulduğu mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass", meta = (ClampMin = "0.0"))
	float BreakLoudness = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass", meta = (ClampMin = "0.0"))
	float BreakNoiseRange = 3000.0f;

protected:
	virtual void BeginPlay() override;

private:
	bool bBroken = false;
};
