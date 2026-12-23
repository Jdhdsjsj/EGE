// EGE Bodycam - çevre ayarları.

#include "Environment/EGEEnvironmentSettings.h"

#include "Core/EGECollision.h"

namespace
{
	FEGESurfaceLook MakeLook(const FLinearColor& Tint, const float RoughnessMin, const float RoughnessMax, const float Metallic,
		const float MacroScale, const float FineScale, const float MacroContrast, const float FineContrast)
	{
		FEGESurfaceLook Look;
		Look.Tint = Tint;
		Look.RoughnessMin = RoughnessMin;
		Look.RoughnessMax = RoughnessMax;
		Look.Metallic = Metallic;
		Look.MacroScale = MacroScale;
		Look.FineScale = FineScale;
		Look.MacroContrast = MacroContrast;
		Look.FineContrast = FineContrast;
		return Look;
	}
}

UEGEEnvironmentSettings::UEGEEnvironmentSettings()
{
	// Renkler doğrusal uzaydadır. Değerler gözle ayarlanmak üzere seçilmiş başlangıç değerleridir.
	SurfaceLooks.Add(EGESurface::Concrete, MakeLook(FLinearColor(0.36f, 0.35f, 0.33f), 0.72f, 0.95f, 0.0f, 0.004f, 0.09f, 0.40f, 0.18f));
	SurfaceLooks.Add(EGESurface::Drywall, MakeLook(FLinearColor(0.58f, 0.56f, 0.50f), 0.80f, 0.95f, 0.0f, 0.003f, 0.05f, 0.22f, 0.06f));
	SurfaceLooks.Add(EGESurface::Wood, MakeLook(FLinearColor(0.30f, 0.19f, 0.10f), 0.55f, 0.85f, 0.0f, 0.010f, 0.20f, 0.35f, 0.30f));
	SurfaceLooks.Add(EGESurface::MetalThin, MakeLook(FLinearColor(0.16f, 0.24f, 0.30f), 0.35f, 0.70f, 0.55f, 0.006f, 0.12f, 0.40f, 0.12f));
	SurfaceLooks.Add(EGESurface::MetalThick, MakeLook(FLinearColor(0.28f, 0.15f, 0.09f), 0.45f, 0.90f, 0.65f, 0.008f, 0.15f, 0.55f, 0.20f));
	SurfaceLooks.Add(EGESurface::MetalGrate, MakeLook(FLinearColor(0.10f, 0.10f, 0.11f), 0.40f, 0.65f, 0.85f, 0.010f, 0.20f, 0.30f, 0.15f));
	SurfaceLooks.Add(EGESurface::WetConcrete, MakeLook(FLinearColor(0.075f, 0.075f, 0.08f), 0.06f, 0.60f, 0.0f, 0.0022f, 0.07f, 0.35f, 0.25f));
	SurfaceLooks.Add(EGESurface::WoodDebris, MakeLook(FLinearColor(0.22f, 0.15f, 0.09f), 0.65f, 0.95f, 0.0f, 0.012f, 0.25f, 0.45f, 0.35f));
	SurfaceLooks.Add(EGESurface::Mud, MakeLook(FLinearColor(0.10f, 0.075f, 0.05f), 0.25f, 0.90f, 0.0f, 0.005f, 0.10f, 0.40f, 0.20f));
	SurfaceLooks.Add(EGESurface::Water, MakeLook(FLinearColor(0.015f, 0.02f, 0.025f), 0.02f, 0.10f, 0.0f, 0.004f, 0.05f, 0.20f, 0.05f));
}

const FEGESurfaceLook& UEGEEnvironmentSettings::GetLook(const EPhysicalSurface Surface) const
{
	if (const FEGESurfaceLook* Look = SurfaceLooks.Find(TEnumAsByte<EPhysicalSurface>(Surface)))
	{
		return *Look;
	}
	return DefaultLook;
}
