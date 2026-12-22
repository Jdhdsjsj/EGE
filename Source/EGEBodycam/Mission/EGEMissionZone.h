// EGE Bodycam - görev bölgesi.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mission/EGEMissionTypes.h"
#include "EGEMissionZone.generated.h"

class UBoxComponent;

/** Görev akışının kullandığı kutu biçimli bölge: giriş eşiği ya da çıkış noktası. Çarpışması yoktur. */
UCLASS()
class EGEBODYCAM_API AEGEMissionZone : public AActor
{
	GENERATED_BODY()

public:
	AEGEMissionZone();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Nokta bölgenin içinde mi? */
	UFUNCTION(BlueprintPure, Category = "EGE|Mission")
	bool Contains(const FVector& WorldLocation) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	EEGEMissionZoneType ZoneType = EEGEMissionZoneType::Extraction;

	/** Bölgenin yarı ölçüleri (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone")
	FVector HalfExtent = FVector(300.0, 300.0, 200.0);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone")
	TObjectPtr<UBoxComponent> Box;
};
