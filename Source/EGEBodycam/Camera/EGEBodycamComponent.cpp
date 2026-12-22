// EGE Bodycam - gövde kamerası bileşeni.

#include "Camera/EGEBodycamComponent.h"

#include "EGEBodycam.h"
#include "Camera/EGEBodycamSettings.h"
#include "Camera/EGECameraMotionComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Scene.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// Lens materyalindeki skaler parametre adları. Tools/Editor/build_lens_material.py ile birebir aynı olmalı.
	const FName ParamDistortionStrength(TEXT("DistortionStrength"));
	const FName ParamDistortionZoom(TEXT("DistortionZoom"));
	const FName ParamChromaticAberration(TEXT("ChromaticAberration"));
	const FName ParamSharpenAmount(TEXT("SharpenAmount"));
	const FName ParamVignetteIntensity(TEXT("VignetteIntensity"));
	const FName ParamVignetteFalloff(TEXT("VignetteFalloff"));
	const FName ParamGrainIntensity(TEXT("GrainIntensity"));
	const FName ParamGrainLowLightBoost(TEXT("GrainLowLightBoost"));
	const FName ParamGrainBrightEV(TEXT("GrainBrightEV"));
	const FName ParamGrainDarkEV(TEXT("GrainDarkEV"));
	const FName ParamGrainSizePixels(TEXT("GrainSizePixels"));

	// Lens materyali yokken motorun yerleşik efektlerine verilen karşılıklar (yaklaşık eşdeğer görünüm için ölçekler).
	constexpr float FallbackFringeScale = 400.0f;
	constexpr float FallbackGrainScale = 12.0f;

	constexpr float FullBlendWeight = 1.0f;
}

UEGEBodycamComponent::UEGEBodycamComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UEGEBodycamComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* Owner = GetOwner();
	Camera = Owner != nullptr ? Owner->FindComponentByClass<UCameraComponent>() : nullptr;
	Motion = Owner != nullptr ? Owner->FindComponentByClass<UEGECameraMotionComponent>() : nullptr;

	if (Camera == nullptr)
	{
		UE_LOG(LogEGE, Error, TEXT("[Bodycam] Owner has no camera component; bodycam is inactive."));
		SetComponentTickEnabled(false);
		return;
	}

	if (Motion != nullptr)
	{
		// Sarsıntı bu karede hesaplandıktan sonra uygulanmalı.
		AddTickPrerequisiteComponent(Motion);
	}

	AttachCameraToBody();
	SetupLensMaterial();
	ApplySettings();
}

void UEGEBodycamComponent::AttachCameraToBody()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character != nullptr ? Character->GetMesh() : nullptr;
	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();

	if (Mesh == nullptr || Mesh->GetSkeletalMeshAsset() == nullptr)
	{
		UE_LOG(LogEGE, Log, TEXT("[Bodycam] No body mesh assigned; camera stays at its capsule offset."));
		return;
	}

	const FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

	if (Mesh->DoesSocketExist(Settings->CameraSocketName))
	{
		Camera->AttachToComponent(Mesh, Rules, Settings->CameraSocketName);
		UE_LOG(LogEGE, Log, TEXT("[Bodycam] Camera attached to socket '%s'."), *Settings->CameraSocketName.ToString());
		return;
	}

	if (Mesh->DoesSocketExist(Settings->CameraFallbackBoneName))
	{
		// Kemik eksenleri iskelete göre değiştiği için kayma kemik uzayında değil, sahibin uzayında verilir.
		Camera->AttachToComponent(Mesh, Rules, Settings->CameraFallbackBoneName);
		const FVector WorldOffset = GetOwner()->GetActorTransform().TransformVectorNoScale(Settings->CameraFallbackWorldOffset);
		Camera->SetWorldLocation(Camera->GetComponentLocation() + WorldOffset);
		UE_LOG(LogEGE, Warning, TEXT("[Bodycam] Socket '%s' not found; camera attached to bone '%s' instead."),
			*Settings->CameraSocketName.ToString(), *Settings->CameraFallbackBoneName.ToString());
		return;
	}

	UE_LOG(LogEGE, Warning, TEXT("[Bodycam] Neither socket '%s' nor bone '%s' exists on the body mesh; camera stays at its capsule offset."),
		*Settings->CameraSocketName.ToString(), *Settings->CameraFallbackBoneName.ToString());
}

void UEGEBodycamComponent::SetupLensMaterial()
{
	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();
	UMaterialInterface* BaseMaterial = Cast<UMaterialInterface>(Settings->LensMaterial.TryLoad());
	if (BaseMaterial == nullptr)
	{
		UE_LOG(LogEGE, Warning, TEXT("[Bodycam] Lens material '%s' not found; using built-in fringe/vignette/grain without barrel distortion. Run Tools/Bootstrap.ps1 to generate it."),
			*Settings->LensMaterial.ToString());
		return;
	}

	LensMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Camera->PostProcessSettings.AddBlendable(LensMaterial.Get(), FullBlendWeight);
	UE_LOG(LogEGE, Log, TEXT("[Bodycam] Lens material applied: %s"), *BaseMaterial->GetName());
}

void UEGEBodycamComponent::SetPoseOffset(const FVector Location, const FRotator Rotation)
{
	PoseLocation = Location;
	PoseRotation = Rotation;
}

