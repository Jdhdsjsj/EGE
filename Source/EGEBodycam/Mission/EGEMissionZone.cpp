// EGE Bodycam - görev bölgesi.

#include "Mission/EGEMissionZone.h"

#include "Components/BoxComponent.h"

AEGEMissionZone::AEGEMissionZone()
{
	PrimaryActorTick.bCanEverTick = false;

	// Kutu yalnızca editörde bölgeyi göstermek içindir; içeride olma denetimi geometrik yapılır.
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(false);
	Box->SetBoxExtent(HalfExtent);
}

void AEGEMissionZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	Box->SetBoxExtent(HalfExtent);
}

bool AEGEMissionZone::Contains(const FVector& WorldLocation) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(WorldLocation);
	return FMath::Abs(Local.X) <= HalfExtent.X && FMath::Abs(Local.Y) <= HalfExtent.Y && FMath::Abs(Local.Z) <= HalfExtent.Z;
}
