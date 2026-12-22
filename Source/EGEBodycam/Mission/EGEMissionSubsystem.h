// EGE Bodycam - görev akışı.

#pragma once

#include "CoreMinimal.h"
#include "Mission/EGEMissionTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "EGEMissionSubsystem.generated.h"

class APawn;

DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnMissionPhaseChanged, EEGEMissionPhase);

/**
 * Haritadaki görevi yürütür: bilgilendirme → giriş → temizlik → rehine → çıkış.
 *
 * Görev haritadaki aktörlerden okunur; ayrı bir görev asset'i yoktur:
 *   - AEGEMissionZone (Extraction) varsa haritada görev vardır. Yoksa alt sistem etkisizdir.
 *   - AEGEEnemyCharacter'ların hepsi etkisiz (yerde ya da kelepçeli) olunca temizlik biter.
 *   - AEGEHostage'ların hepsi güvene alınınca rehine aşaması biter. Biri ölürse görev başarısız olur.
 *   - Oyuncunun bilinci kapanırsa görev başarısız olur.
 *
 * Oyuncuya her aşama telsiz altyazısıyla bildirilir (GetCaption); gövde kamerası damgası bunu ekranın altında gösterir.
 */
UCLASS()
class EGEBODYCAM_API UEGEMissionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	UFUNCTION(BlueprintPure, Category = "EGE|Mission")
	EEGEMissionPhase GetPhase() const { return Phase; }

	UFUNCTION(BlueprintPure, Category = "EGE|Mission")
	EEGEMissionFailure GetFailure() const { return Failure; }

	/** Görevin başından bu yana geçen süre (saniye). */
	UFUNCTION(BlueprintPure, Category = "EGE|Mission")
	float GetElapsedTime() const { return ElapsedTime; }

	/** Etkisiz hale getirilen ve bunlardan tutuklanan şüpheli sayısı; haritadaki toplam. */
	void GetSuspectCounts(int32& OutTotal, int32& OutNeutralized, int32& OutArrested) const;

	/** Gösterilecek bir telsiz altyazısı varsa metnini verir. */
	bool GetCaption(FString& OutText) const;

	FEGEOnMissionPhaseChanged OnPhaseChanged;

private:
	void SetPhase(EEGEMissionPhase NewPhase);
	void Fail(EEGEMissionFailure Reason);
	void ShowCaption(const FString& Text);
	void Evaluate();

	const APawn* GetPlayerPawn() const;
	bool IsPlayerInZone(EEGEMissionZoneType ZoneType, bool& bOutZoneExists) const;
	bool AreAllHostagesSecured(bool& bOutAnyLost) const;

	EEGEMissionPhase Phase = EEGEMissionPhase::Inactive;
	EEGEMissionFailure Failure = EEGEMissionFailure::None;

	float ElapsedTime = 0.0f;
	float TimeInPhase = 0.0f;
	float CheckTimer = 0.0f;
	bool bHostageCaptionShown = false;
	bool bRestartRequested = false;

	FString CaptionText;
	float CaptionTimeRemaining = 0.0f;
};
