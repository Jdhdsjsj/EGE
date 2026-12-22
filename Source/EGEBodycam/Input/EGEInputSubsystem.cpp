// EGE Bodycam - C++ içinde tanımlı Input Action ve Mapping Context'ler.

#include "Input/EGEInputSubsystem.h"

#include "EGEBodycam.h"
#include "Input/EGEInputSettings.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* CreateAction(UObject* Outer, const FName Name, const EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = ValueType;
		return Action;
	}

	/**
	 * Tek eksenli bir tuşu 2B hareket eksenine bağlar.
	 * Bir tuş basılıyken (1, 0, 0) üretir; Negate bunu (-1, 0, 0), Swizzle ise X'i Y'ye taşıyarak ileri/geri eksenine çevirir.
	 */
	void MapMoveKey(UInputMappingContext& Context, const UInputAction* Action, const FKey& Key, const bool bForwardAxis, const bool bNegate)
	{
		if (!Key.IsValid())
		{
			UE_LOG(LogEGE, Warning, TEXT("[Input] A movement key is unassigned in Project Settings > Game > EGE Input."));
			return;
		}

		FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, Key);

		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(&Context));
		}

		if (bForwardAxis)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(&Context);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
	}

	/**
	 * Fareyi 2B bakış eksenine bağlar.
	 * Dikey eksen, Unreal şablonlarındaki gibi ters çevrilir (fare ileri = yukarı bak); bInvertY bunu kapatır.
	 */
	void MapLookMouse(UInputMappingContext& Context, const UInputAction* Action, const FVector2D& Sensitivity, const bool bInvertY)
	{
		FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::Mouse2D);

		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(&Context);
		Negate->bX = false;
		Negate->bY = !bInvertY;
		Negate->bZ = false;
		Mapping.Modifiers.Add(Negate);

		UInputModifierScalar* Scalar = NewObject<UInputModifierScalar>(&Context);
		Scalar->Scalar = FVector(Sensitivity.X, Sensitivity.Y, 1.0);
		Mapping.Modifiers.Add(Scalar);
	}
}

void UEGEInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UEGEInputSettings* Settings = GetDefault<UEGEInputSettings>();

	MoveAction = CreateAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = CreateAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D);

	DefaultContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));
	DefaultContextPriority = Settings->DefaultContextPriority;

	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveForwardKey, /*bForwardAxis*/ true, /*bNegate*/ false);
	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveBackwardKey, /*bForwardAxis*/ true, /*bNegate*/ true);
	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveRightKey, /*bForwardAxis*/ false, /*bNegate*/ false);
	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveLeftKey, /*bForwardAxis*/ false, /*bNegate*/ true);

	MapLookMouse(*DefaultContext, LookAction, Settings->LookSensitivity, Settings->bInvertLookY);

	UE_LOG(LogEGE, Log, TEXT("[Input] IMC_Default built in C++ (IA_Move, IA_Look)."));
}

void UEGEInputSubsystem::Deinitialize()
{
	MoveAction = nullptr;
	LookAction = nullptr;
	DefaultContext = nullptr;

	Super::Deinitialize();
}
