// EGE Bodycam - bölgesel hasar, yelek, kanama ve travma.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Health/EGEHealthTypes.h"
#include "EGEHealthComponent.generated.h"

class UEGEBodycamComponent;
class UEGECameraMotionComponent;
class UEGECharacterMovementComponent;
class UEGEWeaponComponent;
struct FEGEBulletFlyby;
struct FEGEBulletHit;
struct FEGENoiseEvent;
struct FHitResult;

DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnDamaged, const FEGEDamageInfo&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FEGEOnVitalStateChanged, EEGEVitalState /*OldState*/, EEGEVitalState /*NewState*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnTreatmentFinished, EEGETreatment);

/**
 * Bir canlının sağlık durumu. Can barı ve kendiliğinden iyileşme yoktur.
 *
 *   - Hasar yedi bölgede ayrı tutulur. Baş ve göğüs ölümcüldür; bacak hasarı yürümeyi, kol hasarı nişanı bozar.
 *   - Yelek göğüs ve karnı örter: merminin enerjisini keser, yıpranır; durdurduğu mermi künt travma bırakır.
 *   - Her delici yara kanar. Kan hacmi azaldıkça görüş daralır ve solar, hareket yavaşlar; sonunda bilinç kapanır.
 *     Kanama bandajla (tek yara) ya da turnikeyle (bir uzvun tamamı) durdurulur; kaybedilen kan geri gelmez.
 *   - Yakından geçen mermiler baskılanma üretir: görüş daralır, nişan bozulur, kamera sarsılır.
 *   - Çok yakın patlamalar ve baş isabetleri kulak çınlaması bırakır (sesi Faz 6'da bağlanır).
 *
 * Oyuncuya durum yazıyla değil, gövde kamerasının görüntüsü ve hareketiyle bildirilir.
 * Bileşen sahibinde bulduğu kamera, hareket ve silah bileşenlerini kendisi sürer; hiçbiri zorunlu değildir
 * (yapay zekâ karakterlerinde kamera yoktur).
 */
