// EGE Bodycam - haritanın ortam ayarları.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EGEAmbienceActor.generated.h"

/**
 * Haritaya bir tane yerleştirilir; oyun başında ortamı kurar. Şimdilik yağmur sesini açar.
 * Yağmurun görseli (damla efekti) asset gerektirir ve bu aktörde yoktur.
 */
UCLASS()
class EGEBODYCAM_API AEGEAmbienceActor : public AActor
{
	GENERATED_BODY()

public:
	AEGEAmbienceActor();

	/** Yağmur şiddeti (0 = yok, 1 = sağanak). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RainIntensity = 0.7f;

	/**
	 * Açık havada (üstü açık yerde) duran birinin, yakınında lamba olmasa da görülebildiği en uzak mesafe (cm).
	 * Gece haritasında ay ışığının yettiği mesafedir. Haritada bu aktör yoksa gündüz sayılır ve sınır uygulanmaz.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0"))
	float OutdoorSightDistance = 1800.0f;

protected:
	virtual void BeginPlay() override;
};
