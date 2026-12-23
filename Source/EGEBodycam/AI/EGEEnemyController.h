// EGE Bodycam - düşman yapay zekâsı.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AI/EGEEnemyTypes.h"
#include "AI/EGETacticalQuery.h"
#include "Health/EGEHealthTypes.h"
#include "Perception/AIPerceptionTypes.h"
#include "EGEEnemyController.generated.h"

class AEGEEnemyCharacter;
class UAISenseConfig_Damage;
class UAISenseConfig_Hearing;
class UAISenseConfig_Sight;
struct FEGEDamageInfo;

DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnEnemyStateChanged, EEGEEnemyState);
DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnEnemyCallout, EEGECallout);

/**
 * Yakın mesafe çatışması (CQB) için düşman beyni.
 *
 * Algı motorun AI Perception sistemindendir: görme (koni), işitme (adım, kapı, kovan, silah, isabet, bağırma),
 * hasar. Buna iki özel algı eklenir: oyuncunun feneri üstüne düşerse fark eder; yerde yatan arkadaşını görürse alarma geçer.
 *
 * Kararlar bir durum makinesindedir (Idle → Investigate → Combat → Search; Surrendered / FakeSurrender / Arrested / Down).
 * Çatışmada: siper arar, siperin kenarından bakıp ateş eder, hedefi göremezken son bilinen yere kör ateş açar,
 * arkadaşı ateş ederken yandan dolanır, şarjör değiştirirken sipere girer, moralı bozulursa teslim olur ya da
 * teslim olmuş gibi yapar. Her önemli olayı bağırarak duyurur; duyan arkadaşlar hedefin yerini öğrenir.
 *
 * Davranış ağacı (Behavior Tree) asset'i kullanılmaz: ağaç ve EQS sorguları editörde çizilen asset'lerdir;
 * bu proje editör açılmadan kurulduğu için aynı karar yapısı kodda tutulur. Bütün eşikler aşağıdaki özelliklerdir.
 */
