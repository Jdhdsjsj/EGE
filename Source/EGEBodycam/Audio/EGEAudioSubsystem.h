// EGE Bodycam - ses alt sistemi.

#pragma once

#include "CoreMinimal.h"
#include "Audio/EGEAudioSettings.h"
#include "Subsystems/WorldSubsystem.h"
#include "EGEAudioSubsystem.generated.h"

class APawn;
class UAudioComponent;
class UReverbEffect;
class USoundAttenuation;
class USoundBase;
struct FEGEBulletFlyby;
struct FEGEBulletImpact;
struct FEGENoiseEvent;

/**
 * Oyundaki olayları sese çevirir. Hiçbir oyun sistemi doğrudan ses çalmaz; hepsi olay yayınlar:
 *
 *   - UEGENoiseSubsystem::OnNoise          adım, kapı, silah, kovan, mekanik, bağırma
 *   - UEGEProjectileSubsystem::OnBulletImpact   yüzeye göre isabet, sekme
 *   - UEGEProjectileSubsystem::OnBulletFlyby    ses üstü merminin çatlaması
 *
 * Akustik:
 *   - Her ses dinleyiciye ses hızıyla ulaşır: uzaktaki atışın önce mermisi (çatlama), sonra sesi gelir.
 *   - Uzak silah sesi ayrı, boğuk bir kayıtla çalınır; duvar arkasındaki sesler süzülür.
 *   - Dinleyicinin üstünde tavan varsa iç mekân yankısı, yoksa dış mekân yankısı etkinleşir.
 *   - Adım sesi, ayağın altındaki yüzey türüne göre seçilir.
 *   - Yerel oyuncunun nabzı ve kulak çınlaması sağlık bileşeninden okunur.
 *
 * Ses dosyaları yer tutucudur (Tools/Editor/ege_synth.py ile sentezlenir). Dosya yoksa o ses çalınmaz,
 * bir kez uyarı yazılır; oyun çalışmayı sürdürür.
 */
UCLASS()
class EGEBODYCAM_API UEGEAudioSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	/**
	 * Dünyadaki bir noktada ses çalar.
	 * @param bPropagate true ise ses dinleyiciye ses hızıyla, gecikerek ulaşır.
	 */
	void PlayAt(EEGESound Sound, const FVector& Location, EEGESoundCategory Category, float VolumeScale, bool bPropagate);

	/** Konumsuz (kulak içi) ses: kalp atışı, telsiz. */
	void Play2D(EEGESound Sound, float Volume);

	/** Yağmur şiddeti (0-1). Harita başında ortam aktörü ayarlar. */
	UFUNCTION(BlueprintCallable, Category = "EGE|Audio")
	void SetRainIntensity(float Intensity);

	UFUNCTION(BlueprintPure, Category = "EGE|Audio")
	bool IsListenerIndoors() const { return bIndoors; }

private:
	struct FPendingSound
	{
		EEGESound Sound = EEGESound::Equipment;
		EEGESoundCategory Category = EEGESoundCategory::Small;
		FVector Location = FVector::ZeroVector;
		float Volume = 1.0f;
		float TimeRemaining = 0.0f;
	};

	void HandleNoise(const FEGENoiseEvent& Noise);
	void HandleBulletImpact(const FEGEBulletImpact& Impact);
	void HandleBulletFlyby(const FEGEBulletFlyby& Flyby);

	void PlayNow(EEGESound Sound, const FVector& Location, EEGESoundCategory Category, float Volume);
	USoundBase* GetSound(EEGESound Sound);
	USoundAttenuation* GetAttenuation(EEGESoundCategory Category);
	EEGESound GetFootstepSound(const FVector& Location) const;

	const APawn* GetLocalPawn() const;
	bool GetListenerLocation(FVector& OutLocation) const;

	void UpdateAcoustics();
	void UpdateBody(float DeltaTime);
	void UpdateAmbience(float DeltaTime);

	/** Döngülü, konumsuz bir sesin düzeyini ayarlar; gerekirse bileşeni oluşturur, sıfırda durdurur. */
	void UpdateLoop(TObjectPtr<UAudioComponent>& Component, EEGESound Sound, float Volume);

	TArray<FPendingSound> Pending;

	UPROPERTY(Transient)
	TMap<EEGESound, TObjectPtr<USoundBase>> LoadedSounds;

	UPROPERTY(Transient)
	TMap<EEGESoundCategory, TObjectPtr<USoundAttenuation>> Attenuations;

	UPROPERTY(Transient)
	TObjectPtr<UReverbEffect> InteriorReverb;

	UPROPERTY(Transient)
	TObjectPtr<UReverbEffect> ExteriorReverb;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> TinnitusComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RainComponent;

	/** Dosyası bulunamayan ve uyarısı yazılmış sesler. */
	TSet<EEGESound> MissingSounds;

	bool bIndoors = false;
	bool bAcousticsInitialized = false;
	float AcousticsTimer = 0.0f;
	float HeartbeatTimer = 0.0f;
	float RadioTimer = 0.0f;
	float RainIntensity = 0.0f;
	float RainVolume = 0.0f;
};
