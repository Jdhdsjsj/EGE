// EGE Bodycam - C++ içinde tanımlı Input Action ve Mapping Context'ler.

#include "Input/EGEInputSubsystem.h"

#include "EGEBodycam.h"
#include "Input/EGEInputSettings.h"

#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace EGEInputActions
{
	const FName Move(TEXT("IA_Move"));
	const FName Look(TEXT("IA_Look"));
	const FName Sprint(TEXT("IA_Sprint"));
	const FName SlowWalk(TEXT("IA_SlowWalk"));
	const FName Crouch(TEXT("IA_Crouch"));
	const FName Prone(TEXT("IA_Prone"));
	const FName LeanLeft(TEXT("IA_LeanLeft"));
	const FName LeanRight(TEXT("IA_LeanRight"));
	const FName Interact(TEXT("IA_Interact"));
	const FName Kick(TEXT("IA_Kick"));
	const FName Adjust(TEXT("IA_Adjust"));
	const FName Fire(TEXT("IA_Fire"));
	const FName Aim(TEXT("IA_Aim"));
	const FName Reload(TEXT("IA_Reload"));
	const FName LowReady(TEXT("IA_LowReady"));
	const FName FireMode(TEXT("IA_FireMode"));
	const FName Flashlight(TEXT("IA_Flashlight"));
	const FName Laser(TEXT("IA_Laser"));
	const FName Bandage(TEXT("IA_Bandage"));
	const FName Tourniquet(TEXT("IA_Tourniquet"));
}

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

	MoveAction = CreateAction(this, EGEInputActions::Move, EInputActionValueType::Axis2D);
	LookAction = CreateAction(this, EGEInputActions::Look, EInputActionValueType::Axis2D);

	DefaultContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));
	DefaultContextPriority = Settings->DefaultContextPriority;

	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveForwardKey, /*bForwardAxis*/ true, /*bNegate*/ false);
	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveBackwardKey, /*bForwardAxis*/ true, /*bNegate*/ true);
	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveRightKey, /*bForwardAxis*/ false, /*bNegate*/ false);
	MapMoveKey(*DefaultContext, MoveAction, Settings->MoveLeftKey, /*bForwardAxis*/ false, /*bNegate*/ true);

	MapLookMouse(*DefaultContext, LookAction, Settings->LookSensitivity, Settings->bInvertLookY);

	AddKeyAction(EGEInputActions::Sprint, Settings->SprintKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::SlowWalk, Settings->SlowWalkKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Crouch, Settings->CrouchKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Prone, Settings->ProneKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::LeanLeft, Settings->LeanLeftKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::LeanRight, Settings->LeanRightKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Interact, Settings->InteractKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Kick, Settings->KickKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Adjust, Settings->AdjustAxisKey, /*bAxis*/ true);
	AddKeyAction(EGEInputActions::Fire, Settings->FireKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Aim, Settings->AimKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Reload, Settings->ReloadKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::LowReady, Settings->LowReadyKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::FireMode, Settings->FireModeKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Flashlight, Settings->FlashlightKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Laser, Settings->LaserKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Bandage, Settings->BandageKey, /*bAxis*/ false);
	AddKeyAction(EGEInputActions::Tourniquet, Settings->TourniquetKey, /*bAxis*/ false);

	UE_LOG(LogEGE, Log, TEXT("[Input] IMC_Default built in C++ (%d actions)."), Actions.Num() + 2);
}

void UEGEInputSubsystem::AddKeyAction(const FName ActionName, const FKey& Key, const bool bAxis)
{
	UInputAction* Action = CreateAction(this, ActionName, bAxis ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean);
	Actions.Add(ActionName, Action);

	if (Key.IsValid())
	{
		DefaultContext->MapKey(Action, Key);
	}
	else
	{
		UE_LOG(LogEGE, Warning, TEXT("[Input] '%s' has no key assigned in Project Settings > Game > EGE Input."), *ActionName.ToString());
	}
}

const UInputAction* UEGEInputSubsystem::GetAction(const FName ActionName) const
{
	if (ActionName == EGEInputActions::Move)
	{
		return MoveAction;
	}
	if (ActionName == EGEInputActions::Look)
	{
		return LookAction;
	}

	const TObjectPtr<UInputAction>* Found = Actions.Find(ActionName);
	return Found != nullptr ? Found->Get() : nullptr;
}

void UEGEInputSubsystem::Deinitialize()
{
	MoveAction = nullptr;
	LookAction = nullptr;
	Actions.Empty();
	DefaultContext = nullptr;

	Super::Deinitialize();
}
