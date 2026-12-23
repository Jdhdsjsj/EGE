// EGE Bodycam - insan figürü bileşeni.

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "EGEMannequinComponent.generated.h"

class UAnimSequenceBase;

UENUM(BlueprintType)
enum class EEGEMannequinStance : uint8
{
	/** Tüfek tutan duruş ve yürüyüşler (düşmanlar). */
	Armed,
	/** Elleri boş (rehine). */
	Unarmed
};

/**
 * Bir karaktere iskeletli insan gövdesi verir ve hızına göre duruş / yürüyüş / koşu animasyonu oynatır.
 *
 * Animasyon grafiği yoktur: klipler tek tek oynatılır ve hız eşiklerinde değiştirilir (aralarında harmanlama olmaz).
 * Mesh ve klipler UEGECharacterVisualSettings içindeki yollardan yüklenir; yoksa IsReady() false döner ve sahibi
 * yer tutucu şeklini göstermeyi sürdürür.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGEMannequinComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UEGEMannequinComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mannequin")
	EEGEMannequinStance Stance = EEGEMannequinStance::Armed;

	/** İkinci gövdeyi (AlternateBodyMesh) kullanır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mannequin")
	bool bUseAlternateBody = false;

	/** Gövdeyi Paint rengine boyar; kapalıysa materyalin kendi rengi kalır. BeginPlay'den önce ayarlanır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mannequin")
	bool bApplyPaint = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mannequin", meta = (EditCondition = "bApplyPaint"))
	FLinearColor Paint = FLinearColor::Gray;

	/** Mesh yüklendi ve görünür. */
	bool IsReady() const { return bReady; }

	/** Ölüm animasyonunu bir kez oynatır ve son karede bırakır. */
	void PlayDeath();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void PlayClip(UAnimSequenceBase* Clip, bool bLoop);

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> WalkClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> JogClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> DeathClip;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CurrentClip;

	bool bReady = false;
	bool bDead = false;
};
