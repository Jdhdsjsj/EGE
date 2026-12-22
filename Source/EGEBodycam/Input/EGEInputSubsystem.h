// EGE Bodycam - C++ içinde tanımlı Input Action ve Mapping Context'ler.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "EGEInputSubsystem.generated.h"

class UInputAction;
class UInputMappingContext;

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

	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	const UInputMappingContext* GetDefaultContext() const { return DefaultContext; }

	UFUNCTION(BlueprintPure, Category = "EGE|Input")
	int32 GetDefaultContextPriority() const { return DefaultContextPriority; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DefaultContext;

	int32 DefaultContextPriority = 0;
};
