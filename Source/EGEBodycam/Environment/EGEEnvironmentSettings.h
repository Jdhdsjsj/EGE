// EGE Bodycam - çevre ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Engine/DeveloperSettings.h"
#include "EGEEnvironmentSettings.generated.h"

/** Bir yüzey türünün görünüşü: M_Surface materyalinin parametreleri. */
USTRUCT(BlueprintType)
struct FEGESurfaceLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor Tint = FLinearColor(0.38f, 0.37f, 0.35f);

	/** Pürüzlülük aralığı: iri desen bu iki değer arasında gezdirir (0 = ayna, 1 = mat). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RoughnessMin = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RoughnessMax = 0.95f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Metallic = 0.0f;

	/** İri lekelerin ve ince dokunun dünya uzayındaki sıklığı (1/cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0"))
	float MacroScale = 0.004f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0"))
	float FineScale = 0.08f;

	/** Desenin rengi ne kadar koyulaştırdığı (0 = düz renk). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MacroContrast = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FineContrast = 0.15f;
};

/**
 * Editörde: Project Settings > Game > EGE Environment.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGEEnvironmentSettings]
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Environment"))
class EGEBODYCAM_API UEGEEnvironmentSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UEGEEnvironmentSettings();

	/** Yüzey türünün görünüşünü döndürür; tabloda yoksa varsayılan (beton) görünüş. */
	const FEGESurfaceLook& GetLook(EPhysicalSurface Surface) const;

	/**
	 * Yapı bloklarının materyali: doku kullanmaz, dünya uzayında gürültüyle renk ve pürüzlülük üretir.
	 * Tools/Editor/build_materials.py üretir; yoksa bloklar motorun varsayılan gri materyaliyle görünür.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Materials", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	FSoftObjectPath SurfaceMaterial = FSoftObjectPath(TEXT("/Game/EGE/Materials/M_Surface.M_Surface"));

	/** Yüzey türü başına görünüş. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Materials")
	TMap<TEnumAsByte<EPhysicalSurface>, FEGESurfaceLook> SurfaceLooks;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Materials")
	FEGESurfaceLook DefaultLook;

	/** Kırılabilir camın materyali. Tools/Editor/build_materials.py üretir; yoksa cam opak görünür ama çalışır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Materials", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	FSoftObjectPath GlassMaterial = FSoftObjectPath(TEXT("/Game/EGE/Materials/M_Glass.M_Glass"));
};
