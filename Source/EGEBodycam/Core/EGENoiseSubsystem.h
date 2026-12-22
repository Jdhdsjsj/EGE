// EGE Bodycam - oyun içi gürültü olayları.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EGENoiseSubsystem.generated.h"

class AActor;

/** Gürültü türleri. Yapay zekâ tepkisini, ses sistemi çalınacak sesi buna göre seçer. */
UENUM(BlueprintType)
enum class EEGENoiseType : uint8
{
	Footstep,
	DoorCreak,
	DoorSlam,
	DoorRattle,
	DoorBreach,
	Gunshot,
	BulletImpact,
	ShellCasing,
	Voice,
	Equipment
};

/** Tek bir gürültü olayı. */
USTRUCT(BlueprintType)
struct FEGENoiseEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	EEGENoiseType Type = EEGENoiseType::Footstep;

	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	FVector Location = FVector::ZeroVector;

	/** 0 = duyulmaz, 1 = normal konuşma düzeyi, daha yükseği silah sesi gibi olaylar. */
	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	float Loudness = 0.0f;

	/** Bu mesafenin ötesinde hiç duyulmaz (cm). */
	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	float MaxRange = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Noise")
	TObjectPtr<AActor> Instigator;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FEGEOnNoise, const FEGENoiseEvent&);

/**
 * Oyundaki tüm gürültüler buradan geçer. Tek çağrı iki yere gider:
 *   - Yapay zekânın işitme algısı (AI Perception, Hearing)
 *   - OnNoise temsilcisi (Faz 6'da ses sistemi bunu dinleyip sesi çalar)
 *
 * Kullanım: UEGENoiseSubsystem::Report(this, EEGENoiseType::DoorSlam, Location, Loudness, MaxRange, Instigator);
 */
UCLASS()
class EGEBODYCAM_API UEGENoiseSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Bir gürültü olayı bildirir. Loudness sıfır ya da altındaysa hiçbir şey yapmaz. */
	static void Report(const UObject* WorldContextObject, EEGENoiseType Type, const FVector& Location, float Loudness, float MaxRange, AActor* Instigator);

	/** Gürültü türünün AI Perception etiketi (ör. "Noise.DoorSlam"). */
	static FName GetNoiseTag(EEGENoiseType Type);

	FEGEOnNoise OnNoise;
};
