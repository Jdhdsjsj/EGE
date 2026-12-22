// EGE Bodycam - proje yapılandırmasının çalışma anında denetimi.

#include "Core/EGEProjectValidation.h"

#include "EGEBodycam.h"
#include "Core/EGECollision.h"

#include "Engine/CollisionProfile.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "PhysicsEngine/PhysicsSettings.h"

#if !UE_BUILD_SHIPPING

namespace
{
	struct FExpectedCVar
	{
		const TCHAR* Name;
		int32 Value;
		const TCHAR* Label;
	};

	struct FExpectedSurface
	{
		EPhysicalSurface Type;
		const TCHAR* Name;
	};

	struct FExpectedChannel
	{
		ECollisionChannel Channel;
		const TCHAR* Name;
	};

	// Config/DefaultEngine.ini -> [/Script/Engine.RendererSettings]
	const FExpectedCVar ExpectedCVars[] =
	{
		{ TEXT("r.DynamicGlobalIlluminationMethod"), 1, TEXT("Lumen global illumination") },
		{ TEXT("r.ReflectionMethod"), 1, TEXT("Lumen reflections") },
		{ TEXT("r.GenerateMeshDistanceFields"), 1, TEXT("Mesh distance fields (software Lumen)") },
		{ TEXT("r.RayTracing"), 1, TEXT("Hardware ray tracing support") },
		{ TEXT("r.Lumen.HardwareRayTracing"), 1, TEXT("Lumen uses hardware ray tracing when available") },
		{ TEXT("r.Nanite.ProjectEnabled"), 1, TEXT("Nanite") },
		{ TEXT("r.Shadow.Virtual.Enable"), 1, TEXT("Virtual Shadow Maps") },
		{ TEXT("r.AntiAliasingMethod"), 4, TEXT("Temporal Super Resolution") },
		{ TEXT("r.AllowStaticLighting"), 0, TEXT("Static lighting disabled") },
	};

	// Config/DefaultEngine.ini -> [/Script/Engine.PhysicsSettings]
	const FExpectedSurface ExpectedSurfaces[] =
	{
		{ EGESurface::Concrete, TEXT("Concrete") },
		{ EGESurface::Drywall, TEXT("Drywall") },
		{ EGESurface::Wood, TEXT("Wood") },
		{ EGESurface::MetalThin, TEXT("MetalThin") },
		{ EGESurface::MetalThick, TEXT("MetalThick") },
		{ EGESurface::MetalGrate, TEXT("MetalGrate") },
		{ EGESurface::Glass, TEXT("Glass") },
		{ EGESurface::GlassDebris, TEXT("GlassDebris") },
		{ EGESurface::WetConcrete, TEXT("WetConcrete") },
		{ EGESurface::WoodDebris, TEXT("WoodDebris") },
		{ EGESurface::Mud, TEXT("Mud") },
		{ EGESurface::Water, TEXT("Water") },
		{ EGESurface::Flesh, TEXT("Flesh") },
		{ EGESurface::BodyArmor, TEXT("BodyArmor") },
	};

	// Config/DefaultEngine.ini -> [/Script/Engine.CollisionProfile]
	const FExpectedChannel ExpectedChannels[] =
	{
		{ EGECollision::Projectile, TEXT("Projectile") },
		{ EGECollision::Interaction, TEXT("Interaction") },
		{ EGECollision::WeaponClearance, TEXT("WeaponClearance") },
	};

	int32 ValidateRenderer()
	{
		int32 Problems = 0;

		for (const FExpectedCVar& Expected : ExpectedCVars)
		{
			const IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Expected.Name);
			if (CVar == nullptr)
			{
				UE_LOG(LogEGE, Warning, TEXT("[Validation] SKIP %s - not present in this engine version (%s)"), Expected.Name, Expected.Label);
				continue;
			}

			const int32 Actual = CVar->GetInt();
			if (Actual == Expected.Value)
			{
				UE_LOG(LogEGE, Log, TEXT("[Validation] OK   %s = %d (%s)"), Expected.Name, Actual, Expected.Label);
			}
			else
			{
				++Problems;
				UE_LOG(LogEGE, Error, TEXT("[Validation] FAIL %s = %d, expected %d (%s)"), Expected.Name, Actual, Expected.Value, Expected.Label);
			}
		}

		return Problems;
	}

	int32 ValidateSurfaces()
	{
		int32 Problems = 0;
		const UPhysicsSettings* PhysicsSettings = UPhysicsSettings::Get();

		for (const FExpectedSurface& Expected : ExpectedSurfaces)
		{
			const FPhysicalSurfaceName* Found = PhysicsSettings->PhysicalSurfaces.FindByPredicate(
				[&Expected](const FPhysicalSurfaceName& Candidate)
				{
					return Candidate.Type == Expected.Type;
				});

			if (Found != nullptr && Found->Name == FName(Expected.Name))
			{
				continue;
			}

			++Problems;
			UE_LOG(LogEGE, Error, TEXT("[Validation] FAIL physical surface SurfaceType%d should be named '%s' but is '%s'"),
				static_cast<int32>(Expected.Type),
				Expected.Name,
				Found != nullptr ? *Found->Name.ToString() : TEXT("<missing>"));
		}

		if (Problems == 0)
		{
			UE_LOG(LogEGE, Log, TEXT("[Validation] OK   %d physical surface types match"), static_cast<int32>(UE_ARRAY_COUNT(ExpectedSurfaces)));
		}

		return Problems;
	}

	int32 ValidateChannels()
	{
		int32 Problems = 0;
		const UCollisionProfile* CollisionProfile = UCollisionProfile::Get();

		for (const FExpectedChannel& Expected : ExpectedChannels)
		{
			const FName Actual = CollisionProfile->ReturnChannelNameFromContainerIndex(static_cast<int32>(Expected.Channel));
			if (Actual == FName(Expected.Name))
			{
				continue;
			}

			++Problems;
			UE_LOG(LogEGE, Error, TEXT("[Validation] FAIL trace channel %d should be named '%s' but is '%s'"),
				static_cast<int32>(Expected.Channel),
				Expected.Name,
				*Actual.ToString());
		}

		if (Problems == 0)
		{
			UE_LOG(LogEGE, Log, TEXT("[Validation] OK   %d trace channels match"), static_cast<int32>(UE_ARRAY_COUNT(ExpectedChannels)));
		}

		return Problems;
	}
}

int32 EGEValidation::ValidateProjectConfig()
{
	UE_LOG(LogEGE, Log, TEXT("[Validation] Graphics RHI: %s"), *FApp::GetGraphicsRHI());

	const int32 Problems = ValidateRenderer() + ValidateSurfaces() + ValidateChannels();

	if (Problems == 0)
	{
		UE_LOG(LogEGE, Log, TEXT("[Validation] Project configuration OK (0 problems)."));
	}
	else
	{
		UE_LOG(LogEGE, Error, TEXT("[Validation] Project configuration has %d problem(s). Compare Config/DefaultEngine.ini with Core/EGECollision.h."), Problems);
	}

	return Problems;
}

#else // UE_BUILD_SHIPPING

int32 EGEValidation::ValidateProjectConfig()
{
	return 0;
}

#endif // !UE_BUILD_SHIPPING
