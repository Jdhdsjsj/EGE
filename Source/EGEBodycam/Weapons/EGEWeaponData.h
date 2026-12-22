// EGE Bodycam - silah verisi.

#pragma once

#include "CoreMinimal.h"
#include "Ballistics/EGEBallisticsTypes.h"
#include "Camera/EGESpring.h"
#include "Engine/DataAsset.h"
#include "Weapons/EGEWeaponTypes.h"
#include "EGEWeaponData.generated.h"

class UStaticMesh;

/**
 * Bir silahın tüm ayarları. Silah bileşeni kodda sabit değer taşımaz; her şeyi buradan okur.
 *
 * Sınıf varsayılanları 14.5 inç namlulu 5.56 mm bir karabinadır. Silah bileşenine veri atanmazsa
 * bu varsayılanlarla çalışır; yeni bir silah için editörde bu sınıftan bir Data Asset oluşturulur
 * (Content/EGE/Data/DA_Weapon_*) ve Project Settings > Game > EGE Weapons altından seçilir.
 */
UCLASS(BlueprintType)
class EGEBODYCAM_API UEGEWeaponData : public UDataAsset
{
	GENERATED_BODY()

public:
	UEGEWeaponData();

	// --- Fişek ve atış ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	FEGEAmmoSpec Ammo;

