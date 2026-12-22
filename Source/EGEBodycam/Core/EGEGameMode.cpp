// EGE Bodycam - varsayılan oyun modu.

#include "Core/EGEGameMode.h"

#include "Character/EGECharacter.h"
#include "Core/EGEPlayerController.h"

AEGEGameMode::AEGEGameMode()
{
	DefaultPawnClass = AEGECharacter::StaticClass();
	PlayerControllerClass = AEGEPlayerController::StaticClass();

	// Arcade HUD yok: nişangâh, can barı, mermi sayacı çizen bir HUD sınıfı atanmaz.
	HUDClass = nullptr;
}
