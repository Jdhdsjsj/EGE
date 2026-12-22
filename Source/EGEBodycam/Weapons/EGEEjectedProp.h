// EGE Bodycam - silahtan atılan fiziksel parça (boş kovan, bırakılan şarjör).

#pragma once

#include "CoreMinimal.h"
#include "Core/EGENoiseSubsystem.h"
#include "GameFramework/Actor.h"
#include "EGEEjectedProp.generated.h"

class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Fizik benzetimiyle düşen küçük parça. Yere çarptığında gürültü bildirir (yapay zekâ kovan sesini duyar),
 * bir süre sonra kendini siler. Karakterleri ve mermileri engellemez.
 *
 * Mesh atanmazsa motorun silindiri (kovan) ya da küpü (şarjör) verilen ölçüye ölçeklenir.
 */
UCLASS()
class EGEBODYCAM_API AEGEEjectedProp : public AActor
{
	GENERATED_BODY()

public:
	AEGEEjectedProp();

	/**
	 * Parçayı biçimlendirir ve fırlatır.
	 * @param SizeCm          Parçanın ölçüleri (cm). Silindirde X = Y = çap, Z = boy.
	 * @param bCylinder       true: silindir (kovan), false: kutu (şarjör).
	 * @param LinearVelocity  Dünya uzayında hız (cm/sn).
	 * @param AngularVelocity Dönme hızı (derece/sn).
	 * @param InNoiseType     Yere çarpınca bildirilecek gürültü türü.
	 */
	void Launch(const FVector& SizeCm, bool bCylinder, const FVector& LinearVelocity, const FVector& AngularVelocity, EEGENoiseType InNoiseType);

	/** Parçanın sahnede kaldığı süre (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop", meta = (ClampMin = "0.5"))
	float Lifetime = 15.0f;

	/** Parçanın kütlesi (kg). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop", meta = (ClampMin = "0.001"))
	float MassKg = 0.012f;

	/** Gürültü bildirilen en çok çarpma sayısı; sonraki sekmeler sessizdir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "0"))
	int32 MaxNoisyBounces = 2;

	/** Bu şiddetin altındaki çarpmalar gürültü sayılmaz (kg·cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "0.0"))
	float MinNoiseImpulse = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "0.0"))
	float NoiseLoudness = 0.3f;

	/** Çarpma sesinin duyulabildiği en uzak mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise", meta = (ClampMin = "0.0"))
	float NoiseRange = 900.0f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:
	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CylinderMesh;

	EEGENoiseType NoiseType = EEGENoiseType::ShellCasing;
	int32 NoisyBounces = 0;
};
