// EGE Bodycam - gövde kamerası bileşeni.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EGEBodycamComponent.generated.h"

class UCameraComponent;
class UEGECameraMotionComponent;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;

/** Lens modelinin değerleri. Shaders/EGEBodycamLens.ush içindeki parametrelerle birebir eşleşir. */
USTRUCT(BlueprintType)
struct FEGEBodycamLensSettings
{
	GENERATED_BODY()

	/** Fıçı distorsiyonunun gücü. 0 = düz, 0.3-0.4 = tipik gövde kamerası balık gözü. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float DistortionStrength = 0.34f;

	/** Distorsiyon sonrası ek yakınlaştırma. 1 = köşeler tam dolar; büyütmek kenarları kırpar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float DistortionZoom = 1.0f;

	/** Kenarlardaki renk sapması (kırmızı ve mavi kanalın köşedeki göreli kayması). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.0", ClampMax = "0.05"))
	float ChromaticAberration = 0.006f;

	/** Dijital keskinleştirme miktarı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float SharpenAmount = 0.45f;

	/** Vinyet gücü (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VignetteIntensity = 0.3f;

	/** Vinyetin kenara ne kadar yapışık olduğu. Büyük değer = yalnızca köşeler kararır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.5", ClampMax = "8.0"))
	float VignetteFalloff = 2.6f;

	/** Aydınlık sahnedeki sensör kumu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float GrainIntensity = 0.02f;

	/** Karanlıkta kumun kaç katına çıktığı (yüksek ISO). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "1.0", ClampMax = "12.0"))
	float GrainLowLightBoost = 4.5f;

	/** Bu EV100 değerinde ve üstünde kum artışı yoktur (aydınlık). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float GrainBrightEV = 9.0f;

	/** Bu EV100 değerinde ve altında kum artışı tamdır (karanlık). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens")
	float GrainDarkEV = 2.0f;

	/** Kum tanesinin boyutu (piksel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lens", meta = (ClampMin = "0.5", ClampMax = "4.0"))
	float GrainSizePixels = 1.5f;
};

/** Otomatik pozlama ve sensör davranışı. */
USTRUCT(BlueprintType)
struct FEGEBodycamExposureSettings
{
	GENERATED_BODY()

	/** Karanlıktan aydınlığa uyum hızı. Büyük = hızlı. 3-5 arası yaklaşık 0.4-0.8 saniyelik oturma verir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float SpeedUp = 4.0f;

	/** Aydınlıktan karanlığa uyum hızı. Gerçek sensörlerde daha yavaştır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float SpeedDown = 2.5f;

	/** Sensörün çıkabildiği en yüksek kazanç (EV100 alt sınırı). Yükseltmek karanlık odaları karanlık bırakır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure")
	float MinEV100 = 1.5f;

	/** EV100 üst sınırı (parlak gün ışığı). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure")
	float MaxEV100 = 14.0f;

	/** Pozlama telafisi (durak). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", meta = (ClampMin = "-5.0", ClampMax = "5.0"))
	float Compensation = 0.3f;

	/** Hareket bulanıklığı (düşük enstantane hissi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MotionBlurAmount = 0.55f;

	/** Parlak kaynakların taşması. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exposure", meta = (ClampMin = "0.0", ClampMax = "8.0"))
	float BloomIntensity = 0.9f;
};

/**
 * Karakterin kamerasını gövde kamerasına çevirir:
 *   - Kamerayı iskeletteki bodycam_socket'e (yoksa yedek kemiğe, o da yoksa kapsüldeki yerine) bağlar.
 *   - Görüş açısını, otomatik pozlamayı ve lens post-process materyalini ayarlar.
 *   - UEGECameraMotionComponent'in ürettiği sarsıntıyı her karede kameraya uygular.
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGEBodycamComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEGEBodycamComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Gövdenin duruşundan gelen kamera kayması (eğilme). Kamera yerel uzayındadır: X ileri, Y sağ, Z yukarı.
	 * Sarsıntı bunun üstüne eklenir.
	 */
	UFUNCTION(BlueprintCallable, Category = "EGE|Bodycam")
	void SetPoseOffset(FVector Location, FRotator Rotation);

	/** Geçerli duruş kayması; silah da gövdeyle birlikte kaysın diye aynı dönüşümü kullanır. */
	FTransform GetPoseOffset() const { return FTransform(PoseRotation, PoseLocation); }

	/**
	 * Yaralanma, kan kaybı ve baskılanmanın görüntüye etkisi.
	 * @param Tunnel       0-1: kenarların kararması (görüş daralması).
	 * @param Desaturation 0-1: renklerin solması.
	 */
	UFUNCTION(BlueprintCallable, Category = "EGE|Bodycam")
	void SetImpairment(float Tunnel, float Desaturation);

	/** Ayar yapıları çalışma anında değiştirildiyse kameraya ve lens materyaline yeniden uygular. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Bodycam")
	void ApplySettings();

	/** Yatay görüş açısı (derece). Gövde kameraları 105-115 derece arasındadır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam", meta = (ClampMin = "60.0", ClampMax = "140.0", Units = "deg"))
	float FieldOfView = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam")
	FEGEBodycamLensSettings Lens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam")
	FEGEBodycamExposureSettings Exposure;

	/** Görüş tamamen daraldığında lens vinyetine eklenen şiddet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam|Impairment", meta = (ClampMin = "0.0"))
	float ImpairmentVignetteBoost = 1.6f;

	/** Görüş tamamen daraldığında vinyet yayılımının çarpanı; küçük değer karanlığı merkeze yaklaştırır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam|Impairment", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float ImpairmentFalloffScale = 0.4f;

	/** Renkler tamamen solduğunda kalan doygunluk (0 = siyah beyaz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam|Impairment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ImpairmentMinSaturation = 0.2f;

	/** Kapalıyken sarsıntı uygulanmaz (ekran görüntüsü ve hata ayıklama için). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bodycam")
	bool bApplyMotion = true;

protected:
	virtual void BeginPlay() override;

private:
	void AttachCameraToBody();
	void ApplyCameraSettings();
	void SetupLensMaterial();
	void ApplyLensParameters();

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UEGECameraMotionComponent> Motion;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LensMaterial;

	FVector PoseLocation = FVector::ZeroVector;
	FRotator PoseRotation = FRotator::ZeroRotator;

	float ImpairmentTunnel = 0.0f;
	float ImpairmentDesaturation = 0.0f;
};
