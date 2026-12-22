// EGE Bodycam - yay-sönümleyici (spring-damper) matematiği.

#pragma once

#include "CoreMinimal.h"
#include "EGESpring.generated.h"

/** Bir yay-sönümleyicinin ayarları. Kamera sarsıntısı ve (Faz 4'te) silah ataleti bu yapıyı kullanır. */
USTRUCT(BlueprintType)
struct FEGESpringSettings
{
	GENERATED_BODY()

	/** Doğal frekans (Hz). Yüksek değer sert ve hızlı, düşük değer gevşek ve ağır bir yay verir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring", meta = (ClampMin = "0.1", ClampMax = "60.0"))
	float Frequency = 4.0f;

	/** Sönüm oranı. 1 = salınmadan oturur (kritik), 1'den küçük = salınarak oturur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spring", meta = (ClampMin = "0.05", ClampMax = "2.0"))
	float DampingRatio = 0.6f;
};

/**
 * Üç eksenli yay-sönümleyici durumu.
 * Hedefe doğru çekilir, AddImpulse ile anlık hız darbesi alır (geri tepme, ayak basışı, şok dalgası).
 */
struct FEGEVectorSpring
{
	FVector Value = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;

	void AddImpulse(const FVector& DeltaVelocity)
	{
		Velocity += DeltaVelocity;
	}

	void Reset()
	{
		Value = FVector::ZeroVector;
		Velocity = FVector::ZeroVector;
	}

	/** Yayı DeltaTime kadar ilerletir. Kare hızı düşse de kararlı kalması için alt adımlara böler. */
	void Step(const FEGESpringSettings& Settings, const FVector& Target, const float DeltaTime)
	{
		// Yarı-örtük Euler, açısal frekans x adım <= bu sınırda kaldıkça kararlıdır.
		constexpr float MaxPhasePerStep = 0.5f;
		constexpr int32 MaxSubSteps = 32;

		if (DeltaTime <= 0.0f)
		{
			return;
		}

		const float Omega = 2.0f * UE_PI * FMath::Max(Settings.Frequency, UE_KINDA_SMALL_NUMBER);
		const float Damping = 2.0f * Settings.DampingRatio * Omega;
		const int32 SubSteps = FMath::Clamp(FMath::CeilToInt(DeltaTime * Omega / MaxPhasePerStep), 1, MaxSubSteps);
		const float StepTime = DeltaTime / static_cast<float>(SubSteps);

		for (int32 Index = 0; Index < SubSteps; ++Index)
		{
			const FVector Acceleration = (Target - Value) * (Omega * Omega) - Velocity * Damping;
			Velocity += Acceleration * StepTime;
			Value += Velocity * StepTime;
		}
	}
};