UCLASS(ClassGroup = (EGE), meta = (BlueprintSpawnableComponent))
class EGEBODYCAM_API UEGEHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEGEHealthComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Mermi isabetini işler: bölgeyi bulur, yeleği ve dokuyu hesaplar, yarayı açar.
	 * @return Soğurulan enerji (joule). IEGEBulletTarget::ReceiveBulletHit doğrudan bunu döndürür.
	 */
	float ApplyBulletHit(const FEGEBulletHit& BulletHit);

	/** Mermi dışı hasar (düşme, darbe). BleedScale 0 ise yara açılmaz. */
	void ApplyDamage(EEGEBodyRegion Region, float Damage, AActor* Instigator, const FVector& HitLocation, const FVector& Direction, float BleedScale);

	/** Tedaviye başlar. Malzeme yoksa, uygun yara yoksa ya da başka bir tedavi sürüyorsa false döndürür. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Health")
	bool StartTreatment(EEGETreatment Treatment);

	// --- Durum ---

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	EEGEVitalState GetVitalState() const { return VitalState; }

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	bool IsAlive() const { return VitalState != EEGEVitalState::Dead; }

	/** Ayakta ve bilinci açık. */
	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	bool IsFunctional() const { return VitalState == EEGEVitalState::Healthy || VitalState == EEGEVitalState::Wounded; }

	/** Kan hacmi (1 = tam). */
	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetBlood() const { return Blood; }

	/** Bölgenin kalan sağlığı (0-1). */
	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetRegionHealthFraction(EEGEBodyRegion Region) const;

	/** Toplam kan kaybı hızı (kan hacmi oranı / saniye). */
	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetBleedRate() const;

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetPain() const { return Pain; }

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetSuppression() const { return Suppression; }

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetTinnitus() const { return Tinnitus; }

	/** Nabız (atım/dakika). Ses sistemi kalp atışını bununla çalar. */
	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetHeartRate() const { return HeartRate; }

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	float GetArmorDurability() const { return ArmorDurability; }

	UFUNCTION(BlueprintPure, Category = "EGE|Health")
	bool IsTreating() const { return ActiveTreatment != EEGETreatment::None; }

	// --- Olaylar ---

	FEGEOnDamaged OnDamaged;
	FEGEOnVitalStateChanged OnVitalStateChanged;
	FEGEOnTreatmentFinished OnTreatmentFinished;

	// --- Bölgeler ---

	/** Bölge ayarları. Kurucuda yedi bölge için doldurulur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regions")
	TMap<EEGEBodyRegion, FEGERegionSettings> Regions;

	/** İskelet mesh'ine isabet ettiğinde kemik adından bölge. Kemik burada yoksa yüksekliğe bakılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regions")
	TMap<FName, EEGEBodyRegion> BoneRegions;

	/** Kapsüle isabette (mesh yokken) bölge, isabetin kapsül yüksekliğine oranından bulunur: bunun üstü baştır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HeadMinHeight = 0.86f;

	/** Bunun üstü göğüs (ve kollar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ChestMinHeight = 0.62f;

	/** Bunun üstü karın; altı bacaklar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AbdomenMinHeight = 0.48f;

	/** Gövde hizasında, merkezden kapsül yarıçapının bu oranından uzak isabetler kol sayılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regions", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ArmMinSideOffset = 0.62f;

	// --- Yelek ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	bool bHasArmor = true;

	/** Yeleğin örttüğü bölgeler. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor")
	TArray<EEGEBodyRegion> ArmoredRegions;

	/** Yeleğin balistik kalınlığı (cm). Yüzey tablosundaki BodyArmor değerleriyle çarpılır: 2 = yumuşak yelek, 4 = plaka. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (ClampMin = "0.0"))
	float ArmorThicknessCm = 4.0f;

	/** Yeleğin tamamen yıpranmadan soğurabildiği toplam enerji (joule). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (ClampMin = "1.0"))
	float ArmorEnergyCapacity = 15000.0f;

	/** Yeleğin soğurduğu her joule'ün altındaki bölgeye verdiği künt hasar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (ClampMin = "0.0"))
	float BluntDamagePerJoule = 0.012f;

	// --- Kan ---

	/** Kan hacmi bunun altına inince etkiler başlar (görüş, hız). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blood", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ImpairedBlood = 0.85f;

	/** Bunun altında bilinç kapanır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blood", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IncapacitatedBlood = 0.5f;

	/** Bunun altında ölüm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blood", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DeadBlood = 0.35f;

	/** Bir yaranın atardamara denk gelme olasılığı (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blood", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ArterialChance = 0.15f;

	/** Atardamar yarasında kanama hızının çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blood", meta = (ClampMin = "1.0"))
	float ArterialBleedScale = 3.5f;

	// --- Tedavi ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Treatment", meta = (ClampMin = "0"))
	int32 Bandages = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Treatment", meta = (ClampMin = "0"))
	int32 Tourniquets = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Treatment", meta = (ClampMin = "0.1"))
	float BandageTime = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Treatment", meta = (ClampMin = "0.1"))
	float TourniquetTime = 2.5f;

	/** Turnike takılı uzvun işlev çarpanı (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Treatment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TourniquetFunctionScale = 0.6f;

	/** Tedavi sırasında yürüme hızının çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Treatment", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TreatmentSpeedScale = 0.45f;

	// --- Acı, baskılanma, çınlama ---

	/** 1.0 acıya karşılık gelen hasar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "1.0"))
	float PainDamageReference = 80.0f;

	/** Acının saniyede azalması. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0"))
	float PainDecay = 0.02f;

	/** Açık her yaranın tuttuğu en az acı; kanama sürdükçe acı bunun altına inmez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PainPerOpenWound = 0.12f;

	/** Dibinden geçen bir merminin eklediği baskılanma (0-1); mesafeyle azalır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SuppressionPerFlyby = 0.3f;

	/** Ses altı mermilerde baskılanmanın çarpanı (çatlama sesi yoktur). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SubsonicSuppressionScale = 0.5f;

	/** Baskılanmanın saniyede azalması. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0"))
	float SuppressionDecay = 0.3f;

	/** Yakın geçişin kameraya eklediği titreşim, baskılanma miktarının katı olarak. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0"))
	float SuppressionCameraTrauma = 0.6f;

	/** Ses üstü mermi bundan yakından geçerse kulak çınlar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0"))
	float TinnitusFlybyDistance = 60.0f;

	/** Başkasının silahı bundan yakında patlarsa kulak çınlar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0"))
	float TinnitusGunshotDistance = 250.0f;

	/** Bir çınlama olayının eklediği miktar (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TinnitusPerEvent = 0.45f;

	/** Çınlamanın saniyede azalması. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "0.0"))
	float TinnitusDecay = 0.1f;

	/** İsabetin kamera şokuna çevrilmesi: bu kadar hasar tam şok verir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trauma", meta = (ClampMin = "1.0"))
	float ShockDamageReference = 60.0f;

	// --- Etkiler ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "20.0"))
	float RestingHeartRate = 72.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "20.0"))
	float MaxHeartRate = 165.0f;

	/** Nabız vuruşunun keskinliği: büyük değer kısa ve sert vuruş verir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "1.0"))
	float PulseSharpness = 6.0f;

	/** Görüş daralmasına katkılar (0-1): kan kaybı, acı, baskılanma ve her nabız vuruşu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float BloodLossTunnel = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float PainTunnel = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float SuppressionTunnel = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float PulseTunnel = 0.2f;

	/** Bacakları tamamen işlevsiz bir karakterin hız çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinLegSpeedScale = 0.3f;

	/** Bacak işlevi bunun altındaysa koşulamaz (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SprintMinLegFunction = 0.7f;

	/** Kan kaybı en üst düzeydeyken hız çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BloodLossSpeedScale = 0.5f;

	/** Silah salınımına katkılar: kolları tamamen işlevsiz, tam acı, tam baskılanma, en üst kan kaybı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float ArmInjurySway = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float PainSway = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float SuppressionSway = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects", meta = (ClampMin = "0.0"))
	float BloodLossSway = 2.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	EEGEBodyRegion ResolveRegion(const FHitResult& Hit) const;
	const FEGERegionSettings& GetRegionSettings(EEGEBodyRegion Region) const;

	/** Uzvun işlevi (0-1): sağlık oranı, turnike varsa ayrıca düşer. */
	float GetLimbFunction(EEGEBodyRegion Region) const;

	/** Kan kaybının etkisi (0 = etkisiz, 1 = ölüm eşiği). */
	float GetBloodLossFactor() const;

	void ApplyRegionDamage(const FEGEDamageInfo& Info, float BleedRate);
	void UpdateVitalState();
	void UpdateTreatment(float DeltaTime);
	void FinishTreatment();
	void UpdateEffects(float DeltaTime);

	void HandleBulletFlyby(const FEGEBulletFlyby& Flyby);
	void HandleNoise(const FEGENoiseEvent& Noise);

	/** Bandaj için en çok kanayan yaranın dizini; yoksa INDEX_NONE. */
	int32 FindWorstOpenWound() const;

	/** Turnike için en çok kanayan, turnikesiz uzuv. Yoksa false. */
	bool FindWorstBleedingLimb(EEGEBodyRegion& OutRegion) const;

	UPROPERTY(Transient)
	TObjectPtr<UEGEBodycamComponent> Bodycam;

	UPROPERTY(Transient)
	TObjectPtr<UEGECameraMotionComponent> CameraMotion;

	UPROPERTY(Transient)
	TObjectPtr<UEGECharacterMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UEGEWeaponComponent> Weapon;

	/** Bölge sağlıkları; EEGEBodyRegion ile dizinlenir. */
	float RegionHealth[EGEBodyRegionCount] = {};

	/** Turnike takılı uzuvlar; EEGEBodyRegion ile dizinlenir. */
	bool bTourniquetApplied[EGEBodyRegionCount] = {};

	TArray<FEGEWound> Wounds;

	EEGEVitalState VitalState = EEGEVitalState::Healthy;
	float Blood = 1.0f;
	float ArmorDurability = 1.0f;
	float Pain = 0.0f;
	float Suppression = 0.0f;
	float Tinnitus = 0.0f;
	float HeartRate = 0.0f;
	float HeartPhase = 0.0f;
	bool bEverDamaged = false;

	EEGETreatment ActiveTreatment = EEGETreatment::None;
	float TreatmentTimeRemaining = 0.0f;
	int32 TreatmentWoundIndex = INDEX_NONE;
	EEGEBodyRegion TreatmentRegion = EEGEBodyRegion::Chest;
};