	/** Dakikadaki atım sayısı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "30.0"))
	float RoundsPerMinute = 780.0f;

	/** Seçicinin gezdiği konumlar, sırayla. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire")
	TArray<EEGEFireMode> FireModes;

	/** Namlunun mekanik dağılımı (açı dakikası, koni yarı açısı). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float MechanicalSpreadMoa = 2.0f;

	/** Silah sesinin gürültüsü (yapay zekâ işitmesi). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float GunshotLoudness = 6.0f;

	/** Silah sesinin duyulabildiği en uzak mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float GunshotRange = 12000.0f;

	/** Boş tetik ve mekanik seslerin gürültüsü. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float HandlingLoudness = 0.25f;

	/** Mekanik seslerin duyulabildiği en uzak mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fire", meta = (ClampMin = "0.0"))
	float HandlingRange = 500.0f;

	// --- Şarjör ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "1"))
	int32 MagazineCapacity = 30;

	/** Yelekteki dolu yedek şarjör sayısı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0"))
	int32 SpareMagazines = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.1"))
	float TacticalReloadTime = 3.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.1"))
	float FastReloadTime = 2.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.1"))
	float MagazineCheckTime = 1.8f;

	/** Şarjör kontrolü için tuşun basılı tutulması gereken süre (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.05"))
	float MagazineCheckHoldTime = 0.45f;

	/** İkinci basışın "çift basış" sayılması için en uzun aralık (saniye). Taktik değişim bu kadar gecikmeyle başlar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.05"))
	float DoubleTapWindow = 0.28f;

	/** Şarjör kontrolünde "neredeyse boş" sayılan doluluk oranı (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NearlyEmptyRatio = 0.15f;

	/** "Az" sayılan doluluk oranının üst sınırı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowRatio = 0.4f;

	/** "Yarı" sayılan doluluk oranının üst sınırı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HalfRatio = 0.7f;

	/** "Neredeyse dolu" sayılan doluluk oranının üst sınırı; üstü "dolu"dur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magazine", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NearlyFullRatio = 0.95f;

	// --- Pozlar ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGEWeaponPose LowReadyPose;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGEWeaponPose HighReadyPose;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGEWeaponPose PointShootingPose;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGEWeaponPose AdsPose;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGEWeaponPose ReloadPose;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGEWeaponPose MagazineCheckPose;

	/** Silahın konumunu hedef poza taşıyan yay. Düşük frekans = ağır silah. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGESpringSettings LocationSpring;

	/** Silahın dönüşünü hedefe taşıyan yay. Nişan hareketinde namlunun geride kalması buradan gelir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose")
	FEGESpringSettings RotationSpring;

	/** Silahın alçak hazırdan ateş pozuna kalkma hızı (1/sn). 4 = çeyrek saniye. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose", meta = (ClampMin = "0.1"))
	float RaiseSpeed = 4.0f;

	/** Silah bu oranda kalkmadan ateş edilemez (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FireReadyAlpha = 0.85f;

	/** Nişana geçiş hızı (1/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose", meta = (ClampMin = "0.1"))
	float AdsSpeed = 5.0f;

	/** Nişansız ateşten sonra silahın ileri uzatılmış kaldığı süre (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pose", meta = (ClampMin = "0.0"))
	float PointShootingHoldTime = 0.8f;

	// --- Serbest nişan ---

	/** Nişansızken silahın kameradan bağımsız dönebildiği alan (derece): X = yatay, Y = dikey. Kenara gelince kamera döner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Aim")
	FVector2D HipDeadzone = FVector2D(14.0, 9.0);

	/** Nişandayken serbest alan (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Aim")
	FVector2D AdsDeadzone = FVector2D(2.0, 1.5);

	/** Bir birim bakış girdisinin karşılığı (derece). PlayerController'ın InputYawScale değeriyle aynı olmalıdır. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Free Aim", meta = (ClampMin = "0.01"))
	float DegreesPerLookUnit = 2.5f;

	// --- Salınım ---

	/** El titremesi genliği (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0.0"))
	float IdleSwayDegrees = 0.35f;

	/** El titremesi frekansı (Hz). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0.0"))
	float IdleSwayFrequency = 0.6f;

	/** Yorgunluk tam olduğunda titremeye eklenen çarpan. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0.0"))
	float ExertionSwayScale = 3.0f;

	/** Tam yürüyüş hızında silahın sallanması (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0.0"))
	float MoveSwayDegrees = 1.1f;

	/** Yürüyüş salınımının frekansı (Hz), referans hızda. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "0.0"))
	float MoveSwayFrequency = 1.6f;

	/** Yürüyüş salınımının tam sayıldığı hız (cm/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sway", meta = (ClampMin = "1.0"))
	float MoveSwayReferenceSpeed = 220.0f;

	// --- Geri tepme ---

	/** Atış başına namlunun kalıcı kalkışı (derece). Oyuncu aşağı çekerek dengelemelidir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0"))
	float ClimbPerShot = 0.55f;

	/** Atış başına yatay kayma, iki yöne rastgele (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0"))
	float DriftPerShot = 0.3f;

	/** Silah yayına verilen dönüş darbesi (derece/saniye): X = namlu kalkışı, Y = rastgele yatay, Z = rastgele yatma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil")
	FVector RotationKick = FVector(70.0, 22.0, 30.0);

	/** Silah yayına verilen konum darbesi (cm/saniye): X = geri (pozitif değer geri iter), Z = yukarı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil")
	FVector LocationKick = FVector(95.0, 0.0, 12.0);

	/** Gövde kamerasına verilen darbe (derece/saniye): X = yukarı, Y = rastgele yatay, Z = rastgele yatma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil")
	FVector CameraKick = FVector(26.0, 10.0, 14.0);

	/** Atış başına kameraya eklenen titreşim (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CameraTrauma = 0.12f;

	// --- Geometri ---

	/** Silah mesh'i. Boşsa motorun küpü WeaponSize ölçüsünde kullanılır. Mesh'in namlusu +X'e bakmalıdır. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geometry")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Yer tutucu küpün ölçüleri (cm): X = uzunluk, Y = en, Z = yükseklik. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geometry")
	FVector PlaceholderSize = FVector(62.0, 5.0, 14.0);

	/** Yer tutucu küpün silah köküne göre merkezi (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geometry")
	FVector PlaceholderOffset = FVector(12.0, 0.0, -3.0);

	/** Namlu ağzı, silah köküne göre (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geometry")
	FVector MuzzleOffset = FVector(44.0, 0.0, 0.0);

	/** Kovan atma penceresi, silah köküne göre (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geometry")
	FVector EjectionOffset = FVector(8.0, 3.0, 1.0);

	/** Fener ve lazerin silah köküne göre konumu (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Geometry")
	FVector AccessoryOffset = FVector(34.0, 3.5, -1.0);

	// --- Duvara yaklaşma ---

	/** Namlunun önünde bu kadar boşluk yoksa silah geri çekilir (cm, kameradan ölçülür). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clearance", meta = (ClampMin = "0.0"))
	float ClearanceLength = 85.0f;

	/** Yakınlık taramasının yarıçapı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clearance", meta = (ClampMin = "0.5"))
	float ClearanceProbeRadius = 3.0f;

	/** Silahın en çok geri çekilebildiği mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clearance", meta = (ClampMin = "0.0"))
	float MaxRetraction = 38.0f;

	/** Geri çekilen her santimetre için namlunun yukarı dönmesi (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clearance", meta = (ClampMin = "0.0"))
	float RetractionPitchPerCm = 1.2f;

	/** Silah bundan çok geri çekildiyse ateş edilemez (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clearance", meta = (ClampMin = "0.0"))
	float RetractionBlocksFire = 16.0f;

	/** Geri çekilmenin yumuşatma hızı (1/sn). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clearance", meta = (ClampMin = "0.1"))
	float RetractionInterpSpeed = 14.0f;

	// --- Kovan ve şarjör atma ---

	/** Kovanın silaha göre fırlama hızı (cm/saniye): X ileri, Y sağ, Z yukarı. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ejection")
	FVector CasingVelocity = FVector(-40.0, 260.0, 140.0);

	/** Fırlama hızındaki rastgele oran (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ejection", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CasingVelocityJitter = 0.25f;

	/** Kovanın ölçüleri (cm): X = çap, Y = boy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ejection")
	FVector2D CasingSize = FVector2D(0.96, 4.5);

	/** Yere bırakılan şarjörün ölçüleri (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ejection")
	FVector DroppedMagazineSize = FVector(6.5, 2.3, 18.0);

	// --- Namlu alevi ---

	/** Namlu alevinin ışık şiddeti (kandela). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Muzzle Flash", meta = (ClampMin = "0.0"))
	float MuzzleFlashIntensity = 6000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Muzzle Flash")
	FLinearColor MuzzleFlashColor = FLinearColor(1.0f, 0.72f, 0.38f);

	/** Işığın etki yarıçapı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Muzzle Flash", meta = (ClampMin = "1.0"))
	float MuzzleFlashRadius = 900.0f;

	/** Işığın yanık kaldığı süre (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Muzzle Flash", meta = (ClampMin = "0.005"))
	float MuzzleFlashDuration = 0.035f;

	// --- Fener ---

	/** Fenerin ışık şiddeti (kandela). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "0.0"))
	float FlashlightIntensity = 18000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight")
	FLinearColor FlashlightColor = FLinearColor(0.93f, 0.96f, 1.0f);

	/** Parlak merkezin yarı açısı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "0.1", ClampMax = "80.0"))
	float FlashlightInnerCone = 7.0f;

	/** Işık konisinin yarı açısı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "0.1", ClampMax = "80.0"))
	float FlashlightOuterCone = 24.0f;

	/** Fenerin etki mesafesi (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "1.0"))
	float FlashlightRange = 4500.0f;

	/** Sis ve tozda huzmenin görünürlüğü. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight", meta = (ClampMin = "0.0"))
	float FlashlightVolumetricScattering = 2.5f;

	// --- Lazer ---

	/** Lazer noktasının ışık şiddeti (kandela). Çok dar bir spot ışıktır; yüzeyde nokta, siste ince bir çizgi bırakır. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser", meta = (ClampMin = "0.0"))
	float LaserIntensity = 60000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser")
	FLinearColor LaserColor = FLinearColor(1.0f, 0.02f, 0.02f);

	/** Lazer ışınının yarı açısı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser", meta = (ClampMin = "0.01", ClampMax = "5.0"))
	float LaserConeAngle = 0.12f;

	/** Lazerin etki mesafesi (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser", meta = (ClampMin = "1.0"))
	float LaserRange = 8000.0f;

	/** Sis ve tozda ışının görünürlüğü. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Laser", meta = (ClampMin = "0.0"))
	float LaserVolumetricScattering = 6.0f;
};
