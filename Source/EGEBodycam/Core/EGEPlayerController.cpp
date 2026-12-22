// EGE Bodycam - oyuncu denetleyicisi.

#include "Core/EGEPlayerController.h"

#include "EGEBodycam.h"
#include "Input/EGEInputSubsystem.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"

void AEGEPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!IsLocalPlayerController())
	{
		return;
	}

	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UEnhancedInputLocalPlayerSubsystem* EnhancedInput = LocalPlayer != nullptr ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	const UEGEInputSubsystem* InputSet = LocalPlayer != nullptr ? LocalPlayer->GetSubsystem<UEGEInputSubsystem>() : nullptr;

	if (EnhancedInput == nullptr || InputSet == nullptr || InputSet->GetDefaultContext() == nullptr)
	{
		UE_LOG(LogEGE, Error, TEXT("[Input] Enhanced Input is not available. Check Config/DefaultInput.ini (DefaultPlayerInputClass, DefaultInputComponentClass)."));
		return;
	}

	EnhancedInput->AddMappingContext(InputSet->GetDefaultContext(), InputSet->GetDefaultContextPriority());
	UE_LOG(LogEGE, Log, TEXT("[Input] Default mapping context applied (priority %d)."), InputSet->GetDefaultContextPriority());
}
