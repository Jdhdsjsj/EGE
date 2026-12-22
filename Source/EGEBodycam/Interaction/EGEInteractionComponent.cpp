// EGE Bodycam - oyuncunun etkileşim bileşeni.

#include "Interaction/EGEInteractionComponent.h"

#include "Camera/EGECameraMotionComponent.h"
#include "Core/EGECollision.h"
#include "Interaction/EGEInteractable.h"
#include "Movement/EGECharacterMovementComponent.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UEGEInteractionComponent::UEGEInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UEGEInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* Owner = GetOwner();
	Camera = Owner != nullptr ? Owner->FindComponentByClass<UCameraComponent>() : nullptr;
}

IEGEInteractable* UEGEInteractionComponent::FindTarget(const float Distance) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || Camera == nullptr)
	{
		return nullptr;
	}

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * Distance;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EGEInteraction), false, GetOwner());

	// Etkileşim kanalına yalnızca etkileşilebilir nesneler yanıt verir.
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Start, End, EGECollision::Interaction, Params))
	{
		return nullptr;
	}

	AActor* HitActor = Hit.GetActor();
	IEGEInteractable* Interactable = Cast<IEGEInteractable>(HitActor);
	if (Interactable == nullptr)
	{
		return nullptr;
	}

	// Duvarın ardındaki nesneye uzanılamaz: araya başka bir şey giriyorsa etkileşim yok.
	FHitResult Blocker;
	if (World->LineTraceSingleByChannel(Blocker, Start, Hit.ImpactPoint, ECC_Visibility, Params) && Blocker.GetActor() != HitActor)
	{
		return nullptr;
	}

	return Interactable;
}

void UEGEInteractionComponent::Interact()
{
	if (IEGEInteractable* Target = FindTarget(ReachDistance))
	{
		Target->Interact(GetOwner());
	}
}

void UEGEInteractionComponent::Adjust(const float WheelSteps)
{
	if (FMath::IsNearlyZero(WheelSteps))
	{
		return;
	}

	if (IEGEInteractable* Target = FindTarget(ReachDistance))
	{
		Target->AdjustInteraction(GetOwner(), WheelSteps);
	}
}

void UEGEInteractionComponent::Kick()
{
	const UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (World == nullptr || Owner == nullptr)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	if (bHasKicked && Now - LastKickTime < KickCooldown)
	{
		return;
	}

	IEGEInteractable* Target = FindTarget(KickDistance);
	if (Target == nullptr || !Target->ForceInteract(Owner))
	{
		return;
	}
	LastKickTime = Now;
	bHasKicked = true;

	// Tekmenin bedeli: dayanıklılık ve kendi kameranda bir sarsıntı.
	if (UEGECharacterMovementComponent* Movement = Owner->FindComponentByClass<UEGECharacterMovementComponent>())
	{
		Movement->ConsumeStamina(KickStaminaCost);
	}
	if (UEGECameraMotionComponent* Motion = Owner->FindComponentByClass<UEGECameraMotionComponent>())
	{
		Motion->AddRotationImpulse(FRotator(KickCameraImpulse, 0.0, 0.0));
		Motion->AddTrauma(KickCameraTrauma);
	}
}
