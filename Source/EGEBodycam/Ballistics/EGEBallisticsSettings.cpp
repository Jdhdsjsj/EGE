// EGE Bodycam - balistik ayarları.

#include "Ballistics/EGEBallisticsSettings.h"

#include "Core/EGECollision.h"

namespace
{
	FEGESurfaceBallistics MakeSurface(const bool bStopsAll, const float EntryLoss, const float LossPerCm, const float RicochetAngle, const float RicochetChance, const float RicochetRetention, const float Deviation)
	{
		FEGESurfaceBallistics Surface;
		Surface.bStopsAll = bStopsAll;
		Surface.EntryEnergyLoss = EntryLoss;
		Surface.EnergyLossPerCm = LossPerCm;
		Surface.RicochetMaxAngle = RicochetAngle;
		Surface.RicochetChance = RicochetChance;
		Surface.RicochetEnergyRetention = RicochetRetention;
		Surface.DeviationDegrees = Deviation;
		return Surface;
	}
}

UEGEBallisticsSettings::UEGEBallisticsSettings()
{
	// Değerler 5.56 mm tam metal gömlek (yaklaşık 1650 J) için yazılmıştır; diğer fişekler PenetrationFactor ile ölçeklenir.
	// Sütunlar: hepsini durdurur, giriş kaybı (J), cm başına kayıp (J/cm), sekme açısı (derece), sekme olasılığı,
	//           sekmede korunan enerji, sapma (derece).
	Surfaces.Add(EGESurface::Concrete, MakeSurface(false, 300.0f, 400.0f, 14.0f, 0.75f, 0.35f, 3.0f));
	Surfaces.Add(EGESurface::WetConcrete, MakeSurface(false, 300.0f, 400.0f, 16.0f, 0.8f, 0.35f, 3.0f));
	Surfaces.Add(EGESurface::Drywall, MakeSurface(false, 10.0f, 12.0f, 0.0f, 0.0f, 0.0f, 1.0f));
	Surfaces.Add(EGESurface::Wood, MakeSurface(false, 20.0f, 40.0f, 6.0f, 0.25f, 0.3f, 2.0f));
	Surfaces.Add(EGESurface::WoodDebris, MakeSurface(false, 10.0f, 25.0f, 0.0f, 0.0f, 0.0f, 4.0f));
	Surfaces.Add(EGESurface::MetalThin, MakeSurface(false, 250.0f, 5.0f, 10.0f, 0.5f, 0.4f, 2.5f));
	Surfaces.Add(EGESurface::MetalThick, MakeSurface(true, 0.0f, 0.0f, 25.0f, 0.9f, 0.5f, 2.0f));
	Surfaces.Add(EGESurface::MetalGrate, MakeSurface(false, 80.0f, 0.0f, 8.0f, 0.4f, 0.4f, 5.0f));
	Surfaces.Add(EGESurface::Glass, MakeSurface(false, 15.0f, 15.0f, 0.0f, 0.0f, 0.0f, 1.5f));
	Surfaces.Add(EGESurface::GlassDebris, MakeSurface(false, 5.0f, 10.0f, 0.0f, 0.0f, 0.0f, 2.0f));
	Surfaces.Add(EGESurface::Mud, MakeSurface(false, 0.0f, 30.0f, 0.0f, 0.0f, 0.0f, 3.0f));
	Surfaces.Add(EGESurface::Water, MakeSurface(false, 0.0f, 25.0f, 5.0f, 0.5f, 0.3f, 4.0f));
	Surfaces.Add(EGESurface::Flesh, MakeSurface(false, 0.0f, 30.0f, 0.0f, 0.0f, 0.0f, 3.0f));
	Surfaces.Add(EGESurface::BodyArmor, MakeSurface(false, 900.0f, 200.0f, 0.0f, 0.0f, 0.0f, 2.0f));

	DefaultSurface = MakeSurface(false, 300.0f, 400.0f, 14.0f, 0.75f, 0.35f, 3.0f);
}

const FEGESurfaceBallistics& UEGEBallisticsSettings::GetSurface(const EPhysicalSurface Surface) const
{
	const FEGESurfaceBallistics* Found = Surfaces.Find(TEnumAsByte<EPhysicalSurface>(Surface));
	return Found != nullptr ? *Found : DefaultSurface;
}
