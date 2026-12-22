// EGE Bodycam - oyuncu denetleyicisi.

#include "Core/EGEPlayerController.h"

#include "EGEBodycam.h"
#include "Input/EGEInputSubsystem.h"
#include "UI/EGEBodycamOverlayWidget.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Misc/App.h"

namespace
{
	// Damga, sonradan eklenebilecek tam ekran katmanların (ör. brifing) altında kalır.
	constexpr int32 BodycamOverlayZOrder = 0;
}

void AEGEPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// Arayüzsüz çalıştırmalarda (-nullrhi doğrulama koşusu) çizilecek ekran yoktur.
	if (!IsLocalPlayerController() || !FApp::CanEverRender())
	{
		return;
	}

	BodycamOverlay = CreateWidget<UEGEBodycamOverlayWidget>(this, UEGEBodycamOverlayWidget::StaticClass());
	if (BodycamOverlay != nullptr)
	{
		BodycamOverlay->AddToViewport(BodycamOverlayZOrder);
		UE_LOG(LogEGE, Log, TEXT("[Bodycam] Overlay added to viewport."));
	}
}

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
