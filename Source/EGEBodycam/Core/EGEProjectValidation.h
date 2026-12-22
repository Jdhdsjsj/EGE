// EGE Bodycam - proje yapılandırmasının çalışma anında denetimi.

#pragma once

#include "CoreMinimal.h"

namespace EGEValidation
{
	/**
	 * DefaultEngine.ini ayarlarının C++ tarafının beklediğiyle eşleştiğini denetler:
	 * render özellikleri (Lumen, Nanite, VSM, TSR), fiziksel yüzey türleri ve trace kanalları.
	 * Her satırı LogEGE kategorisine yazar. Shipping derlemesinde hiçbir şey yapmaz.
	 *
	 * @return Bulunan hata sayısı (0 = yapılandırma doğru).
	 */
	EGEBODYCAM_API int32 ValidateProjectConfig();
}
