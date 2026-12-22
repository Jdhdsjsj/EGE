// EGE Bodycam - özel trace kanalları ve fiziksel yüzey türleri.
//
// Buradaki sabitler Config/DefaultEngine.ini içindeki [/Script/Engine.CollisionProfile] ve
// [/Script/Engine.PhysicsSettings] bölümleriyle birebir eşleşmek zorundadır. Eşleşme her oyun
// açılışında EGEValidation::ValidateProjectConfig() tarafından denetlenir; biri değişirse
// diğerini de değiştir.

#pragma once

#include "CoreMinimal.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Engine/EngineTypes.h"

/** Özel trace kanalları. */
namespace EGECollision
{
	/** Mermi süpürmeleri (Faz 4). Varsayılan tepki: Block. */
	inline constexpr ECollisionChannel Projectile = ECC_GameTraceChannel1;

	/** Etkileşim taraması: kapı, pano, şarjör (Faz 3). Varsayılan tepki: Ignore; etkileşilebilir nesneler Block'a alır. */
	inline constexpr ECollisionChannel Interaction = ECC_GameTraceChannel2;

	/** Namlunun duvara gömülmesini önleyen yakınlık taraması (Faz 4). Varsayılan tepki: Block. */
	inline constexpr ECollisionChannel WeaponClearance = ECC_GameTraceChannel3;
}

/** Fiziksel yüzey türleri. Balistik (delme/sekme), ayak sesi ve isabet efektleri bu türlere göre seçilir. */
namespace EGESurface
{
	inline constexpr EPhysicalSurface Concrete = SurfaceType1;      // Beton: delinmez, seker
	inline constexpr EPhysicalSurface Drywall = SurfaceType2;       // Alçıpan: kolay delinir
	inline constexpr EPhysicalSurface Wood = SurfaceType3;          // Ahşap: delinir
	inline constexpr EPhysicalSurface MetalThin = SurfaceType4;     // İnce sac: delinir
	inline constexpr EPhysicalSurface MetalThick = SurfaceType5;    // Kalın çelik: delinmez, seker
	inline constexpr EPhysicalSurface MetalGrate = SurfaceType6;    // Paslı metal ızgara (ayak sesi)
	inline constexpr EPhysicalSurface Glass = SurfaceType7;         // Cam: kırılır
	inline constexpr EPhysicalSurface GlassDebris = SurfaceType8;   // Zemindeki kırık cam (ayak sesi)
	inline constexpr EPhysicalSurface WetConcrete = SurfaceType9;   // Islak beton (ayak sesi)
	inline constexpr EPhysicalSurface WoodDebris = SurfaceType10;   // Ahşap enkaz (ayak sesi)
	inline constexpr EPhysicalSurface Mud = SurfaceType11;          // Çamur
	inline constexpr EPhysicalSurface Water = SurfaceType12;        // Su birikintisi
	inline constexpr EPhysicalSurface Flesh = SurfaceType13;        // Vücut
	inline constexpr EPhysicalSurface BodyArmor = SurfaceType14;    // Çelik yelek
}
