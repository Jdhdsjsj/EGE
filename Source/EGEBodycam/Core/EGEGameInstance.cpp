// EGE Bodycam - oyun örneği (GameInstance).

#include "Core/EGEGameInstance.h"

#include "Core/EGEProjectValidation.h"

void UEGEGameInstance::Init()
{
	Super::Init();

	EGEValidation::ValidateProjectConfig();
}
