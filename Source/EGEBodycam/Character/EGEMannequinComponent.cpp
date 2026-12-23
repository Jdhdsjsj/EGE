// EGE Bodycam - insan figürü bileşeni.

#include "Character/EGEMannequinComponent.h"

#include "Character/EGECharacterVisualSettings.h"
#include "EGEBodycam.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"

UEGEMannequinComponent::UEGEMannequinComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// Mermi ve hareket çarpışması kapsülde; gövde yalnızca görseldir.
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
}

void UEGEMannequinComponent::BeginPlay()
{
	Super::BeginPlay();

	const UEGECharacterVisualSettings* Settings = GetDefault<UEGECharacterVisualSettings>();
	const FSoftObjectPath& MeshPath = bUseAlternateBody ? Settings->AlternateBodyMesh : Settings->BodyMesh;
	USkeletalMesh* Body = Cast<USkeletalMesh>(MeshPath.TryLoad());
	if (Body == nullptr)
	{
		UE_LOG(LogEGE, Warning, TEXT("[Mannequin] Body mesh '%s' not found; %s keeps its placeholder shape. Run Tools/Bootstrap.ps1 to copy the engine mannequin pack."),
			*MeshPath.ToString(), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	const bool bArmed = Stance == EEGEMannequinStance::Armed;
	IdleClip = Cast<UAnimSequenceBase>((bArmed ? Settings->ArmedIdle : Settings->UnarmedIdle).TryLoad());
	WalkClip = Cast<UAnimSequenceBase>((bArmed ? Settings->ArmedWalk : Settings->UnarmedWalk).TryLoad());
	JogClip = Cast<UAnimSequenceBase>((bArmed ? Settings->ArmedJog : Settings->UnarmedJog).TryLoad());
	DeathClip = Cast<UAnimSequenceBase>(Settings->Death.TryLoad());

	SetSkeletalMeshAsset(Body);
	SetRelativeRotation(FRotator(0.0, Settings->MeshYaw, 0.0));
	if (bApplyPaint)
	{
		SetVectorParameterValueOnMaterials(Settings->PaintParameter, FVector(Paint.R, Paint.G, Paint.B));
	}
	bReady = true;

	PlayClip(IdleClip, true);
}

void UEGEMannequinComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AActor* Owner = GetOwner();
	if (!bReady || Owner == nullptr)
	{
		return;
	}

	// Ayaklar kapsülün tabanında kalır: duruş değişip kapsül kısalınca gövde zemine gömülmez.
	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		const double FootZ = -Character->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
		if (!FMath::IsNearlyEqual(GetRelativeLocation().Z, FootZ))
		{
			SetRelativeLocation(FVector(0.0, 0.0, FootZ));
		}
	}

	if (bDead)
	{
		return;
	}

	const UEGECharacterVisualSettings* Settings = GetDefault<UEGECharacterVisualSettings>();
	const float Speed = static_cast<float>(Owner->GetVelocity().Size2D());

	UAnimSequenceBase* Wanted = IdleClip;
	if (Speed > Settings->JogSpeedThreshold && JogClip != nullptr)
	{
		Wanted = JogClip;
	}
	else if (Speed > Settings->WalkSpeedThreshold && WalkClip != nullptr)
	{
		Wanted = WalkClip;
	}
	PlayClip(Wanted, true);
}

void UEGEMannequinComponent::PlayDeath()
{
	if (!bReady || bDead)
	{
		return;
	}
	bDead = true;
	SetComponentTickEnabled(true);
	if (DeathClip != nullptr)
	{
		CurrentClip = DeathClip;
		PlayAnimation(DeathClip, false);
	}
}

void UEGEMannequinComponent::PlayClip(UAnimSequenceBase* Clip, const bool bLoop)
{
	if (Clip == nullptr || Clip == CurrentClip)
	{
		return;
	}
	CurrentClip = Clip;
	PlayAnimation(Clip, bLoop);
}
