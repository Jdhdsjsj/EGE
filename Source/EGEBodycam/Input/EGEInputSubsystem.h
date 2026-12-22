// EGE Bodycam - C++ içinde tanımlı Input Action ve Mapping Context'ler.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "EGEInputSubsystem.generated.h"

class UInputAction;
class UInputMappingContext;

/** Kodla üretilen Input Action'ların adları. GetAction ile bu adlar kullanılır. */
namespace EGEInputActions
{
	EGEBODYCAM_API extern const FName Move;
	EGEBODYCAM_API extern const FName Look;
	EGEBODYCAM_API extern const FName Sprint;
	EGEBODYCAM_API extern const FName SlowWalk;
	EGEBODYCAM_API extern const FName Crouch;
	EGEBODYCAM_API extern const FName Prone;
	EGEBODYCAM_API extern const FName LeanLeft;
	EGEBODYCAM_API extern const FName LeanRight;
	EGEBODYCAM_API extern const FName Interact;
	EGEBODYCAM_API extern const FName Kick;
	EGEBODYCAM_API extern const FName Adjust;
	EGEBODYCAM_API extern const FName Fire;
	EGEBODYCAM_API extern const FName Aim;
	EGEBODYCAM_API extern const FName Reload;
	EGEBODYCAM_API extern const FName LowReady;
	EGEBODYCAM_API extern const FName FireMode;
	EGEBODYCAM_API extern const FName Flashlight;
	EGEBODYCAM_API extern const FName Laser;
	EGEBODYCAM_API extern const FName Bandage;
	EGEBODYCAM_API extern const FName Tourniquet;
}

/**
 * Oyunun tüm Input Action'larını ve varsayılan Mapping Context'ini kodda üretir ve sahiplenir.
 * Editörde IA_ / IMC_ asset'i oluşturmak gerekmez; tuşlar UEGEInputSettings'ten okunur.
 *
 * Her yerel oyuncu için motor tarafından otomatik oluşturulur:
 *   LocalPlayer->GetSubsystem<UEGEInputSubsystem>()
 */
UCLASS()
class EGEBODYCAM_API UEGEInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 2B hareket ekseni: X = sağ (+) / sol (-), Y = ileri (+) / geri (-). */
	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	const UInputAction* GetMoveAction() const { return MoveAction; }

	/** 2B bakış ekseni: X = sağa dönüş, Y = dikey bakış (hassasiyet ve ters çevirme uygulanmış). */
	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	const UInputAction* GetLookAction() const { return LookAction; }

	/** Adıyla bir eylemi döndürür (EGEInputActions). Yoksa nullptr. */
	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	const UInputAction* GetAction(FName ActionName) const;

	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	const UInputMappingContext* GetDefaultContext() const { return DefaultContext; }

	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	int32 GetDefaultContextPriority() const { return DefaultContextPriority; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	/** Tek tuşa bağlı bir eylem (düğme ya da tek eksen) üretir ve varsayılan bağlama ekler. */
	void AddKeyAction(FName ActionName, const FKey& Key, bool bAxis);

	/** Move ve Look dışındaki tüm eylemler. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UInputAction>> Actions;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DefaultContext;

	int32 DefaultContextPriority = 0;
};
