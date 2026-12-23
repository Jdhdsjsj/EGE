// EGE Bodycam - birim dönüşüm sabitleri.

#pragma once

#include "CoreMinimal.h"

/**
 * Birden çok .cpp dosyasının kullandığı birim dönüşümleri.
 *
 * Bu sabitler önce her dosyanın adsız ad alanında ayrı ayrı tanımlıydı. Unreal modülü "unity" olarak, yani tüm
 * .cpp dosyalarını tek çeviri biriminde birleştirerek derlediği için aynı adlar çakıştı (C2374). Dosyalar arası
 * ortak sabitler burada bir kez tanımlanır; adsız ad alanına yalnızca o dosyaya özgü adlar konur.
 */
namespace EGEUnits
{
	/** Unreal birimi santimetredir. */
	inline constexpr float CmPerMeter = 100.0f;

	/** Dakikadaki atım ve nabız gibi "dakikada" verilen değerleri saniyeye çevirmek için. */
	inline constexpr float SecondsPerMinute = 60.0f;
}