void UEGEBodycamComponent::SetImpairment(const float Tunnel, const float Desaturation)
{
	const float NewTunnel = FMath::Clamp(Tunnel, 0.0f, 1.0f);
	const float NewDesaturation = FMath::Clamp(Desaturation, 0.0f, 1.0f);
	if (Camera == nullptr || (FMath::IsNearlyEqual(NewTunnel, ImpairmentTunnel) && FMath::IsNearlyEqual(NewDesaturation, ImpairmentDesaturation)))
	{
		return;
	}

	ImpairmentTunnel = NewTunnel;
	ImpairmentDesaturation = NewDesaturation;

	// Daralma lensin kendi vinyetini büyütür; lens materyali yoksa motorun vinyeti kullanılır.
	const float Vignette = Lens.VignetteIntensity + ImpairmentTunnel * ImpairmentVignetteBoost;
	FPostProcessSettings& PostProcess = Camera->PostProcessSettings;
	if (LensMaterial != nullptr)
	{
		LensMaterial->SetScalarParameterValue(ParamVignetteIntensity, Vignette);
		LensMaterial->SetScalarParameterValue(ParamVignetteFalloff, Lens.VignetteFalloff * FMath::Lerp(1.0f, ImpairmentFalloffScale, ImpairmentTunnel));
	}
	else
	{
		PostProcess.bOverride_VignetteIntensity = true;
		PostProcess.VignetteIntensity = Vignette;
	}

	const float Saturation = FMath::Lerp(1.0f, ImpairmentMinSaturation, ImpairmentDesaturation);
	PostProcess.bOverride_ColorSaturation = true;
	PostProcess.ColorSaturation = FVector4(Saturation, Saturation, Saturation, 1.0);
}

void UEGEBodycamComponent::ApplySettings()
{
	if (Camera == nullptr)
	{
		return;
	}

	ApplyCameraSettings();
	ApplyLensParameters();
}

void UEGEBodycamComponent::ApplyCameraSettings()
{
	Camera->SetFieldOfView(FieldOfView);
	Camera->PostProcessBlendWeight = FullBlendWeight;

	FPostProcessSettings& PostProcess = Camera->PostProcessSettings;

	PostProcess.bOverride_AutoExposureMethod = true;
	PostProcess.AutoExposureMethod = AEM_Histogram;
	PostProcess.bOverride_AutoExposureSpeedUp = true;
	PostProcess.AutoExposureSpeedUp = Exposure.SpeedUp;
	PostProcess.bOverride_AutoExposureSpeedDown = true;
	PostProcess.AutoExposureSpeedDown = Exposure.SpeedDown;
	PostProcess.bOverride_AutoExposureMinBrightness = true;
	PostProcess.AutoExposureMinBrightness = Exposure.MinEV100;
	PostProcess.bOverride_AutoExposureMaxBrightness = true;
	PostProcess.AutoExposureMaxBrightness = Exposure.MaxEV100;
	PostProcess.bOverride_AutoExposureBias = true;
	PostProcess.AutoExposureBias = Exposure.Compensation;

	PostProcess.bOverride_MotionBlurAmount = true;
	PostProcess.MotionBlurAmount = Exposure.MotionBlurAmount;
	PostProcess.bOverride_BloomIntensity = true;
	PostProcess.BloomIntensity = Exposure.BloomIntensity;

	// Lens materyali varken renk sapması, vinyet ve kum orada üretilir; motorunkiler kapatılır ki iki kez uygulanmasın.
	const bool bHasLensMaterial = LensMaterial != nullptr;
	PostProcess.bOverride_SceneFringeIntensity = true;
	PostProcess.SceneFringeIntensity = bHasLensMaterial ? 0.0f : Lens.ChromaticAberration * FallbackFringeScale;
	PostProcess.bOverride_VignetteIntensity = true;
	PostProcess.VignetteIntensity = bHasLensMaterial ? 0.0f : Lens.VignetteIntensity;
	PostProcess.bOverride_FilmGrainIntensity = true;
	PostProcess.FilmGrainIntensity = bHasLensMaterial ? 0.0f : Lens.GrainIntensity * FallbackGrainScale;
}

void UEGEBodycamComponent::ApplyLensParameters()
{
	if (LensMaterial == nullptr)
	{
		return;
	}

	LensMaterial->SetScalarParameterValue(ParamDistortionStrength, Lens.DistortionStrength);
	LensMaterial->SetScalarParameterValue(ParamDistortionZoom, Lens.DistortionZoom);
	LensMaterial->SetScalarParameterValue(ParamChromaticAberration, Lens.ChromaticAberration);
	LensMaterial->SetScalarParameterValue(ParamSharpenAmount, Lens.SharpenAmount);
	LensMaterial->SetScalarParameterValue(ParamVignetteIntensity, Lens.VignetteIntensity);
	LensMaterial->SetScalarParameterValue(ParamVignetteFalloff, Lens.VignetteFalloff);
	LensMaterial->SetScalarParameterValue(ParamGrainIntensity, Lens.GrainIntensity);
	LensMaterial->SetScalarParameterValue(ParamGrainLowLightBoost, Lens.GrainLowLightBoost);
	LensMaterial->SetScalarParameterValue(ParamGrainBrightEV, Lens.GrainBrightEV);
	LensMaterial->SetScalarParameterValue(ParamGrainDarkEV, Lens.GrainDarkEV);
	LensMaterial->SetScalarParameterValue(ParamGrainSizePixels, Lens.GrainSizePixels);
}

void UEGEBodycamComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (Camera == nullptr)
	{
		return;
	}

	// Kamera dönüşünü denetleyiciden alır. Önce duruş kayması (eğilme), onun yerel uzayında da sarsıntı eklenir.
	FTransform Offset(PoseRotation, PoseLocation);
	if (bApplyMotion && Motion != nullptr)
	{
		Offset = FTransform(Motion->GetRotationOffset(), Motion->GetLocationOffset()) * Offset;
	}

	Camera->ClearAdditiveOffset();
	Camera->AddAdditiveOffset(Offset, 0.0f);
}
