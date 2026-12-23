// EGE Bodycam - oyun örneği (GameInstance).

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "EGEGameInstance.generated.h"

/**
 * Oyun açıldığında (PIE dahil) proje yapılandırmasını denetler.
 *
 * Duman testi: komut satırında -EGESmoke=<saniye> verilirse oyun o kadar çalışır, eşit aralıklarla ekran görüntüsü
 * alır ve kendiliğinden kapanır. Görüntüler -EGESmokeDir=<klasör> ile verilen klasöre, verilmezse
 * Saved/EGE/Smoke altına yazılır. Tools/SmokeTest.ps1 bunu kullanır; normal oyunda etkisi yoktur.
 */
UCLASS()
class EGEBODYCAM_API UEGEGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void OnStart() override;

private:
	void BeginSmokeTest(float DurationSeconds);
	void CaptureSmokeShot();
	void EndSmokeTest();

	FTimerHandle SmokeShotTimer;
	FTimerHandle SmokeEndTimer;
	FString SmokeDirectory;
	int32 SmokeShotIndex = 0;
};
