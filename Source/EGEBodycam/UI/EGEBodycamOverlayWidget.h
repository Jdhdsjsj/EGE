// EGE Bodycam - diegetik ekran damgası.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EGEBodycamOverlayWidget.generated.h"

class UTextBlock;

/**
 * Ekranın sağ üst köşesindeki gövde kamerası damgası. Oyundaki tek arayüz budur:
 * nişangâh, can barı, mermi sayacı, minimap ve isabet işareti yoktur.
 *
 *     * REC   BAT 87%
 *     2026-12-22 20:51:07 +0300
 *     UNIT: TACT-04
 *     AXON-SIM CAM 02
 *
 * Tek istisna, şarjör kontrolünden sonra ekranın altında kısa süre görünen kaba doluluk yazısıdır
 * ("MAG: ABOUT HALF"); Project Settings > Game > EGE Weapons altından kapatılabilir.
 *
 * Widget Blueprint'i yoktur; ağaç RebuildWidget içinde C++ ile kurulur.
 * Metinler ve renkler: Project Settings > Game > EGE Bodycam > Overlay.
 */
UCLASS()
class EGEBODYCAM_API UEGEBodycamOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildWidgetTree();
	UTextBlock* CreateLine(FName Name, const FLinearColor& Color) const;
	void RefreshTimestamp();
	void RefreshBattery();
	void RefreshMagazineCheck();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RecDotText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BatteryText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TimestampText;

	/** Ekranın altında, şarjör kontrolünün sonucunu gösteren geçici satır. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MagazineCheckText;

	/** Yazısı en son gösterilen şarjör kontrolünün zamanı (dünya saniyesi). */
	double ShownMagazineCheckTime = -1.0;

	/** Kaydın başlamasından bu yana geçen süre (saniye). */
	float ElapsedSeconds = 0.0f;

	/** En son yazılan saniye; metin yalnızca saniye değiştiğinde yenilenir. */
	int32 LastShownSecond = INDEX_NONE;

	/** En son yazılan pil yüzdesi. */
	int32 LastShownBattery = INDEX_NONE;
};