UCLASS()
class EGEBODYCAM_API AEGEEnemyController : public AAIController
{
	GENERATED_BODY()

public:
	AEGEEnemyController();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "EGE|Enemy")
	EEGEEnemyState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "EGE|Enemy")
	EEGECombatAction GetCombatAction() const { return CombatAction; }

	/** Bilinen hedef (yoksa nullptr) ve son görüldüğü yer. */
	AActor* GetTarget() const { return Target.Get(); }
	FVector GetLastKnownLocation() const { return LastKnownLocation; }
	bool HasTargetKnowledge() const { return bHasLastKnownLocation; }
	bool IsTargetVisible() const { return bTargetVisible; }

	/** Teslim olmuş (ya da öyle görünen) düşmanı kelepçeler. Başarılıysa true. */
	bool TryArrest(AActor* Arrester);

	/** Görev betikleri için: düşmanı doğrudan bir yere yollar (araştırma durumu). */
	UFUNCTION(BlueprintCallable, Category = "EGE|Enemy")
	void InvestigateLocation(const FVector& Location, bool bUrgent);

	FEGEOnEnemyStateChanged OnStateChanged;
	FEGEOnEnemyCallout OnCallout;

	// --- Algı ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "100.0"))
	float SightRadius = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "100.0"))
	float LoseSightRadius = 4200.0f;

	/** Görüş konisinin yarı açısı (derece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "10.0", ClampMax = "180.0"))
	float PeripheralVisionAngle = 70.0f;

	/** Gürültüsü 1.0 olan bir sesin duyulduğu mesafe (cm). Sesin gürültüsüyle çarpılır. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "100.0"))
	float HearingRange = 3000.0f;

	/** Fener ve yerde yatan arkadaş denetiminin aralığı (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "0.05"))
	float SenseInterval = 0.3f;

	/** Karanlıkta bile fark edilen mesafe (cm): bu kadar yakındaki hedef ışıksız da görülür. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "0.0"))
	float DarkSightDistance = 450.0f;

	/** Ateş eden hedef, namlu alevi yüzünden bu süre boyunca karanlıkta da görülür (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "0.0"))
	float MuzzleFlashMemory = 1.5f;

	/** Bir lambanın hedefi görünür kıldığı mesafe, lambanın etki yarıçapının oranı olarak. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LightVisibilityScale = 0.8f;

	/** Hedefin üstünde bu yüksekliğe kadar tavan yoksa açık havadadır (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "10.0"))
	float CeilingProbeHeight = 1500.0f;

	/** Yerde yatan arkadaşın fark edildiği en uzak mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Perception", meta = (ClampMin = "0.0"))
	float BodyNoticeDistance = 1500.0f;

	// --- Karar ---

	/** Çatışmada yeni karar aralığı (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.05"))
	float DecisionInterval = 0.5f;

	/** Hedefi görürken, siperde değilse her kararda sipere gitme olasılığı (0-1). Düşük = saldırgan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CoverSeekChance = 0.35f;

	/** Baskılanma bunun üstündeyse mutlaka sipere gider (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SuppressionCoverThreshold = 0.35f;

	/** Bir arkadaşı hedefle çatışırken her kararda yandan dolanma olasılığı (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FlankChance = 0.12f;

	/** Siperdeyken kenardan bakmaya çıkma olasılığı (0-1, her kararda). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PeekChance = 0.4f;

	/** Hedef gözden kaybolduktan sonra bu süre boyunca son bilinen yere kör ateş açılır (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float BlindFireWindow = 4.0f;

	/** Hedef bu süre görülmezse aramaya çıkılır (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float SearchDelay = 7.0f;

	/** Arama bu kadar sürer; sonra yerine döner (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float SearchDuration = 25.0f;

	/** Araştırılan yere varınca bu kadar bekler ve açıyı tutar (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float InvestigateHoldTime = 6.0f;

	/** Arama sırasında son bilinen yerin çevresinde gezilen yarıçap (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float SearchRadius = 600.0f;

	/** Hedefe varılmış sayılan mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "10.0"))
	float AcceptanceRadius = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision")
	FEGETacticalQuerySettings Tactical;

	// --- Nişan ---

	/** Koşarken ve yürürken nişan hatasının çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim", meta = (ClampMin = "1.0"))
	float MovingErrorScale = 2.2f;

	/** Tam baskılanmada nişan hatasına eklenen çarpan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim", meta = (ClampMin = "0.0"))
	float SuppressionErrorScale = 2.5f;

	/** Tam acıda nişan hatasına eklenen çarpan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim", meta = (ClampMin = "0.0"))
	float PainErrorScale = 1.5f;

	/** Kör ateşte nişan hatasının çarpanı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim", meta = (ClampMin = "1.0"))
	float BlindFireErrorScale = 4.5f;

	/** Hedefi ilk gördükten sonra ateş etmeden önceki tepki süresi (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim", meta = (ClampMin = "0.0"))
	float ReactionTime = 0.45f;

	/** Ateş edilen yükseklik: hedefin zemininden yukarı (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim", meta = (ClampMin = "0.0"))
	float AimHeight = 120.0f;

	// --- Moral ---

	/** Moral denetiminin aralığı (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.1"))
	float MoraleInterval = 2.0f;

	/** Teslim olma eğilimine katkılar (her denetimde olasılık olarak toplanır): kan kaybı, acı, baskılanma, yerde yatan her arkadaş, boş silah. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float SurrenderPerPain = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float SurrenderPerSuppression = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float SurrenderPerDownedAlly = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float SurrenderWhenEmpty = 0.1f;

	/** Oyuncu bu mesafeden yakındaysa ve silahını doğrultmuşsa eklenen katkı. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float SurrenderAtGunpoint = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float GunpointDistance = 500.0f;

	/** Teslim olanın sahte teslim olma olasılığı (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FakeSurrenderChance = 0.25f;

	/** Sahte teslimde silahı çekmeden önceki en kısa ve en uzun bekleme (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float FakeSurrenderDelayMin = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morale", meta = (ClampMin = "0.0"))
	float FakeSurrenderDelayMax = 7.0f;

	// --- Bildirim ve kapı ---

	/** Bağırmanın gürültüsü ve duyulduğu mesafe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Callout", meta = (ClampMin = "0.0"))
	float CalloutLoudness = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Callout", meta = (ClampMin = "0.0"))
	float CalloutRange = 2500.0f;

	/** İki bağırma arasındaki en kısa süre (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Callout", meta = (ClampMin = "0.0"))
	float CalloutCooldown = 3.0f;

	/** Önündeki kapıyı fark ettiği mesafe (cm) ve iki kapı denemesi arasındaki süre (saniye). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "10.0"))
	float DoorProbeDistance = 130.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door", meta = (ClampMin = "0.1"))
	float DoorInteractInterval = 1.2f;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	UFUNCTION()
	void HandlePerception(AActor* Actor, FAIStimulus Stimulus);

	void HandleDamaged(const FEGEDamageInfo& Info);
	void HandleVitalStateChanged(EEGEVitalState OldState, EEGEVitalState NewState);

	void SetState(EEGEEnemyState NewState);
	void SetCombatAction(EEGECombatAction NewAction);
	void Say(EEGECallout Callout);

	void TickSenses();
	void TickInvestigate(float DeltaSeconds);
	void TickCombat(float DeltaSeconds);
	void TickSearch(float DeltaSeconds);
	void TickFakeSurrender(float DeltaSeconds);
	void TickDoors(float DeltaSeconds);

	void DecideCombatAction();
	void UpdateMorale();
	void UpdateFire();
	void Surrender();

	bool NavigateTo(const FVector& Location, bool bSprint);
	bool HasArrived() const;
	bool CanSeeTarget() const;

	/**
	 * Hedef görülebilecek kadar aydınlık mı? Karanlıktaki hedef ancak çok yakından, feneri yanıyorsa,
	 * az önce ateş ettiyse ya da yanan bir lambanın ışığındaysa görülür. Şalteri indirmenin anlamı budur.
	 */
	bool IsIlluminated(const AActor* TargetActor) const;
	bool IsAllyEngaging() const;
	int32 CountDownedAllies() const;
	float GetAimErrorScale() const;
	FVector GetChestLocation() const;
	FVector GetTargetAimLocation() const;

	/** Hedefi (yeniden) öğrenir. */
	void AcquireTarget(AActor* NewTarget, const FVector& Location);
	void RememberLocation(const FVector& Location);

	UPROPERTY(VisibleAnywhere, Category = "Perception")
	TObjectPtr<UAIPerceptionComponent> Perception;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Damage> DamageConfig;

	UPROPERTY(Transient)
	TObjectPtr<AEGEEnemyCharacter> Enemy;

	EEGEEnemyState State = EEGEEnemyState::Idle;
	EEGECombatAction CombatAction = EEGECombatAction::Engage;

	TWeakObjectPtr<AActor> Target;
	FVector LastKnownLocation = FVector::ZeroVector;
	bool bHasLastKnownLocation = false;
	bool bTargetVisible = false;

	FVector HomeLocation = FVector::ZeroVector;
	FVector MoveGoal = FVector::ZeroVector;
	FVector CoverLocation = FVector::ZeroVector;
	bool bHasCover = false;
	bool bPreferRightFlank = true;

	/** Siperin kenarından kör ateş açılabiliyor mu ve silahın gövdeye göre yana uzatılacağı yer. */
	bool bCanBlindFire = false;
	FVector BlindFireOffset = FVector::ZeroVector;

	float TimeSinceTargetSeen = 0.0f;
	float TimeSinceTargetAcquired = 0.0f;
	float TimeInState = 0.0f;
	float DecisionTimer = 0.0f;
	float MoraleTimer = 0.0f;
	float SenseTimer = 0.0f;
	float DoorTimer = 0.0f;
	float HoldTimer = 0.0f;
	float FakeSurrenderTimer = 0.0f;
	double LastCalloutTime = -1000.0;
};
