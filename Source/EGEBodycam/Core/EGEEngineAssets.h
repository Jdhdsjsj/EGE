// EGE Bodycam - motorla gelen, her kurulumda bulunan asset'lerin yolları.

#pragma once

#include "CoreMinimal.h"

/**
 * Proje, kendi mesh'leri eklenene kadar yer tutucu olarak motorun temel şekillerini kullanır.
 * Yollar tek yerde durur; kodda başka hiçbir yerde asset yolu yazılmaz.
 */
namespace EGEEngineAssets
{
	/** 100 x 100 x 100 cm küp. */
	inline const TCHAR* const CubeMesh = TEXT("/Engine/BasicShapes/Cube.Cube");

	/** 100 cm çaplı, 100 cm boyunda silindir; ekseni Z'dir. */
	inline const TCHAR* const CylinderMesh = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

	/** Temel şekillerin kenar uzunluğu (cm). Ölçek = istenen ölçü / bu değer. */
	inline constexpr float BasicShapeSize = 100.0f;
}
